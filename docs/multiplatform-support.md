# Multiplatform support

The rules that platform code in the port follows. Read them before adding a platform or changing how the port talks to the system.

## 1. Platform Abstraction

* **Isolate Platform Code:** Never directly introduce platform-dependent code into shared, common code.
* **Enforce Abstraction Layers:** Always introduce a platform abstraction layer to support a common interface, unless explicitly covered by the **Accepted Exceptions**.
* **Ban Inline Preprocessors:** Avoid `#ifdef` macros inside shared code. Force the use of platform abstraction layers instead.
* **Abstract File Paths:** Avoid hardcoded, platform-dependent paths. Define conventions that apply to all target platforms and implement them via Virtual File System (VFS) support.
* **Abstract the Environment:** Shared code never calls `getenv()`. Options and developer switches are read with `plat_getenv()` (see section 5), because consoles have no process environment.

### What counts as shared code
* **Shared code:** `src/game/` (the decompiled game and the rebuild's own game-side tools such as `autotest.c`, `io_emu.c`, `debug_hooks.cpp`) and `src/generated/`.
* **Platform code:** `src/platform/`. It may use preprocessor conditionals and platform headers. This includes `win32_compat.h`, the header that gives shared code the Win32/DirectX/MSVC names it uses: its conditionals are platform code even though shared code includes it.

## 2. Virtual File System (VFS) Support

The port reads and writes files through a virtual file system (VFS): the game uses the same paths everywhere, and each platform decides which real folders they point to. You can add platform-specific layers and common-code conventions, provided the paths can be fully resolved across all target platforms.

### Prefixed Directories & Mount Points
* **Root Folders:** Every mount point acts as a folder under root fs `/`. Mount points are single top-level names (`/data`, `/save`, `/dev`); there are no nested mount points.
* **Strict Resolution:** Any folder under root that is not explicitly mounted will fail to resolve and thus to open. `/` itself holds no files.
* **Overlays:** A mount point may have several backends; a later one overrides an earlier one for reads.
* **Read-only and writable mounts:** each mount is mounted read-only or writable. Writes, removes, renames and directory creation on a read-only mount fail.
* **Example (`eeprom.bin`):** 
  * Must be stored at `/save/eeprom.bin`.
  * This path must be previously mounted via VFS so consoles can redirect it, and desktop builds can store it in the player's settings folder.
  * *Linux Target Example:* Mounts to `~/.prex3/`.
  * *real path resolution:* /save/eeprom.bin -> `~/.prex3/eeprom.bin`

### Standard mount points

| Mount | Contents | Access |
| :--- | :--- | :--- |
| `/data` | The game data (`BGA\`, `AUDIO\`, `STEP\`, `TITLE\`, `Stage.cfg`, …), as the original game folder | read-only |
| `/save` | Saved state: `eeprom.bin` | writable |
| `/dev` | Developer and test files: `.env` (section 5), screenshots (`/dev/cap/`), test results (`autotest.result`), calibration output (`calibration.log`, `audio_offset.cfg`) | writable |

* `/dev` and `/data` may point to the same native folder (desktop default), so a developer finds everything in one place. They must stay separate mount points in code, so a console that cannot write next to the data can map `/dev` elsewhere.
* The game's original relative paths (`BGA\821.DAT`, `STAGE.CFG`, `piukey.cfg`) resolve against the current working directory, which starts at `/data`.
* Files the original game wrote next to itself are redirected to the mount for their kind, with a `rebuild:` comment at the change: `eeprom.bin` to `/save`, the F9 screenshots (`.\cap\pr_NNN.TGA`) to `/dev/cap/`.

### Current Working Directory (CWD)
* The VFS tracks the current working directory and understands the `.` and `..` directories.
* The platform sets the CWD to `/data` before the game starts. The game's own directory changes (`pump_set_dir`) only ever move inside the VFS; the process directory is never changed.

### Names and text
* Every backend matches names without regard to letter case (the original ran on a case-insensitive filesystem; console romfs and Linux are case-sensitive).
* `\` and `/` are both separators.
* Files opened in text mode (`"rt"`) read `\r\n` as `\n`.

## 3. Abstraction Examples & Patterns

### Read/Write Folder for Saved Settings

| Platform | Native Path | VFS Mount Mapping |
| :--- | :--- | :--- |
| **Linux** | `~/.prex3/` | `/save/` |
| **Windows** | `%APPDATA%\prex3\` | `/save/` |
| **Consoles** | *Platform-specific save partition* | `/save/` |

### Mount defaults per platform

| Platform | `/data` | `/dev` | `/save` |
| :--- | :--- | :--- | :--- |
| **Linux** | the executable's folder | same as `/data` | `~/.prex3/` |
| **Windows** | the executable's folder | same as `/data` | `%APPDATA%\prex3\` |
| **Nintendo Switch** | `sdmc:/switch/prex3/` | same as `/data` | same as `/data` |

* Desktop builds accept `PIU_DATA`, `PIU_DEV` and `PIU_SAVE` in the real process environment to move a mount (the test runners use them). They cannot come from `/dev/.env`, which is only readable once the mounts exist.

## 4. Accepted Exceptions

### Windows API Emulation vs. Surgical Changes
If abstracting a platform requires modifying a high volume of files containing complex objects, **consider shimming the Windows API at link time instead**.

**Why this exception exists:**
This codebase consists of decompiled code. Modifying core object structures directly introduces a high risk of breaking unseen memory offsets or misaligning decompiled variables. A transparent link-time shim preserves memory layouts while swapping out the underlying OS behavior.

**Accepted shim mechanisms already in use:**
* `src/platform/win32_compat.h`: the Win32/DirectX/MSVC type and function names shared code uses, with 32-bit Windows layouts, in place of `windows.h`.
* Object shims: the game still calls DirectSound through `IDirectSoundBuffer` vtables; `dsound.c` hands out objects whose vtables call the platform mixer.
* Platform functions that keep an original function's contract (`ovr_fopen`/`ovr_fread` over the VFS, `main_window_proc` fed with the original's message numbers).

## 5. Options and the `.env` File

* `plat_getenv(name)` returns a developer option. It reads `/dev/.env` (lines of `NAME=value`; `#` starts a comment), and on desktop builds the real process environment overrides the file.
* Every option the rebuild reads goes through it (`PIU_SCRIPT`, `PIU_LOG`, `PIU_CALIBRATE`, `PIU_AUDIO_TRACE`, `PIU_LOCKCHIP`, `PIU_WINDOW_MODE`, …).
* File names in options are VFS paths (for example `PIU_SCRIPT=/dev/tests/boot_to_start.piu`, `PIU_LOG=/dev/piu.log`). On desktop builds a native path is also accepted for these two, for running the tests from a checkout.

## 6. Compiler and Data Rules (every target)

* **Signed `char`:** build with `-fsigned-char`. The decompiled code tests `(char)x < '\0'` (bit 7), and `char` is unsigned on ARM.
* **Integer semantics:** `-fwrapv` (wrapping signed arithmetic) and `-fno-strict-aliasing`, as the decompiled code assumes MSVC 6.
* **Little-endian only.** Every current and planned target is little-endian; the data files and the code assume it.
* **Pointer size:** shared code must work with 4- and 8-byte pointers. Never cast a pointer to `int`/`uint`; use `intptr_t`/`uintptr_t` (they are `int` on 32-bit targets, so 32-bit builds are unchanged). Size arrays and allocations with `sizeof`, never with a 32-bit byte count.
* **Data layout:** `piu32.h` is maintained by hand. BSS offsets are computed by the compiler and asserted against the original with 4-byte pointers; Windows `long` is a 32-bit type in data; structures read from files must not contain pointers.
* **Floating point:** `float10` (Ghidra's x87 80-bit type) is `double` on every target. The original's MSVC runtime runs the x87 unit at 53-bit (double) precision, so `double` is the closest match, and it avoids `long double` differences between targets (80-bit on x86, 128-bit software floating point on AArch64).

## 7. Libraries

* Third-party code must not be copyleft (no GPL or similar). It is vendored in `third_party/` (or fetched by a pinned, checksummed script) at a fixed version.
* When a platform lacks a library the game uses, the platform layer provides only the functions the game calls (for example `gluPerspective` and `gluLookAt` where there is no GLU).

## 8. Per-Platform Tuning

* Values that depend on the platform's hardware or drivers live in the platform layer, never in shared code: the audio offset, the display presentation, the input mapping.
* **Audio offset:** each platform's default is calibrated by playing (`PIU_CALIBRATE=1`) and recorded with how it was measured.
* **Display:** the game renders 640x480. Platforms whose screen is not 4:3 present it at 4:3 (letterboxed) until wider presentation is designed.
* **Input:** the platform maps its devices to the I/O board's pads and buttons (`io_emu`). A layout may depend on the context the game side reports each loop (`plat_input_set_context`: gameplay is scene `0x0f`, everything else is menus); the layouts themselves stay in the platform layer. Several controls may press one pad, which stays down while any of them is held.
* **Nintendo Switch layout** (one controller per player, buttons by label):
  * Every screen: Minus = TEST, Plus = SERVICE (SERVICE adds a credit, so no coin button is needed).
  * Menus: L = up-left, R = up-right, ZL = down-left, ZR = down-right, Y and D-pad right = center.
  * Gameplay: as menus, plus D-pad up = up-left, D-pad left and down = down-left, X = up-right, A and B = down-right.

## 9. Testing

* Every target must pass the scripts in `tests/*.piu` (the automation driver, `src/game/autotest.c`) before its work is committed.
* Desktop targets run them with `tools/run_test.sh` (Windows build under Wine) and `tools/run_test_native.sh` (Linux builds). Consoles run a script named by `PIU_SCRIPT` in `/dev/.env` and write the result to `/dev/autotest.result`.
* Nintendo Switch: `tools/run_test_switch.sh` (`make test-switch`) runs them in the Ryujinx emulator (Ryubing, headless). It writes the script and `.env` to the emulator's SD card folder and reads the result back. The emulator is the first check; audio latency (the offset calibration), input feel and real GPU behavior are confirmed on the console.

## 10. Rebuild Conventions

* Every change to decompiled behavior carries a `rebuild:` comment that says what the original did.
* Do not implement behavior the original does not have. Platform necessities (input devices, display presentation, file locations) are the exception, and they stay in the platform layer or behind the documented shims.
