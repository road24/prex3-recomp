# PIU32.EXE findings

Reference notes on how `PIU32.EXE` works, grouped by part of the program. Names are the ones used in `src/`, and
addresses are virtual addresses in the executable. "This binary" means `bin/PIU32.EXE`, which is a patched copy (see
"The analyzed binary is the PC hack").

## Contents

1. [Startup and Platform](#startup-and-platform)
2. [Audio (DirectSound init)](#audio-directsound-init)
3. [Arcade I/O (port driver)](#arcade-io-port-driver)
4. [240 Hz timer tick (input, coins, media sync)](#240-hz-timer-tick-input-coins-media-sync)
5. [Arcade input and lights](#arcade-input-and-lights)
6. [Music playback (DirectShow)](#music-playback-directshow)
7. [Coins, credits and service menus](#coins-credits-and-service-menus)
8. [EEPROM (option storage)](#eeprom-option-storage)
9. [Keyboard key map](#keyboard-key-map)
10. [Texture manager, sprites and resource packs](#texture-manager-sprites-and-resource-packs)
11. [ExFile archives and the main.vsl 3D background](#exfile-archives-and-the-mainvsl-3d-background)
12. [sgl texture/material layer and VSL models](#sgl-texturematerial-layer-and-vsl-models)
13. [Text rendering, console UI and chart modifiers](#text-rendering-console-ui-and-chart-modifiers)
14. [Song select internals](#song-select-internals)
15. [The analyzed binary is the PC hack](#the-analyzed-binary-is-the-pc-hack)
16. [Lockchip (MK3 security chip) and encrypted files](#lockchip-mk3-security-chip-and-encrypted-files)
17. [Scene state machine (game flow)](#scene-state-machine-game-flow)
18. [Judgement and scoring (play engine)](#judgement-and-scoring-play-engine)
19. [Gameplay drawing](#gameplay-drawing)
20. [Cabinet lights](#cabinet-lights)
21. [STAGE.CFG format](#stagecfg-format)
22. [Sprites, BGA and text drawing](#sprites-bga-and-text-drawing)
23. [Debug console](#debug-console)
24. [Step charts (STX)](#step-charts-stx)
25. [Setup (service) menu and game options](#setup-service-menu-and-game-options)
26. [High scores](#high-scores)
27. [Statically linked CRT](#statically-linked-crt)
28. [Statically linked zlib](#statically-linked-zlib)
29. [Statically linked libpng](#statically-linked-libpng)

## Startup and Platform

The program starts in the C runtime, which calls `WinMain`. `WinMain` prepares the window, sound, timer and data, then
runs the message loop, drawing a frame whenever no message is waiting.

### Before `WinMain`

The PE entry point is `crt_startup` (`0x0042b1c8`), the usual MSVC `WinMainCRTStartup`: `GetVersion`, heap setup,
`GetCommandLineA`, `GetStartupInfoA`, then `WinMain(GetModuleHandleA(NULL), 0, cmdline, nShowCmd)`. The program exits
with what `WinMain` returns.

On the way, `_cinit` runs two tables of initializers:

| # | Table | Contents |
| --- | --- | --- |
| 1 | C++ initializers, `0x0043a004`–`0x0043a068` | 26 entries, each a `jmp` thunk to the real initializer |
| 2 | C initializers, `0x0043a070`–`0x0043a084` | The runtime's `__onexitinit`, `__initstdio`, `__initmbctable` and `__CxxSetUnhandledExceptionFilter` |
| 3 | Terminators | The runtime's `__endstdio` and `__CxxRestoreUnhandledExceptionFilter` |

Of the 26 C++ initializers, three do real work:

| # | Initializer | What it builds |
| --- | --- | --- |
| 1 | `static_init_anim_textures_500` | 500 animated-texture records, with `anim_texture_init` |
| 2 | `static_init_materials_500` | 500 material records, with `material_init_keys` |
| 3 | `static_init_log_object` | The log object `g_log_object`; its destructor `static_dtor_log_object` is registered with `atexit` |

The other 22 (`static_init_unused_int30_*`, `static_init_unused_f4096_*`) each set a source file's own copy of a header
global to 30 or 4096.0f. Nothing reads those copies.

### What `WinMain` does

`WinMain` is at `0x0041e380`. In order:

1. It reads the Windows version with `GetVersionExA`.
2. It changes to the executable's folder: it copies `GetCommandLineA()` into `lpPathName_013146a8`, cuts it at the last
   `\` and calls `SetCurrentDirectoryA`. The cut applies to the whole command line, so a quoted program path or an
   argument containing `\` gives a wrong folder, and the current folder then stays as it was.
3. It calls `open_giveio_device`. On failure it shows `"Illegal use or copy of this game"` (caption `"PUMP IT UP"`) and
   returns 1.
4. It builds the window title `g_window_title` from the format `"PUMP IT UP v%s  %s / %s / Windows %d.%d.%d"` with
   `"0.1"`, `"Aug 14 2003"`, `"08:34:18"` and the Windows version.
5. It calls `init_subsystems` (below).
6. It calls `CoInitialize`, then `init_direct_sound`, and returns 1 if that fails.
7. It calls `create_media_player`.
8. It starts the 1 ms timer: `timeSetEvent(1, 0, mm_timer_callback_1ms, 0, TIME_PERIODIC)`, keeping the id in
   `g_mm_timer_id`.
9. It runs the main loop. While `PeekMessageA` reports no message it calls `idle_frame_update`; otherwise it calls
   `GetMessageA`, `TranslateMessage` and `DispatchMessageA`, until `WM_QUIT`.

### What `init_subsystems` does

`init_subsystems` (`0x00404660`) runs once. In order, listing the steps that have been identified:

1. `srand(time(NULL))`. It saves the current folder (`_getcwd`, at most 0x78 characters) in `g_start_directory`, and
   `pump_set_dir(0)` changes back to it.
2. `ovr_init` (resource file reading), then `create_media_player`.
3. `create_main_window_640x480`, then `init_gl_state` (clear color, blending, `GL_TEXTURE_2D`, viewport, a 640x480
   orthographic view).
4. `flash_lights_at_startup`: `set_coin_counter2(0)`, `light_all(1)`, `Sleep(500)`, `light_all(0)`.
5. `load_piukey_config` (keyboard map) and `lockchip_startup_check`: 500 lock chip self-tests, patched to always pass in
   this binary (see "The analyzed binary is the PC hack").
6. `console_init_insert_mode`, `tm_init` (textures), `load_startup_resources`, `load_bga00_and_font`.
7. It creates the text printer `g_han` (`operator new(4)` and `han_ctor`), then `load_stage_cfg("STAGE.CFG")` and
   `load_eeprom_options`.
8. `attract_cycle_reset`, `init_ex_file`, `init_vsl_and_sgl_tables` (zeroes the VSL material tables, then calls
   `sgl_clear_material_table` and `sgl_clear_texture_tables`) and `init_stub_returns_1`.

### The window

`create_main_window_640x480` calls `init_gl_window(g_window_title, 640, 480, 16, g_window_mode)`.

`init_gl_window` (`0x0041c620`) registers the window class `"OpenGL"` with `main_window_proc` as its window procedure,
creates the window, then calls `GetDC`, `ChoosePixelFormat`, `SetPixelFormat`, `wglCreateContext` and
`wglMakeCurrent`. Its error messages start with `"InitGLWindow() :"`.

`g_window_mode` selects how the window is shown:

| # | Value | Window | On top, taskbar hidden |
| --- | --- | --- | --- |
| 1 | 0 | Fullscreen at 640x480x16, set by `set_fullscreen_display_mode` (`EnumDisplaySettingsA`, `ChangeDisplaySettingsA`) | Yes |
| 2 | 2 | A popup window the size of the screen (`GetSystemMetrics`) | Yes |
| 3 | Any other | A window with a frame | No |

`resize_gl_viewport` calls `glViewport` and sets `glOrtho(0, 640, 0, 480, ...)`. `init_gl_window` and `WM_SIZE` call it.

`kill_gl_window` (`0x0041c500`) restores the display mode and the taskbar, deletes the GL context, releases the device
context, destroys the window and unregisters the class. Its error messages start with `"KillGLWindow() :"`.

### Window messages

`main_window_proc` (`0x0041de60`) handles:

| # | Message | What happens |
| --- | --- | --- |
| 1 | `WM_DESTROY` | `timeKillEvent`, `music_stop`, `release_direct_sound`, `shutdown_io_and_textures`, `kill_gl_window`, `PostQuitMessage(0)` |
| 2 | `WM_SIZE` | `resize_gl_viewport` |
| 3 | `WM_SYSCOMMAND` | Ignores the screen saver and monitor power requests |
| 4 | `WM_KEYDOWN`, `WM_KEYUP` | `MapVirtualKeyA` and held/pressed flags for keyboard input (see "Keyboard key map") |

### Timing

| # | Rate | How |
| --- | --- | --- |
| 1 | 1000 per second | `mm_timer_callback_1ms` (`0x0041e330`) counts milliseconds in `g_mm_timer_ms_count` |
| 2 | 240 per second | The same callback calls `timer_tick_240hz` each time `ms * 240 / 1000` changes |
| 3 | At most 60 per second | `idle_frame_update` draws a frame only when `timeGetTime() * 240 / 1000` has advanced by more than 3 ticks |

Each frame clears the screen, runs one of 39 cases selected by `g_scene_state` (the cases set the next state), then
calls `SwapBuffers` and `ValidateRect`.

### Logging is compiled out

`log_printf_noop` (`0x00406160`) is empty, although it is passed `g_log_object` and a printf-style format. About 30
places call it, including every `InitGLWindow`, `KillGLWindow` and `InitDSound` error path, so this build writes no log.
`g_log_object` is a static C++ object whose only virtual method is its destructor.

### Main globals

`g_main_hwnd`, `g_main_hdc`, `g_gl_render_context`, `g_main_hinstance`, `g_mm_timer_id`, `g_mm_timer_ms_count`,
`g_window_mode`, `g_window_width`, `g_window_height`, `g_window_title`, `lpPathName_013146a8`.

## Audio (DirectSound init)

Sound effects play through DirectSound. This section covers setting it up, loading the 35 effects and releasing them.

- `init_direct_sound` (`0x0041b9b0`) calls `DSOUND` ordinal 1 (`DirectSoundCreate`) into `0x00f3ef0c` and reports `"InitDSound() : Cannot create Dsound"` on failure.
- It then calls `IDirectSound` vtable +0x18 (`SetCooperativeLevel`) and reports `"InitDSound() : Cannot set cooperative level"` on failure.
- `WinMain` calls it with `(g_main_hwnd, 44100, 16, 2)`.
- It fills a 35-entry `IDirectSoundBuffer*` array at `g_wave_sound_buffers` (`0x00f3ee80`) by calling `create_sound_buffer_from_wave` with resource ids `0x94`–`0xb6`.
- `create_sound_buffer_from_wave` (`0x0041bd20`): `load_wave_resource_or_file`, then `IDirectSound` +0x0C (`CreateSoundBuffer`) with a 0x24-byte `DSBUFFERDESC`; on fill failure it calls `Release` (+0x08).
- `load_wave_resource_or_file` (`0x0041bdd0`): `FindResourceA(type "WAVE")`/`LoadResource`/`LockResource`. If that fails, it reads a file with the same name through CRT file I/O. Both paths pass the data to `parse_wave_riff`.
- `release_direct_sound` (`0x0041b970`) calls `Release` on each of the 35 buffers, then on the DirectSound object. It is called from `WM_DESTROY`.

### Functions

- `init_direct_sound`, `create_sound_buffer_from_wave`, `load_wave_resource_or_file`, `release_direct_sound`

## Arcade I/O (port driver)

The arcade board is reached through x86 port instructions. Windows only allows them once the `GIVEIO.SYS` driver is running.

- `open_giveio_device` (`0x0041cb50`) calls `CreateFileA("\\\\.\\giveio")` and stores the handle in `g_giveio_handle` (`0x00f3ef24`). On failure it calls `start_giveio_service` and retries once. Its result gates startup (see `WinMain`).
- `start_giveio_service` (`0x0041cab0`): `OpenSCManagerA`, `OpenServiceA("giveio")`, `StartServiceA` (an "already running" result counts as success). On `ERROR_SERVICE_DOES_NOT_EXIST` it calls `install_giveio_driver`.
- `install_giveio_driver` (`0x0041c9e0`) copies `GIVEIO.SYS` into `GetSystemDirectoryA()`, then `CreateServiceA("giveio", kernel driver, demand start)`. On failure it shows `"Cannot Install GIVEIO.SYS Driver"`.
- `port_out_byte` (`0x0041cbb0`) is a single x86 `out dx, al`; `port_out_word` (`0x0041cbe0`) and `port_in_word` (`0x0041cbc0`) are single 16-bit `out`/`in`.
- Ports: `0x80` (byte, from `timer_tick_240hz`), `0x2a0`/`0x2a2` (sensor scan select, panel lights, coin counters; see "Arcade input and lights"), `0x2a4`/`0x2a6` (sensors and buttons), `0x2ac`/`0x2ae` (EEPROM, see below), `0x2ae`/`0x2aa` (lockchip, see "Lockchip (MK3 security chip) and encrypted files").
- `timer_tick_240hz` writes a byte to port `0x80` with `port_out_byte` every 24 ticks (10 Hz).
  - Port `0x80` is the POST port; on the Andamiro MK5 board it drives a two-digit diagnostic display that operators watch for change (a hardware fact, not visible in the binary).
  - The value is two decimal digits packed as nibbles (see the timer section).

### Functions

- `open_giveio_device`, `start_giveio_service`, `install_giveio_driver`, `port_out_byte`

## 240 Hz timer tick (input, coins, media sync)

This is the work done 240 times a second: counters, the diagnostic display, the pad sensors, music timing and the coin switches.

`timer_tick_240hz` (`0x00405500`), called from `mm_timer_callback_1ms`, does the following on each tick:
- Increments `g_uptime_ticks`, `g_media_tick` and `g_scene_timer_ticks`. Every 240 ticks it increments `g_uptime_seconds` (`0x00db015c`).
- Every 24 ticks (when `g_scene_timer_ticks % 24 == 0`, 10 Hz) it computes `g_post_display_value` (`0x00dad3c8`) = `((g_frame_count / 60) % 10) << 4 | (g_uptime_seconds % 10)` and writes it to POST port `0x80`.
  - `g_frame_count` (`0x0093cc80`) is incremented once per rendered frame by `idle_frame_update`, which renders only when at least 4 ticks of `timeGetTime() * 240 / 1000` have passed since `g_last_frame_tick240` (`0x0093531c`), so frames are capped at 60 per second.
  - The high digit therefore counts seconds of rendered frames (at 60 fps) and the low digit counts real seconds from the multimedia timer.
  - At a full 60 fps both digits step together once per second; a lower frame rate makes the high digit fall behind; a stalled render loop freezes the high digit while the timer keeps the low digit counting.
  - It is a frame-rate health indicator, not a direct FPS value (the FPS shown by `/drawfps` is computed separately in `draw_fps_overlay`).
- `scan_step_sensors` (`0x0041aab0`): reads port `0x2a4` 200 times (result discarded), then steps a 4-phase scan by `0x00f3ee78 & 3`.
  - Each phase writes the phase number into the low 2 bits of `g_ccfl_cmd.p1` and `g_ccfl_cmd.p2` (ports `0x2a0`/`0x2a2`), reads the low 5 bits of ports `0x2a4` and `0x2a6` (active low, inverted), and stores them at bit positions `phase + 4*n` of `g_p1_sensor` / `g_p2_sensor`.
  - A full scan takes 4 ticks and yields 20 bits per port.
- `sync_media_tick_from_position` (`0x0041d480`): when the media player's state field (+0x0c) is 1, sets `g_media_tick = IMediaPosition::get_CurrentPosition() * 240.0 - 13` (0 if that is ≤ 13).
  - `media_get_current_position` (`0x0041d0f0`) gets the interface with `QueryInterface(IID_IMediaPosition {56A868B2-0AD4-11CE-B03A-0020AF0BA770})` from the player's +0x18 member and calls vtable +0x24 (`get_CurrentPosition`).
- On even ticks, `poll_coin1_switch` (`0x0041b1b0`) and `poll_coin2_switch` (`0x0041b260`) read bit 10 of ports `0x2a4`/`0x2a6` (active low).
  - A new press counts only if more than 8 ticks have passed since the previous one.
  - It returns 1 or 2, sets bit `0x1000` / `0x800` of `g_ccfl_cmd.p2`, and clears that bit 12 ticks later.
  - A non-zero result calls `insert_coin(result)` when `g_eeprom_image.coin1_coins_per_credit != 0`.

## Arcade input and lights

How pad and button presses become game input, and how the panel lamps follow them.

- `update_game_input` (`0x0041b340`), called once per frame from `idle_frame_update`, reduces each 4-bit sensor group to one bit and reads the button bits of ports `0x2a4`/`0x2a6` (active low).
  - It builds held / pressed-edge / released-edge words against the previous call, then ORs pressed into `g_game_input`, held into `g_game_input_stat`, and stores released in `g_game_input_up`.
- In states `0x0f` (unless a flag in `g_game_flags` (`0x0043ff38`) is set) and `0x12`, each pressed/released panel calls `light_p1_ccfl`/`light_p2_ccfl(on, mask)`.
  - These set or clear the mask in `g_ccfl_cmd.p1`/`g_ccfl_cmd.p2` and write it to port `0x2a0`/`0x2a2`.
  - Panel → mask: LD `0x20`, RD `0x40`, CN `0x10`, LU `0x04`, RU `0x08`.
- `draw_pad_sensor_groups` (`0x00417aa0`, called by `draw_io_test_sensors` for both players) draws the five 4-bit groups at pad positions: group 0 top-left, 1 top-right, 2 center, 3 bottom-left, 4 bottom-right.
- Button behavior: `GI_SERVICE` (`0x20000`) adds a service credit via `insert_coin(3)`; `GI_CLEAR` (`0x40000`) sets `g_coin_units = 0`; `GI_TEST` (`0x10000`) moves the selection in the setup menus, and `GI_SERVICE` confirms it.
- `apply_keyboard_game_input` (`0x00403f00`) maps keyboard scan codes onto the same bits: F1 → `GI_TEST`, F2 → `GI_SERVICE`, F3/Esc → `GI_CLEAR`, F5 → `GI_COIN`, F6 → `GI_COIN2`. Number keys 1–8 set `g_p1_high_speed` (`0x0043ff30`)/`g_p2_high_speed` (`0x0043ff34`) to 1000–8000.
- `flash_lights_at_startup` (`0x0041b920`): `set_coin_counter2(0)`, `light_all(1)`, `Sleep(500)`, `light_all(0)`.

### Port and constant facts

- The ports are `P1CCFL 0x2A0`, `P2CCFL 0x2A2`, `P1Sen 0x2A4`, `P2Sen 0x2A6`; the startup sequence is `set_coin_counter2(0); light_all(1); Sleep(500); light_all(0)`.
- Constants read from the binary: sensor groups LU/RU/CN/LD/RD = `0xf`/`0xf0`/`0xf00`/`0xf000`/`0xf0000`; `GI_P1_1/3/5/7/9` = LD/RD/CN/LU/RU = `0x01/0x02/0x04/0x08/0x10` (P2 shifted left by 8); button bits coin `0x400`, test `0x200`, service `0x4000`, clear `0x8000`; coin counter outputs `0x1000` and `0x0800` (the bits pulsed by `poll_coin1_switch`/`poll_coin2_switch`).
- The enum in `piu32.h` holds the `GI_*` values.

### Functions

- `scan_step_sensors`, `update_game_input`, `light_p1_ccfl`, `light_p2_ccfl`, `light_all`, `set_coin_counter2`, `poll_coin1_switch`, `poll_coin2_switch`, `apply_keyboard_game_input`

### Data

- `g_p1_sensor`, `g_p2_sensor` (`PadSensorBits`), `g_ccfl_cmd` (`OutPortWords` at `0x00f3ee60`: `.p1` is the shadow of port `0x2a0`, `.p2` of port `0x2a2`; one 4-byte object, see the type comment in `piu32.h`), `g_game_input`, `g_game_input_stat`, `g_game_input_up`

## Music playback (DirectShow)

Songs are encrypted files. The game decodes one into a temporary file and plays that with DirectShow.

- `create_media_player` (`0x0041d330`) allocates a 0x28-byte object, constructed by `media_player_ctor` (`0x0041cf40`, vtable `0x00437588` whose only entry is `media_player_scalar_dtor`, calls `CoInitialize`), and stores it in `g_media_player`.
  - It is called both from `init_subsystems` and from `WinMain`, after `init_direct_sound`.
- `media_open_file` (`0x0041cfc0`) releases any previous interfaces, then `CoCreateInstance(CLSID_FilterGraph, IID_IGraphBuilder)` into +0x18.
  - It queries `IID_IMediaControl` into +0x1c and `IID_IMediaEvent` into +0x20, converts the path with `MultiByteToWideChar`, and calls `IGraphBuilder` +0x34 (`RenderFile`).
  - On success it sets the opened flag (+0x08) to 1 and the playing flag (+0x0c) to 0.
  - All four GUIDs were read from `0x004375a8`–`0x004375e8`.
- `media_run` (`0x0041d0d0`) calls `IMediaControl` +0x1c (`Run`) and sets playing to 1. `media_stop_and_rewind` (`0x0041d190`) calls `IMediaControl` +0x20 (`Pause`), puts the position through `IMediaPosition`, calls `GetState` (+0x28), and sets playing to 0.
- `media_poll_complete_event` (`0x0041d140`) calls `IMediaEvent` +0x20 (`GetEvent`). When the event code is 1 (`EC_COMPLETE`) it sets playing to 0 and returns 0.
- `open_music_via_temp_file` (`0x0041d390`) deletes `c:\pmusic.k` and `c:\pmusic.l`, calls `decode_file(name, buffer)` (`0x0041d290`, error string `"Decode_File Error : %s (Cannot Load)"`), and writes the result to `c:\pmusic.k`, or `c:\pmusic.l` if the first cannot be opened.
  - It then calls `media_open_file` on that path.
- Callers build the name with `open_audio_aud(n)` → `"AUDIO\%03d.AUD"` and `open_audio_d_aud(n)` → `"AUDIO\D%03d.AUD"`.
- Wrappers on `g_media_player`: `music_play`, `music_stop` (called on `WM_DESTROY`), `music_poll_complete` (1 when `EC_COMPLETE` was received, otherwise 2), and `media_is_playing` (+0x0c).
- `sync_media_tick_from_position` keeps `g_media_tick` in step with the playback position (see the timer tick section).

### Functions

- `create_media_player`, `media_open_file`, `media_run`, `media_stop_and_rewind`, `media_poll_complete_event`, `media_get_current_position`, `open_music_via_temp_file`, `decode_file`, `open_audio_aud`, `open_audio_d_aud`

## Coins, credits and service menus

How coins are counted, shown and spent.

- `setup_coin_option_menu` (`0x004186d0`, title `"COIN OPTION"`) shows `g_eeprom_image.coin1_coins_per_credit` (`0x00edb466`) as `"1 CREDITS / %d COIN"` or `"FREE PLAY"` when 0, and `g_eeprom_image.coin2_credits_per_coin` (`0x00edb467`) as `"%d CREDITS / 1 COIN"` or `"FREE PLAY"` when 0.
  - Its menu entries are COIN1 SETTING, COIN2 SETTING, DEFAULT SETTING (`set_default_coin_options`), SAVE AND EXIT (`save_eeprom_options`) and an exit entry.
  - In the unpatched binary SERVICE cycles COIN1 through 0-10 and COIN2 through 1-9, and the defaults are 5 coins per credit / 1 credit per coin; this binary is patched to free play (see "The analyzed binary is the PC hack").
- `setup_bookkeeping_menu` (`0x00418cc0`, `"BOOKKEEPING MENU"`) prints `"SERVICE : %d"` (`g_eeprom_image.bookkeeping_service_count`, `0x00edb474`), `"COIN 1 : %d"` (`g_eeprom_image.bookkeeping_coin1_count`, `0x00edb468`) and `"COIN 2 : %d"` (`g_eeprom_image.bookkeeping_coin2_count`, `0x00edb46c`).
- `insert_coin(slot)` (`0x00405380`) returns at once when `g_eeprom_image.event_mode` (`0x00edb460`) is 1. Otherwise:
  - slot 1: increments the COIN 1 counter and `g_coin_units` by 1
  - slot 2: increments the COIN 2 counter and adds `g_eeprom_image.coin2_credits_per_coin * g_eeprom_image.coin1_coins_per_credit` to `g_coin_units`
  - slot 3: increments the SERVICE counter and `g_coin_units` by 1.
  It caps `g_coin_units` at 9 credits. It then plays wave buffer 0 when the units don't make a whole credit, or wave buffer 0x15 when they do (or when `g_eeprom_image.coin1_coins_per_credit` is 0). Playback is `IDirectSoundBuffer` +0x48 `Stop`, +0x34 `SetCurrentPosition(0)`, +0x30 `Play`.
- `idle_frame_update` calls `insert_coin(3)` when bit `0x20000` of the per-frame flags at `g_game_input` is set and the state at `g_scene_state` (`0x0043a59c`) is not `0x12`.
- `draw_credit_display` (`0x00404f20`) draws credits as `g_coin_units / g_eeprom_image.coin1_coins_per_credit`, the remainder, and the coins-per-credit value, or a sprite when coin1 is 0 or `g_eeprom_image.event_mode` is set.
- `set_default_coin_options` (`0x004174b0`) sets both coin settings to 0, recomputes the checksum of the 8 option bytes starting at `g_eeprom_image.event_mode` (stored at `0x00edb308`), and clears the table at `0x00edb30c`.

### Text drawing

- `draw_text_printf` (`0x004068a0`) formats with `vsprintf` into a stack buffer, disables `GL_TEXTURE_2D`, and calls `draw_text_string` (`0x00406820`).
  - That draws bytes below 0x80 with `bitmap_font_draw_ascii` (8 px advance) and high-bit two-byte pairs with `bitmap_font_draw_hangul_johab` (16 px advance).
  - The first argument is `g_han` (`0x00ed07f4`), the text-printer object created in `init_subsystems`: it is a `Printf(x, y, fmt, ...)` method.
  - `draw_setup_button_help` calls it as `(g_han, 0.0, 16.0, "PUMP IT UP (PREX 3 / %d)", get_build_number())`.
  - `han_ctor`/`han_dtor`/`han_scalar_deleting_dtor` only set the vtable.

### Players and credits

- `g_game_flags` (`0x0043ff38`): bit 0 P1 joined, bit 1 P2 joined; bits `0x10/0x20/0x80/0x100/0x200/0x400/0x800` follow the step-mode switch (see Step charts); `0x40` is set for song-select channel 6; `0x100000` marks demo play (`-demo`).
- `get_credit_count` returns `g_coin_units / g_eeprom_image.coin1_coins_per_credit`, or 99 when coins per credit is 0 or `g_eeprom_image.event_mode` is set. `consume_credit` subtracts one credit. `get_coin_units_or_free` returns the raw units, or 99 in those two cases.

## EEPROM (option storage)

Settings, bookkeeping and high scores are kept in a serial EEPROM, written one bit at a time.

- Bit-banged 93Cx6-style serial EEPROM through the port driver.
  - Port `0x2ae` is the output latch, mirrored at `g_port_2ae_eeprom_shadow` (`0x00441360`): bit 1 is pulsed as the clock (`eeprom_clock_high`/`eeprom_clock_low`), bit 2 carries the outgoing data bit (`eeprom_data_in_high`).
  - Port `0x2ac` bit 0 is the data read back.
- `eeprom_send_opcode` shifts 3 bits (start bit + 2-bit opcode); `eeprom_send_address` shifts 10 address bits.
- `eeprom_read_word`: opcode 6 (READ), address, then `eeprom_shift_in_word` clocks in 16 bits from port `0x2ac`.
- `eeprom_write_word`: opcode 5 (WRITE), address, data, then polls port `0x2ac` bit 0 until it is set (ready).
- `eeprom_write_enable` / `eeprom_write_disable`: opcode 4 with address `0x300` / `0` (EWEN / EWDS). They bracket both block functions.
- `eeprom_read_block` / `eeprom_write_block` move `size/2` 16-bit words.
- `load_eeprom_options` (`0x004176b0`) reads 0x800 bytes into `g_eeprom_image` and checks ident `0x312e3358` (`"X3.1"`) at +0x68c.
  - On mismatch it prints `"Warning - ident mismatch"`, then calls `reset_eeprom_options` and `save_eeprom_options`.
  - It then compares the stored Adler-32 at +0x690 against the 8 bytes at +0x7e8 (`0x00edb460`, which hold the coin settings), and on mismatch prints `"Warning - EEPROM chksum err"` and calls `reset_eeprom_options`.
- `save_eeprom_options` writes the ident and checksum, then `eeprom_write_block(g_eeprom_image, 0x800)`.
- `reset_eeprom_options` fills the image with `0xFF`, then calls three default-setting functions (`set_default_game_options`, `set_default_coin_options`, `set_default_highscores`).

### Functions

- `load_eeprom_options`, `save_eeprom_options`, `reset_eeprom_options`, `eeprom_read_block`, `eeprom_write_block`, `eeprom_read_word`, `eeprom_write_word`, `piu_adler32`, `adler32_buffer`

### Data

- `g_eeprom_image` (`0x00edac78`, 0x800 bytes)

## Keyboard key map

How keyboard presses reach the game.

- `load_piukey_config` (`0x00403db0`, log string `"KEYInitialize : LOADING PIUKEY.CFG"`) sets 18 default scan codes in `g_piukey_scancodes`: `Z X C / A S D / Q W E` and numpad `1 2 3 / 4 5 6 / 7 8 9`. If `piukey.cfg` opens (`"rt"`), it reads two lines of nine `"%02x"` values over them.
- Nothing else reads `g_piukey_scancodes`, and the keyboard step state it was meant for is dead in this build.
  - `main_window_proc` sets `g_kb_p1_step_pressed[pos]` / `g_kb_p2_step_pressed[pos]` (indexed by numpad position: 1 LD, 3 RD, 5 C, 7 LU, 9 RU) on the first key-down of hard-coded virtual keys: Z C S Q E for P1, and END PGDN CLEAR HOME PGUP for P2.
  - It uses `g_kb_p1_step_held` / `g_kb_p2_step_held` to filter auto-repeat and clears the flag on key-up.
  - `idle_frame_update` zeroes both arrays every frame, but no code reads them.
- What the game does use: `g_key_scancode` (`0x00ed07d0`, `MapVirtualKeyA` scan code, with navigation keys remapped to `0x66`–`0x6f` for the console) and `g_key_char` (`0x0093cc9c`, the character).
  - `idle_frame_update` maps them to: `` ` `` (0x29) console toggle, Esc back to attract, F9 (0x43) screenshot, function keys and 1–9 through `apply_keyboard_game_input` (test/service/clear/coin buttons, speed 1x–8x), or `console_handle_key` while the console is open.
- Original bug: `VK_DELETE` falls through into the `Q` case in `main_window_proc`, so Delete also sets the (unused) P1 LU flag.
- `g_window_active` (`WM_ACTIVATE`) is write-only. Minimizing the window posts `WM_CLOSE`, which shuts the game down.

## Texture manager, sprites and resource packs

Pictures are loaded from resource packs into OpenGL textures.

- `tm_init` (`0x004196b0`) logs `"TM : tmInit()"` and the `GL_EXTENSIONS` string, gets `glColorTable` through `wglGetProcAddress`, sets a flag when `GL_EXT_paletted_texture` is present, and clears the texture slot table at `0x00efd198` (0x34 bytes per slot).
- `tm_load_texture` (`0x004197a0`) finds the name in the slot table or takes a free slot (`"TM : Texture Full - Empty slot not found"`), decodes the image (`"TM : tmLoad( %s ) fail"` on error), then `glGenTextures`/`glBindTexture`/`glTexParameter*`/`glTexImage2D`.
  - The GL format is chosen by a per-slot type (RGBA, RGB, alpha, or color-index through `glColorTable`).
  - It returns the slot index.
- `sp_load_sprite` (`0x0041a2b0`) dispatches on the file extension: `tga` → `sp_load_targa` (`"TM - SPRITE : _spLoadTarga"`, one texture as one frame), `spr` → `sp_load_spr` (`"_spLoadSPR( %s )"`), `sp2` → `sp_load_sp2` (`"_spLoadSP2( %s )"`).
  - The SPR/SP2 loaders read text lines from the open resource pack and dispatch on keywords.
- `res_load` (`0x0041d7f0`) loads a resource pack.
  - It reads a 0x18-byte header and 0x2c-byte directory entries into `0x0130956c`, then the data block.
  - It checks the whole block (`"Res_load Error : %s (Check sum error)"`, returns -2) and then each entry, zeroing entries whose Adler-32 does not match.
  - A missing file gives `"Res_load Error : %s (Resource file not found)"`.
- `res_unload` (`0x0041d6c0`) zeroes the directory area that `res_load` fills.
- Pack files are read with overlapped Win32 I/O: `ovr_init` (`0x0041d670`, clears the directory and creates the auto-reset event), `ovr_fopen` (`CreateFileA` with `FILE_FLAG_OVERLAPPED`), `ovr_fread` (`ReadFile` + `WaitForSingleObject(event, 3000)`, retries, logs `"ovr_fread() : Timeout Error"` and counts timeouts shown by `/drawfps`), `ovr_fclose` (`CloseHandle`).
- Entries inside the loaded pack are read like files: `res_fopen(name)` (directory lookup with `_strcmpi`, returns a handle slot), `res_fread(buf, size, count, h)`, `res_fgets(buf, max, h)` (turns `\r` into `\n`; used by the SPR/SP2 parsers), `res_fclose(h)`.
- `tm_load_texture` decodes images with `tm_decode_png_from_res` (`0x00419b50`).
  - It opens the entry with `res_fopen` and runs the libpng 1.2.5 read sequence:
    - `png_create_read_struct("1.2.5")`, `png_create_info_struct`, `png_set_read_fn(png_read_from_res_callback)`, `setjmp`, `png_read_info`, `png_get_IHDR`, `png_set_palette_to_rgb` (only for paletted images when `GL_EXT_paletted_texture` is missing), `png_read_update_info`, `png_get_PLTE`, `png_get_rowbytes`, `png_read_image`, `png_read_end`, `png_destroy_read_struct`.
  - PNG color types 0/2/3/4/6 map to the slot's GL format code (3/2/4/0/1).
- `load_startup_resources` (`0x00404050`) calls `res_load("BGA_00.DAT")`, loads textures `font.tga` and `dec00.tga`, loads about 30 sprites (`arrow54x.sp2`, `arrowETC.sp2`, `arrowf.spr`, `01`–`05.spr`, `w01`–`w05.spr`, `m01`–`m05.spr`, `HD0x.SPR`, `BT_MC0x.SPR`), then `res_unload`.
  - `load_bga00_and_font` (`0x00406170`) does only the pack and `font.tga`.

### Functions

- `tm_init`, `tm_load_texture`, `sp_load_sprite`, `sp_load_targa`, `sp_load_spr`, `sp_load_sp2`, `res_load`, `res_unload`

## ExFile archives and the main.vsl 3D background

A second archive format, used by stages with a 3D background.

- `ex_file_open(name)` (`0x0041dbb0`) opens the archive:
  - it refuses when `g_ex_file_handle` is already open
  - calls `init_ex_file` (clears 10 handle states to -1)
  - probes with `ovr_fopen`/`ovr_fclose`, calls `pump_set_dir(0)`, reopens
  - reads a 0x4c-byte header, and checks the 16-byte magic ``"fa!^`;_}<= ~..~"`` before reading `Num` 0x28-byte entries (name, location, size).
  - The log strings start with `"ExFileOpen:"`.
- Entries are read with `ex_fopen(name)` (lower-cased name match with `_strlwr`; at most 10 handles, `fp == 9` is the last), `ex_fread` (seeks by setting the overlapped offset to the entry position, then `ovr_fread`), `ex_fclose`, and `ex_file_close` (resets all handles and closes the archive).
- Working directory handling:
  - `WinMain` copies `GetCommandLineA()`, cuts it at the last `\` and calls `SetCurrentDirectoryA`, then logs `"CurrentDirectory : %s"`.
    - This is the directory change to the executable's folder.
    - No command-line argument selects a directory.
    - The cut is taken over the whole command line, so a quoted program path or an argument containing `\` would give a wrong directory; on failure the current directory is left as it was.
  - `init_subsystems` saves `_getcwd()` (at most 0x78 chars) in `g_start_directory`.
  - `pump_set_dir(advance)` (`0x004045d0`) does `_chdir(g_start_directory + g_dir_suffixes[g_dir_suffix_index & 1])`, incrementing `g_dir_suffix_index` only when `advance != 0`.
    - All 9 call sites pass 0, and both `g_dir_suffixes` entries (`0x0043a5a0`) point to `g_empty_string` (`0x00ed080c`, a never-written zero dword also used for blank console lines).
    - So in this build it always changes back to the startup directory.
  - Callers: `init_subsystems`, `bga_load`, `load_song_banner_textures`, `load_stx_step_file`, `ex_file_open`, `name_entry_init` (2×), `highscore_screen_init` (2×). In each case it runs just before opening a relative path.
  - Leftover of an unfinished or disabled feature: the three pointers right after `g_dir_suffixes` (`0x0043a5a8`, `g_unreferenced_string_ptrs`) point to `"\DATA2"`, `"\DATA1"` and `"\"Te echo de menos. Darka\""`, and no code reads them.
    - The suffix-and-toggle design (`advance` increments the index, `& 1` picks one of two suffixes) was meant to switch between `DATA1` and `DATA2` subdirectories of the start directory.
    - In this build the active suffixes are empty and `advance` is never set, so it never switches.
  - The game itself never changes the working directory anywhere else: the only callers of `SetCurrentDirectoryA`/`_chdir` are `WinMain` and `pump_set_dir`. Whatever moves the working directory is outside the game code, or nothing does in this build.
  - `ex_file_open` probes the archive with `ovr_fopen`/`ovr_fclose`, calls `pump_set_dir(0)` and then opens it for real, so the call restores the working directory before the open.
  - For the port it can be a no-op or a `chdir` to the data directory.
- `start_stage` first tries `ex_file_open("BGA\%s.DAT")`.
  - If that works, the stage background is the 3D scene `main.vsl` inside the archive: `load_vsl_scene` (`0x00403240`) reads a model count (max 99), loads each model with `vsl_model_load` (texture list and 0x18-byte parts), then reads a per-frame table of 12-byte entries.
  - `play_stage_frame` draws it with `draw_vsl_scene` (`gluPerspective`, `gluLookAt`, up to 3 `vsl_model_draw` calls per frame).
  - Otherwise the background is a normal BGA (`bga_load`).

## sgl texture/material layer and VSL models

The layer that draws the 3D backgrounds: textures, materials and models.

Function names come from their own `sgl_*` error strings where present.

- Texture side: `sgl_load_image` picks `sgl_load_png` or `sgl_load_bmp` by extension (`split_path_name_ext`);
  - `sgl_registry_file_name` reads color/alpha file-name lists from ExFile `.txt` entries (`ex_fgets`, `split_whitespace_tokens`, `;` comments)
  - `sgl_mix_image`, `sgl_merge_alpha_image`, `sgl_create_gl_texture`, `sgl_get_blank_texture_slot`, `sgl_find_texture`, `sgl_bind_texture`, `sgl_delete_one_texture`, `sgl_delete_all_textures` (500 slots).
  - Animated textures: `anim_texture_load/alloc/init/free/release_arrays/bind_frame`.
- Table setup: `init_vsl_and_sgl_tables` (from `init_subsystems`), `sgl_clear_material_table`, `sgl_clear_texture_tables`; `sgl_free_materials_and_textures` (from `unload_vsl_scene`); `sgl_find_material_lowercase` (`str_to_lower_inplace` + `sgl_find_material`).
- Material side: `sgl_create_material` (500 slots; per-key RGBA arrays allocated by `material_alloc_keys`), `sgl_find_material`, `sgl_get_blank_material_slot`, `sgl_delete_material`, `sgl_get_material_diffuse`, `apply_material_gl_state` (`glMaterialfv` ambient/diffuse/specular/emission/shininess, blend and wrap flags).
- VSL models: `vsl_load_material`, `vsl_find_material`, `vsl_apply_material`, `vsl_free_material`, `vsl_mesh_load` (materials, triangle counts, x/y/z/u/v vertices, one 4x3 matrix per frame via `vsl_read_matrix_4x3`), `vsl_mesh_draw`, `vsl_mesh_free`, `vsl_model_free`, `unload_vsl_scene`.
- BGA files: `bga_parse_bga2` (`"Error in BGA : PIC[%d]"`; 50 layers, up to 300 events of 0x40 bytes) and `bga_parse_legacy` (0x2c-byte events converted, then stamped `"BGA2"`).

## Text rendering, console UI and chart modifiers

Fonts, the debug console on screen, and the options that rearrange a step chart.

- Fonts:
  - `font_tga_draw_glyph` (`font.tga`, ASCII 0x21-0x7f, 8x15)
  - `bitmap_font_draw_ascii` (8x16 bitmaps at `g_ascii_font_8x16` (`0x0043acf8`), drawn as `GL_POINTS`)
  - `bitmap_font_draw_hangul_johab` (16x16 Hangul composed from initial/medial/final pieces after `hangul_ks_to_johab`)
  - `big_font_draw_glyph`/`big_font_draw_glyph_centered` (`FONT1`-`FONT4.TGA`, 58-character set at `g_big_font_charset` (`0x0043fd74`), `big_font_char_index`)
  - Printf wrappers: `big_font_printf_20px`/`big_font_printf_24px`.
  - Numbers: `draw_number_digits`, `draw_digit_font_tga`, `draw_small_number`, `draw_number_rolling`/`draw_number_rolling_p1` (result counts), `draw_two_digit_number_font4`.
- Name entry wheel: `name_entry_draw_wheel` animates 9 characters with `lerp` and draws each with `name_entry_draw_wheel_char` (`AL_FRAME.SPR` + scaled glyph).
- Debug console UI:
  - `console_toggle` (key code 0x29) flips `g_console_open`.
  - While open, `idle_frame_update` calls `console_handle_key` (insert/overwrite via `console_init_insert_mode`, Backspace, Delete, Home/End/Left/Right on `g_console_cursor`, Up/Down through the 8-entry history, Enter -> `console_execute_command`).
  - `console_draw` draws it (10 scrollback lines via `console_draw_line`, input line, blinking cursor).
- Chart modifiers applied by `start_stage`:
  - `apply_mode_sync` (`/mode` "sync", flag `0x1000`: copies P1 columns to P2)
  - `apply_mode_random` (`0x40`: `shuffle_columns_range`, keeping long notes intact via `count_long_notes_in_range`/`get_long_note_code`, random numbers from CRT `rand`)
  - `apply_mode_mirror` (`0x20`: swaps LD<->RU and LU<->RD)
  - `clear_outer_columns_for_half_double` (`g_game_flags & 0x80`: clears columns 0, 1, 8, 9).
- HUD: `draw_mode_and_stage_icons` (selected channel, per-player `/mode` icons, stage sprite `m01`-`m05` by `g_stage_number`, flashing DEMO label in demo play); `play_attract_light_pattern` (8-step lamp table on the start screen).
- `/testmode` loop: `testmode_run_next_song` walks songs and modes, prints `"%d (%d) in %d mode (Loop : %d)"` and runs `"/testmode2 %d %s"`.

## Song select internals

The song list, its pictures and timers, the step codes and the second player joining.

- Song list: `enable_all_song_slots`, `build_song_list_for_mode` (enabled slots of the current mode list into `g_song_list`, count `g_song_list_count`), `wrap_song_list_index`; the `S` slot's second byte is the difficulty shown by `draw_difficulty_icons` (`difflcul.spr`, or the animated `diffnigh.spr` for nightmare).
- Banners: `load_song_banner_textures` (`BGA_90.DAT` pack; 16-byte table entries with texture and two song numbers), `draw_song_banner`, `draw_banner_half`, `song_select_draw_banner_intro`, `song_select_draw_banner_carousel`.
- Title card: `show_title_card("T%s")` decodes `TITLE\T<song>.PNZ` (`decode_file` + `decode_png_from_memory`) and shows it full screen with `show_fullscreen_rgb_640x480`.
- State:
  - Data: `g_stage_slots` (`StageSlot[450]`, STAGE.CFG `S` lines in file order; Stage.cfg has 324) and `g_song_mode_lists` (`SongModeList[10]` of first slot and count per `MODE` block; Stage.cfg has 9; an 11th block would overwrite the step-code buffer).
  - Current list: `g_song_list_mode` (list for the channel), `g_song_list_cursor[7]` (position per list, kept across stages), `g_prev_select_channel` (drives the channel-change animation).
  - Timing: `g_song_select_list_frame` (banner intro below 60 frames; preview auto-starts after 80), `g_song_select_move_frame` (held-panel repeat), `g_song_select_seconds_left` (60-second countdown, tick sound below 11), `g_song_select_highlight_panel` (pressed arrow: 1/3 change song, 7/9 change channel).
  - Preview and confirm: `g_song_preview_playing` (`AUDIO\D%03d.AUD` preview) and `g_song_select_centre_pressed` (the first centre press starts the preview, the second confirms).
  - Unused: `g_song_select_digit_textures` (`0_3`/`4_7`/`8_9.TGA`) are loaded but never read.
- Late join: `song_select_handle_late_join` lets the other player join with a credit (switching doubles channels to channel 6).
- Step codes: `song_select_feed_step_codes` pushes each player's panel presses into 9-, 5- and 6-step shift buffers (`push_step_code_buffer9/5/6`).
  - `check_step_codes_p1`/`check_step_codes_p2` compare them with three code tables:
  - `g_step_codes_9` (`0x004402f0`) (five 9-step codes: random speed `0x200`, mirror `0x20`, random `0x40`, `0x400`, alternating speed `0x800`)
  - `g_step_codes_5` (`0x00440320`) (two 5-step codes: cycle speed 2x/3x/4x/random/off; toggle `0x10`/`0x80`)
  - `g_step_code_reset` (`0x0044032c`) (one 6-step code: clear all modifiers)
  - A match toggles `g_mode_flags`/`g_p2_mode_flags` and plays wave 2 on a change.
  - Code sequences (game input bits 1 DL, 2 DR, 4 CN, 8 UL, 0x10 UR); names from the community list `pumpitupdev/piu-game-docs` `game/14-prex3.md` where it has them:
    - `DL DR DL DR DL DR` Cancel: `g_mode_flags = 0`, `g_game_flags &= 0xfff`.
    - `UL UR UL UR C` Velocity: each entry steps 2x (`0x2`) → 3x (`0x4`) → 4x (`0x8`) → random velocity (`0x200`) → off. `start_stage` turns the bits into `g_p1/p2_high_speed`.
    - `UL UR DL DR C` Vanish/Nonstep: each entry steps `0x10` → `0x80` → `0x90` → off. With `0x10`, `draw_and_advance_step_rows` fades notes out below y 196 (alpha `(256 - y) / 60`); with `0x80` it draws them at alpha 0.
    - `DR DL UR UL DR DL UR UL C` Mirror (`0x20`); `UL UR UL UR DL DR DL DR C` Random Step (`0x40`, not on channel 7); `UL UR UL UR UL UR UL UR C` Random Velocity (`0x200`, clears the speed bits).
    - Not in the community list: `UL DL UR DR DR UL UR DL C` toggles `0x400` (called Freedom).
      - With it set, `draw_zone_p1`/`draw_zone_p2`/`draw_zone_double` skip the step zone, and `draw_mode_and_stage_icons` hides the modifier icons during play.
      - `DR DL UR UL DR UR DL UL C` toggles `0x800` (called Earthworm).
      - On each new row, `draw_and_advance_step_rows` sets `g_p1/p2_high_speed` to 3000/2000 on a 120-tick media-tick cycle when the block BPM is at most 180, or 2000/1000 on a 90-tick cycle above that.
      - The code and clears the speed bits and `0x200`.
  - Since the panels also move the channel (UL/UR) and the song (DL/DR), entering a code moves the selection as it goes. A code's final center step counts as the first center press (preview).
- Two players: P2 joins on song select by pressing its center panel while a credit is left (`song_select_handle_late_join`).
  - If P1 is on channel 3, 4 or 5 at that moment, both move to channel 6.
  - With both joined, UL from channel 0 and UR from channel 2 also lead to channel 6.
  - Channel 7 (`-dv`) is only tested, never assigned, in the game code.

- Other:
  - `sort_songs_by_play_count` (statistics order)
  - `set_default_highscores` (1,000,000 down to 9,000)
  - `save_screenshot_tga` (`".\\cap\\pr_%03d.TGA"`, key code 0x43)
  - `tm_find_texture`, `tm_get_blank_slot`, `tm_free_all_textures`, `tm_set_wrap_mode`, `tm_get_texture_info`, `tm_shutdown` ("TM : tmShutdown()")
  - `free_step_data`
  - SPR/SP2 keywords `T`/`TYPE` (`TILE`=1, `ANI`=2, `PATTERN`=3)/`NUM` (`spr_parse_frame_line`, `sp2_parse_frame_line`, `spr_parse_type_line`, `spr_parse_num_line`)
  - `parse_wave_riff`, `fill_sound_buffer`, `io_arcade_uninitialize`.

## The analyzed binary is the PC hack

- `bin/PIU32.EXE` (md5 `d3a7a2c4…`) differs from the unpatched copy (md5 `b25c9c95ea231c9fe7961fa9ee7cf683`) in exactly 15 bytes, all at the patch sites.
  - The arcade build that this source links to at the tag `v1.0-exact`, with the link time stamp and Rich header of `bin/PIU32.EXE` copied in, has that same md5 (see [PATCHES.md](PATCHES.md)).
- Lock checks: the three `CALL lockchip_self_test` at `0x00404543`, `0x00410d60`, `0x00417a06` are `MOV EAX,1`.
- Coins: `set_default_coin_options` stores 0/0 instead of 5/1 (`0x004174bd`, `0x004174c4`); `setup_coin_option_menu` has `XOR AL,AL` instead of `INC AL` for both coin settings (`0x00418871`, `0x0041888c`) and wraps COIN2 to 0 instead of 1 (`0x0041889d`). Together: free play only.
- A NOP patch at file offset `0x1cbc6`, found in a patch list for this game, is not applied to `bin/PIU32.EXE`.
- The rest of the PC port is done at run time by road24's mk5-loader (`x31.asi` + `iohook.dll`): port I/O and EEPROM hooks, the GIVEIO bypass, the `.AUD` overlapped-read fix.

**Rebuild:** `src/game` restores the unpatched logic for all five places (comments cite the file offsets).

## Lockchip (MK3 security chip) and encrypted files

The device on ports `0x2ae`/`0x2aa` is the MK3 "lockchip", the challenge-response security chip that pumptools emulates (`pumptools/src/main/sec/lockchip`: `sec_lockchip_start`/`sec_lockchip_step`; the same project's lock chip hook).

- It is the only hardware dependency of `.AUD` music, `TITLE\*.PNZ` title cards and resource-pack entries.

- The binary's 100 built-in test vectors (`g_lockchip_test_challenges`, `g_lockchip_test_lengths`, `g_lockchip_test_responses`) all match the pumptools algorithm with its **Prex 3** transform `{F0 E1 F9 78 7C FE C2 C0}` (100/100). No other game's transform matches more than 3 of the 100.
- `lockchip_dec_chunk` has the signature `dec_chunk(uint8_t len, const uint8_t *src, uint8_t *dest)`: it inverts the data bits, steps the chip once per byte plus one final step, and combines each pair of replies.

### Port protocol  (port `0x2ae` writes through `port_out_word`, shadow `g_port_2ae_shadow` at `0x00441648`; the EEPROM keeps its own latch copy at `g_port_2ae_eeprom_shadow` (`0x00441360`) and uses bits `0x01`–`0x04`)

- `lockchip_reset` (`0x0041cbf0`): bit `0x10` low, then high (each write issued twice). This is where the chip state restarts (pumptools `sec_lockchip_start`).
- `lockchip_begin` (`0x0041cc50`) clears bit `0x80`; `lockchip_end` (`0x0041cc80`) sets it again after the transfer.
- `lockchip_clock_low`/`lockchip_clock_high` (`0x0041cd10`/`0x0041ccf0`): bit `0x20`.
  - `lockchip_data_high`/`lockchip_data_low` (`0x0041ccb0`/`0x0041ccd0`): bit `0x40`.
  - The data line is inverted: a source bit of 0 sets `0x40`.
  - `lockchip_clock_low` and `lockchip_data_low` also clear bits `0x01`–`0x0f` of the shadow.
- Per bit (LSB first): clock low, set data, clock high, then read port `0x2aa` bit 0 into the reply byte.

### Key functions

- `lockchip_dec_chunk(len, src, dest)` (`0x0041cd30`): **the single replacement point.** Every chip use goes through it, and pumptools' `exchook_lockchip_dec_chunk` is a drop-in body for it, using the Prex 3 transform.
- `lockchip_decrypt_buffer(file_offset, data, size)` (`0x0041d220`, called by `decode_file`): passes `g_decode_key_block` through `lockchip_dec_chunk` 16 bytes at a time into `g_decode_key_stream`, then decodes each byte as `inv_bits(b) ^ g_decode_key_stream[(file_offset + i) & 0x3ff]`.
  - The 1024-byte table comes from the file and goes through the chip first.
- `decode_file(name, buf)` reads a 4-byte offset, the 1024-byte `g_decode_key_block`, then up to 0x3c001e data bytes. Callers: `open_music_via_temp_file` (`.AUD`) and `show_title_card` (`TITLE\T<song>.PNZ`).
- `res_decrypt_entry(data, size, key16)` (`0x0041d610`, called by `res_load`): passes the entry's 16-byte key through `lockchip_dec_chunk` and XORs the data with the 16 returned bytes, adding 0x54 to each key byte after use.
  - The per-entry Adler-32 check runs after decryption.
  - The pack directory itself is only descrambled with a fixed rolling XOR (`res_descramble_directory`: key starts at 0x5c, minus 0x3f per byte, no chip).
- `lockchip_self_test` (`0x0041ce80`): sends test vector `n % 100` through `lockchip_dec_chunk` and compares the result with `g_lockchip_test_responses`, counting passes and failures.
  - The unpatched binary calls it from `lockchip_startup_check` (`0x00404540`, 500 times at startup), `lockchip_stage_check` (`0x00410d60`, before each stage) and `setup_main_menu` (Lock OK/Err); a failure in the first two draws the screen-test grid with `"Lock Error!!!"` (`0x0043a7c0`) and hangs.
  - In this binary all three calls are patched to `MOV EAX,1`.

## Scene state machine (game flow)

`idle_frame_update` switches on `g_scene_state` (`0x0043a59c`) once per 60 Hz frame. Each handler draws its scene and writes the next state. Names come from the files each state loads, its strings, and its transitions. `GI_TEST` in most scenes ends the scene and goes to 0x11 (setup).

| State | Handler | What it does (evidence) |
| --- | --- | --- |
| 0x00 | `attract_cycle_next` | Rotates through 4 → 10 → `start_demo_play` → 0x1f on successive visits |
| 0x01–0x03 | `warning_screen_init/frame/end` | `BGA_R_WARN.DAT` for 900 frames, then 0 |
| 0x04–0x06 | `attract_bga81_init/frame/end` | `BGA_81.DAT` for 480 frames; leaves early when `get_coin_units_or_free() != 0` |
| 0x07–0x09 | `help_screen_init/frame/end` | `BGA_03.DAT` + `AUDIO\003.AUD`, up to 1800 frames; entered from the start screen when `g_eeprom_image.show_help` is set; a center step plays wave 3 and moves on to song select |
| 0x0a–0x0c | `start_screen_init/frame/end` | `bga_82.dat` + `AUDIO\082.AUD`; draws the credit display; with a credit, a P1/P2 center step calls `consume_credit` and sets bit 0/1 of `g_game_flags`; then help (if `g_eeprom_image.show_help`) or song select; times out to 0 |
| 0x0d | `next_stage_transition_frame` | Draws the `BGA_LT01`/`BGA_LT03` BGA for 40 frames, then 0x23 |
| 0x0e | `start_stage` | Same handler as the console `/play` and `run` commands (see Step charts) |
| 0x0f | `play_stage_frame` | Gameplay (see below) |
| 0x10 | `end_stage` | Frees textures, lights off, returns to 0 (or continues `/testmode`) |
| 0x11–0x13 | `enter_setup_menu`, `setup_menu_frame`, `exit_setup_menu` | Service menu (see Setup menu); exit goes to 4 |
| 0x14 / 0x15 | `stage_outro_to_result_frame` / `stage_outro_to_end_frame` | Draws frames of the stage BGA, then 0x18 / 0x17 |
| 0x16 | `stage_break_screen_frame` | `BGA_083.DAT` + wave 7, then 0x17; entered from gameplay when STAGE BREAK applies (see below) |
| 0x17 | `game_end_screen_frame` | `BGA_84.DAT`; then `save_eeprom_options`, resets `g_game_flags`, `g_mode_flags`, `g_stage_number` and the speeds, back to 0 |
| 0x18–0x1a | `result_screen_init/frame/end` | `BGA_83.DAT` + `AUDIO\83.AUD`; per-player counts and grade by ratio band (≥1.0 with 0 at +0x4c, 0.9, 0.8, 0.7, 0.6); the end routine advances `g_stage_number` and chooses `BGA_LT01` → 0x0d, `BGA_LT03` (all three stages ≥ 0.9), name entry 0x1b (`find_highscore_rank != -1`) or 0x17 |
| 0x1b–0x1e | `name_entry_init`, `name_entry_intro_frame`, `name_entry_input_frame`, `name_entry_end` | `BGA_085.DAT`, `FONT1`–`FONT4.TGA`, `AL_FRAME.SPR`, `AUDIO\085.AUD`; LD/RD cycle characters, center enters; 4 characters, default `"PUMP"`; `insert_highscore(score, name)`; then 0x17 |
| 0x1f–0x22 | `highscore_screen_init`, `highscore_screen_fadein_frame`, `highscore_screen_scroll_frame`, `highscore_screen_end` | `BGA_084.DAT`, rank/name/score of the top 20; coins go to 0x0a |
| 0x23 | `song_select_init` | `BGA_099.DAT`, `difflcul.spr`, `diffnigh.spr`, digit textures `0_3`/`4_7`/`8_9.TGA`; then 0x24 |
| 0x24–0x26 | `song_select_intro_frame`, `song_select_frame`, `song_select_confirm` | 60-second countdown (`get_scene_timer_ticks`); UL/UR change `g_select_channel`, LD/RD change the song, the first center step plays the preview `AUDIO\D%03d.AUD` and the second confirms; confirm increments `g_eeprom_image.song_play_counts[song]` and runs `"run %d -n|-h|-c|-hd|-d|-nm|-dv"` through `console_execute_command` |

### Gameplay frame (`play_stage_frame`, state 0x0f)

- Reads `get_media_tick()` each frame and draws the stage BGA at `tick/4`, either with `bga_draw_frame` or through the `main.vsl` path when that resource has the expected magic.
- Ends the stage and goes to 0x18 when the step data is exhausted or when `music_poll_complete()` reports `EC_COMPLETE`. In demo mode (`g_game_flags & 0x100000`) it calls `end_stage` instead, either when a coin is inserted or after 0x20d0 ticks.
- STAGE BREAK: when `g_eeprom_image.stage_break != 0` and `g_stage_number >= g_eeprom_image.stage_break - 1`, a player with field +0x5c (initialized to 500) ≤ 0 goes to 0x16. A player with field +0x54 > 50 also goes to 0x16.
- `draw_gauge_bar(player)` draws the life gauge (width `gauge/6`, flashing when full, red when `gauge < 180`). In two-player channel 6, `play_stage_frame` draws both `max_combo` values and a 1000/2000/3000 comparison sprite with `max_combo_draw`.
- Key code 0x58 fills both players' result fields with fixed values (500/400/300/200/100, 900, score 123456, ratio 1.0) and jumps to 0x18 (debug shortcut).
- Per-player state is `g_players[2]` (`0x00ed50a0`, struct `PlayerState`, 0x98 bytes each), cleared by `start_stage`; see "Judgement and scoring".

## Judgement and scoring (play engine)

How a step is judged and what each judgement does to score, combo and life gauge.

- `judge_player_steps` (`0x0040d820`), called from `play_stage_frame` per active player, compares each row's timer (`0x00ed5350[]`) with the four (low, high) pairs in `g_judge_windows` (`0x00ed531c`).
  - `start_stage` sets those pairs from `g_eeprom_image.game_level`.
  - When a pressed panel's note (codes 1, 10, 11, 12; bit 7 marks a judged note) falls inside pair *n*, the judgment is *n*; rows that pass the last window are judgment 5.
  - The result goes to `PlayerState.judgment`, and the final switch applies it:
  - 1: `perfect`/`dv_perfect`++, `combo`++, `miss_combo` = 0, score += 1000 (+1000 more when combo ≥ 4), `gauge += gauge_factor*12/1000`, `gauge_factor += 20`
  - 2: `great`++, `combo`++, score += 500 (+1000 when combo ≥ 4), `gauge += gauge_factor*10/1000`, `gauge_factor += 16`
  - 3: `good`++
  - 4: `bad`++, `combo` = 0, `gauge -= 50`
  - 5: `miss`++, `combo` = 0, `miss_combo`++, `gauge -= gauge*500/2000 + 20`
  - Then `max_combo = max(max_combo, combo)`, `gauge_factor` is clamped to a level-dependent range, and `score_judge = (perfect + 0.9·great + 0.6·good − 0.5·bad − miss + 0.03·max_combo) / total`; event mode drops the max-combo term.
- Note codes (enum `StepNote`): 1 normal, 2 STEPG, 3 STEPW, 4 ATTENTION, 5 STEPB, 10/11/12 long start/middle/end; bit 7 marks a judged note.
  - A STEPG hit increments `stepg_count` and yields judgment 6; STEPW increments `stepw_count` and yields 7; both are detected by comparing with `prev_stepg_count`/`prev_stepw_count` and are shown 40 frames instead of 25.
  - ATTENTION sets `attention_flag` (+0x74) in the note scroller.
  - In division mode (`g_game_flags & 0x100`) the scroller compares the block's `div_step_g`/`div_step_w` and stores 1/2/3 in +0x78.
- `play_stage_frame` uses these fields: `miss_combo > 50` or `gauge ≤ 0` (with STAGE BREAK) ends the stage; the result screen grades by `score_judge` with the top grade requiring `miss == 0`; `max_combo` is drawn with the counts.
- `autoplay_press_due_notes` (`0x0040d580`) injects `GI_*` bits for due notes. Its column map gives the STX row layout: P1 columns 0–4 = LD, LU, CN, RU, RD (`GI_P1_1`, `GI_P1_7`, `GI_P1_5`, `GI_P1_9`, `GI_P1_3`); P2 columns 5–9 the same with P2 bits.
- `update_p1_block_speed`/`update_p2_block_speed`: take the current block's `STXBlockHeader.bpm` and `high_speed` (falling back to `g_p1_high_speed`/`g_p2_high_speed`), and `play_stage_frame` eases the scroll speed toward that value by up to 50 per frame.

### Judgement facts

- The judgement switch updates `dv_perfect`/`perfect`, `combo`, `miss_combo`, `max_combo`, `gauge`, `gauge_factor` and `score_judge` of `PlayerState`, with 1000 points for a perfect, 500 for a great, a 1000 combo bonus and an event-mode formula. The key-0x58 shortcut sets a fixed clear state.
- Types: struct `PlayerState`, enum `Judgment` (1 PERFECT … 5 MISS, 6 STEPG, 7 STEPW), struct `STXBlockHeader` (`bpm`, beat fields, `div_*` pairs, `high_speed` at +0x60), struct `STXBlock` (header + `num_lines` + line pointer), arrays `g_stx_blocks[50][10]` and `g_stx_light_blocks[50][10]`.

## Gameplay drawing

What is drawn during a song.

The roles below are established; per-sprite details are not decoded.

- `draw_and_advance_step_rows(column_base)` (`0x0040b1e0`): for each upcoming row it computes the row position from the beat count (`60 / beat_split` per row, `start_pos * 2.4` at block starts) and draws it at `y = 376 - scroll_speed * position * 0.001`; 376 is the judgment line.
  - It stores each row's timing in `g_row_timers[20]` (the values `judge_player_steps` compares with `g_judge_windows`), draws each column's note sprite by code (1 tap; 10/11/12 hold head, body and tail via a stretched draw; 2, 3 and 4 other codes), and applies `/mode` speed effects (random 1x–4x every 48 rows for flag `0x200`, alternating speed by block BPM for `0x800`).
  - At a block boundary it advances `PlayerState.block_index`, clears the per-block counters, reloads the block speeds (`update_p1/p2_block_speed`) and recomputes `g_judge_windows` from `g_eeprom_image.game_level`.
- Division mode (`g_game_flags & 0x100`, step mode 7): each `STXBlockHeader` has ten (min, max) ranges `div_perfect` … `div_step_c`.
  - On each judged note, `judge_player_steps` checks the per-block counters of `PlayerState`, in order: `dv_perfect`, `dv_great`, `dv_good`, `dv_bad`, `dv_miss`, `stepg_count`, `stepw_count`, `stepa_count`, `stepb_count`, `stepc_count`.
  - It checks them against the ranges of each of the next block's 10 sub-blocks (a range of 0,0 is ignored).
  - The last sub-block whose ranges all match is stored in `next_sub_index`, and at the block boundary `draw_and_advance_step_rows` sets `block_sub_index` to it.
  - So the player's judgements in one block choose which variant of the next block is played.
  - `stepa_count`, `stepb_count` and `stepc_count` are compared but never incremented in this build.
  - `div_step_g_w_compare` (`+0x78`) is set per block (1, or 2/3 from comparing the step-G and step-W minimums) and never read.
- Panel lookup tables used by `judge_player_steps`: `g_panel_column[10]` (numpad panel position → chart column) and `g_panel_input_mask[2][10]` (position → `g_game_input` bit per player).
- Scroll speed: `update_p1/p2_block_speed` set `g_p1/p2_target_speed` (block `high_speed` or the player's `g_p*_high_speed`), and `play_stage_frame` eases `g_p1/p2_scroll_speed` toward it by at most 50 per frame. The gauge fill throbs with the beat through `g_gauge_beat_pulse[60 - g_beat_phase]`.
- `draw_judgment_and_combo(player)` (`0x0040d220`): when `PlayerState.judgment` is set, copies it to `display_judgment` and starts `judgment_display_timer` (25 frames, 40 for results 6/7); draws the judgment sprite for 1–5 with a scale/fade animation, and while `combo` or `miss_combo` is above 3, a combo label and the number via `combo_draw` (miss combo in red).
- `draw_panel_press_flash(player)` (`0x0040a9c0`): per-panel counters at `0x00ed52f0+` that `play_stage_frame` zeroes on each panel press; draws a growing, fading sprite for 16 frames.
- `draw_hit_effects(column_base)` (`0x00409fa0`): per-column counters at `0x00ed52e4+` zeroed by `judge_player_steps` on a hit; draws a growing additive glow for 24 frames, plus a held-note sprite while the flag at `0x00ed53cc+` is set (note codes 10–12).
- `draw_zone_sprites_with_beat_glow(column_base, beat_phase, wide)` (`0x0040adb0`, from the disassembly): draws the `01.spr` sprite for one side (shifted 320 px for column base 5), adds `02.spr` with additive blending while `g_beat_phase > 40`, and uses `HD01/HD02` or `w01/w02` in double modes.
  - Wrappers: `draw_zone_p1`, `draw_zone_p2`, `draw_zone_double`.
- `draw_gauge_bar(player)`: life gauge, width `gauge/6`, flashes when full, red below 180. `max_combo_draw`: 3-digit number or 1000/2000/3000 comparison sprite in two-player channel 6.
- `draw_textured_frame_quad` (`0x0041a170`) binds a frame record's texture and draws its rectangle with its texture coordinates; `draw_line`, `draw_solid_rect` draw untextured primitives.

## Cabinet lights

The lamps on the cabinet and how a song drives them.

- `light_p1_ccfl`/`light_p2_ccfl` (panel lights), `light_neon` (`0x0041b0c0`, `g_ccfl_cmd.p1` bit `0x400`) and `light_halogen(on, mask)` (`0x0041b0f0`, bits in `g_ccfl_cmd.p2`; called with `0x600` and `0x180`).
- The lamp bits are neon `0x400`, left halogen `0x600` and right halogen `0x180`. `light_all`'s masks are panel lights and neon (`0x47c`) on P1, and panel lights and halogens (`0x7fc`) on P2.
- `play_lightmap` (`0x0040af30`), called every gameplay frame, walks `g_stx_light_blocks` in step with the song. Each of the three channels in a lightmap row turns its output on for 14 frames: halogen L, halogen R and neon. The result screen also blinks halogen L/R.

## STAGE.CFG format

`STAGE.CFG` lists the songs and which of them each mode offers.

- `load_stage_cfg` (`0x00413480`) opens its argument with `"rt"` (`init_subsystems` passes `"STAGE.CFG"`), reads lines with `fgets` and dispatches on the first `strtok` token:
  - `T <id>:<bpm>:<name>` (fields separated by `:`) → `stage_cfg_parse_song`: appends a 0x4c-byte `SongEntry` (`int number`, `float bpm`, `char name[60]`, 8 unused bytes) to `g_song_table` (`0x00ed6fb4`) and increments `g_song_count`.
    - The name is what the statistics page prints.
    - Only `number` and `name` are ever read.
    - `bpm` is song metadata the engine ignores: gameplay timing comes from each STX block's own BPM.
    - The last 8 bytes are never written or read; no instruction references them.
    - The `Stage.cfg` in `assets/PIU` agrees: 50 of its 72 `T` BPMs equal the first normal-chart block BPM in the matching STX, and most of the others are rounded. 0.0 marks a song with no fixed BPM, or one the developers did not fill in.
  - `S <flag> <number>` → `stage_cfg_parse_slot`: appends a 4-byte slot (`byte enabled`, `byte flag`, `short number`) to the list at `g_stage_slots` (`0x00ed68a0`).
  - `MODE` → `stage_cfg_parse_mode`: records the current slot count as the start of the next mode's list (up to 11 lists, `g_song_mode_lists` (`0x00ed5838`)).
- After EOF it stores each list's length (difference of consecutive starts). `start_demo_play` picks a slot from these lists, and `song_select_confirm` maps the selected slot's song number back to the `T` table to count plays.

## Sprites, BGA and text drawing

How still pictures, animated backgrounds and text are drawn.

- `sp_draw_sprite` (`0x00419eb0`) draws a sprite record filled by `sp_load_sprite`: +0x20 type (2 = animated frame chosen by time, 3 = tiled grid, otherwise all frames), +0x22 frame count, frames at +0x2c (0x3c bytes each) drawn by `sp_draw_frame`.
- `bga_draw_layer_frame(bga, frame, layer)` (`0x00403d00`) draws one of the 50 layers (stride 0x5a70) through `bga_layer_draw`; `bga_draw_frame` does all 50.
- BGA data types: `Bga` (0x11aae4 bytes: `"BGA2"` magic, 3 header ints, 50 `BgaLayer` at +0x104), `BgaLayer` (0x5a70: 64-byte name, event count, an embedded `Sprite`, 300 `BgaEvent`), `BgaEvent` (0x40: x, y, rotation/scale center x/y, scale x/y, rotation in degrees, RGBA color, time, visible flag, blend mode).
  - Two `Bga` objects exist: `g_bga_scene` (`0x00815bc0`, used by most scenes) and `g_bga_result` (`0x006fb0d8`, stage outro and result screen only).
- `bga_layer_draw(layer, time)` finds the first event whose time is past `time` and `lerp`s position, scale, rotation and color between it and the previous event (the center comes from the previous event), then draws the layer's sprite with the previous event's blend mode (`set_blend_mode`).
  - Before drawing, RGB is multiplied by `g_bga_color_scale` and alpha by `g_bga_alpha_scale`; `bga_load` resets both to 1.0 and `bga_set_color_alpha_scale(rgb, alpha)` sets them (every caller seen passes 1.0, 1.0).
- **C, not C++:** the layouts below are plain structs and the code is plain C.
  - `Sprite` is `name[32]`, `type`, `frame_count`, `pattern_a`, `pattern_b` and `frames[64]` (`SpriteFrame`, 0x3c bytes each).
  - `BgaLayer` holds the picture events (`BgaEvent`); `bga_draw_frame`/`bga_draw_layer_frame` draw a frame or one layer.
  - Every `sp_*`, `bga_*` and `tm_*` function takes its object as the first stack argument (`[esp+N]`, never ECX at entry) and returns with a plain `RET`, so all are `__cdecl` with an explicit `Sprite *`/`Bga *`/`BgaLayer *` parameter.
    - Callers `push` the object and clean up with `add esp, n` (e.g. `push 0xed30f8; call sp_draw_sprite; add esp, 8`).
  - There is no class hierarchy for scenes: the only vtables are the three one-slot ones (`LogObject`, `Han`, `MediaPlayer`). Scenes are a switch on `g_scene_state`, and named commands are the `g_console_commands` table.
- `font_printf_8px` (`0x004062b0`): `vsprintf`, `tm_bind_texture(g_font_texture)` (`font.tga`), 8 px per character. `big_font_printf_24px` (`0x00406c00`): 24 px per character (name entry, high scores). `tm_bind_texture` (`0x00419aa0`) = `glBindTexture(GL_TEXTURE_2D, slot.gl_id)`.

## Debug console

The game has a built-in command console, which it also uses to start stages.

- `console_execute_command` (`0x00405c00`) copies the line into the history (`console_add_history`, 8 entries), splits it with `strtok` into `g_console_argc` tokens of 0x50 bytes at `g_console_argv` (`0x00ed0e08`), and calls the handler whose name matches token 0 (`_strcmpi`) in the `{name, handler}` table at `g_console_commands` (`0x0043a848`).
  - `console_printf` scrolls the console lines and `vsprintf`s into the newest one.
- Commands and handlers (help strings from `cmd_help`):
  - `/play`, `run` → `start_stage` (`/play step mode(-n, -h, -d, -c, -hd, -dv) [mp3name] - for step test`)
  - `/testmode` → `cmd_testmode` (`toggle testmode. [track] [mode] It will test all song. (loop)`), toggles `g_testmode`; `/testmode2` → `start_stage` with autoplay
  - `/autoplay` → `cmd_autoplay`, toggles `g_autoplay` (all ten panels held)
  - `/drawfps` → `cmd_drawfps`, toggles `g_draw_fps` (`draw_fps_overlay`: UPTIME, PLTIME, FPS, LOAD/ERR/TIMEOUT counters)
  - `/set s1|s2 value` → `cmd_set`, sets `g_p1_high_speed`/`g_p2_high_speed` ("1p's HighSpeed", "2p's HighSpeed"; number keys 1–8 also set 1000–8000)
  - `/mode nonstep|random|mirror|…` → `cmd_mode`, sets bits in `g_mode_flags` (`0x80`/`0x40`/`0x20`/`0x1000`)
  - `/highscore [add …]` → `cmd_highscore`, prints the table, optionally `insert_highscore`, then `save_eeprom_options`
  - `/history` → `cmd_history`; `/credit` → `cmd_credit` (`"PUMP IT UP : THE PREMIERE 3"`, `"(c) 1999-2003 Andamiro Entertain…"`, `"Developed by AM2"`); `/help`, `/h`, `-h`, `--help` → `cmd_help`
- `start_demo_play` builds `"%d -n -demo"` or `"%d -h -demo"` from the song table and executes `"run %s %d"`.

## Step charts (STX)

Step charts are `.STX` files with one chart per difficulty.

- `start_stage` (`0x00410340`) requires at least 3 tokens.
  - The third token selects the step mode: `-n` → 1 (`g_game_flags |= 0x10`), `-h` → 2 (0x20), `-c` → 4 (0x400), `-dv` → 7 (0x100), `-d` → 5 (0x200), `-hd` → 6 (0x80), `-nm` → 3 (0x800); a fourth token `-demo`/`-demo2` sets demo flags, otherwise it names the music.
- It then calls `load_step_by_name(name, mode)` → `"STEP\%s.STX"` → `load_stx_step_file`, loads `"BGA\%s.DAT"`, sets the speeds from `g_mode_flags`, decodes `"AUDIO\%s.AUD"`, waits 0x3c0 ticks (outside demo mode), starts the music, resets `g_media_tick`, and sets state 0x0f.
- `load_stx_step_file` (`0x004190d0`): `read_stx_header` reads 0x120 bytes into `g_stx_header` (type `STXHeader`).
  - It seeks to the offset for the requested mode (enum `StepMode`: 0 practice, 1 normal, 2 hard, 3 nightmare, 4 crazy, 5 full double, 6 half double, 7 division, 8 lightmap), reads a 4-byte value and 50 block counts, then for each block reads a compressed size and `uncompress`es it (2 MB limit) into a 0x80-byte block header plus 10-byte rows.
  - For modes 0, 1, 2, 4, 7 it copies columns 0–4 into 5–9.
  - A second pass reads the lightmap offset's blocks into 3-byte rows.
- The chart offsets start at +0xFC; the loader reads the mode blocks in a fixed order into a 2 MB buffer.

## Setup (service) menu and game options

The operator menu, its pages and the settings it changes.

- `enter_setup_menu` (state 0x11) resets `g_setup_page`/`g_setup_cursor`; `setup_menu_frame` (state 0x12) dispatches by `g_setup_page` and always draws `draw_setup_button_help` ("MOVE PAGE - TEST BUTTON", "EXIT - SERVICE BUTTON"). `GI_TEST` moves `g_setup_cursor`, `GI_SERVICE` selects.
- Pages (title string xrefs):
  - 0 `setup_main_menu` ("SETUP MENU")
  - 1 `setup_io_test_menu` ("I/O TEST MENU", includes `draw_io_test_sensors`)
  - 2 `setup_eeprom_test` ("EEPROM TEST")
  - 3 `setup_screen_test` ("SCREEN TEST")
  - 4 `setup_game_option_menu` ("GAME OPTION")
  - 5 `setup_coin_option_menu`
  - 6 `setup_sound_test` ("SOUND TEST")
  - 7 `setup_bookkeeping_menu`
  - 8 `setup_statistics_menu` ("STATISTICS MENU")
  - 9 exit (`exit_setup_menu` → state 4)
  - 10 `setup_clear_bookkeeping` ("CLEAR BOOKKEEPING DATA ?", zeroes the three counters).
- "EEPROM TEST" (`setup_eeprom_test`) writes the string `"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789…"` to the start of the EEPROM with `eeprom_write_block`, reads it back with `eeprom_read_block`, and shows SUCCESS or failure. It overwrites the start of the stored option block.
- "STATISTICS MENU" (`setup_statistics_menu`) lists `"%02d. %-24s [%04d]"` = rank, `SongEntry.name`, `g_eeprom_image.song_play_counts[]`, 30 per page, ordered by the index table at `0x00edabe0`.
- "I/O TEST MENU" shows TEST/SERVICE/CLEAR/COIN1/COIN2 on/off and the pad sensors, and steps one lamp every 50 frames through halogen `0x400`, `0x200`, `0x100`, `0x80` and neon.
- "SCREEN TEST" draws a 16-pixel grid with border lines (`draw_screen_test_grid`, `draw_line`), gradient bars and a color hexagon.
- "SOUND TEST": item 0 plays `AUDIO\\%03d.AUD` for `SongEntry.number` of the next song, item 1 plays the next of the 35 wave buffers, item 2 exits.
- GAME OPTION fields (EEPROM image, all bytes):
  - `g_eeprom_image.event_mode` (`0x00edb460`, "GAME MODE": NORMAL/EVENT)
  - `g_eeprom_image.game_level` (`0x00edb461`, "LEVEL": EASY/NORMAL/HARD)
  - `g_eeprom_image.stage_break` (`0x00edb462`, "STAGE BREAK": 0 or 1–4 "STAGE")
  - `g_eeprom_image.language` (`0x00edb463`, KOREAN/ENGLISH/PORTUGUESE/SPANISH, 0 forced to 1)
  - `g_eeprom_image.demo_sound` (`0x00edb464`)
  - `g_eeprom_image.show_help` (`0x00edb465`).
  - With the coin bytes `0x00edb466`/`0x00edb467` these are the 8 bytes covered by the EEPROM option checksum.
  - DEFAULT SETTING calls `set_default_game_options`; SAVE AND EXIT calls `save_eeprom_options`.
- `draw_setup_button_help` also prints `"PUMP IT UP (PREX 3 / %d)"` with `get_build_number()` = 2003.
  - `setup_main_menu` prints `"Lock OK = %d Err = %d"` from `g_setup_lock_ok_count`/`g_setup_lock_err_count`; which one is incremented depends on the result of `lockchip_self_test` in the unpatched binary (in this binary the call is patched to `MOV EAX,1`, which made it look like it depended on `sort_songs_by_play_count`).
- `g_eeprom_image.event_mode` effects: `insert_coin` ignores coins, credit queries return 99, `game_end_screen_frame` exits without waiting, and `result_screen_end` returns to state 0 after the first stage instead of continuing.

## High scores

The top 20 scores are stored in the EEPROM.

- `g_eeprom_image.highscore_scores` (`0x00edb3c0`, 20 × uint, descending) and `g_eeprom_image.highscore_names` (`0x00edb410`, 20 × 4 chars) are part of the EEPROM image.
  - `find_highscore_rank(score)` returns the first index whose score is lower, or -1.
  - `insert_highscore(score, name)` is used by name entry and `/highscore add`.

## Statically linked CRT

This is library code, named from string and import anchors, call relationships with already-named CRT functions, and the structure of the MSVC CRT source.

- MSVC (VC6-era) CRT, `0x00429c7c`–`0x004368a0`.

The named functions, by group:

| # | Group | Functions |
| --- | --- | --- |
| 1 | Startup | `crt_startup`, `_heap_init`/`__heap_select` with `__MSVCRT_HEAP_SELECT`, `_ioinit`, `_setargv`/`parse_cmdline`, `_setenvp`, `__crtGetEnvironmentStringsA`, `_cinit`/`_initterm`, `__initmbctable`/`_setmbcp` |
| 2 | Exit | `exit`/`doexit`, `atexit`/`_onexit`, `fast_error_exit`, `__amsg_exit`, `_FF_MSGBANNER`/`_NMSG_WRITE`/`__crtMessageBoxA`, `abort`, `raise` |
| 3 | Heap | `_malloc`, `calloc`, `realloc`, `free`, `_msize`, `_heap_alloc`, `__sbh_*` and `__old_sbh_*` small-block heaps |
| 4 | Stdio | `_output`, `_input`, `printf`, `fprintf`, `sprintf`, `vsprintf`, `fscanf`, `_flsbuf`, `_filbuf`, `_stbuf`/`_ftbuf`, `_getbuf`, `ungetc`, `fflush`/`_flush`, `_openfile`/`_getstream`/`_fsopen`/`_sopen` |
| 5 | Low-level I/O | `_read`, `_write`, `_lseek`, `_close`, `_commit`, `_chsize`, `_setmode`, `_alloc_osfhnd`/`_set_osfhnd`/`_free_osfhnd`/`_get_osfhandle`, `_dosmaperr` |
| 6 | Strings and locale | `strcpy`, `strcat`, `memcpy`, `memmove`, `strtol`/`strtoxl`, `strtod`, `tolower`, `__crtLCMapStringA`, `__crtGetStringTypeA`, `__crtCompareStringA`, `wctomb`, `mbtowc`, `_mbschr`, `_mbctoupper` |
| 7 | Environment | `getenv`, `__crtsetenv`, `findenv`, `copy_environ`, `_strdup` |
| 8 | Time | `time`, `_tzset`/`__tzset`, `_isindst`, `cvtdate`, `__loctotime_t` |
| 9 | Floating point | `pow`/`_CIpow`/`_powhlp`, `fabs`, `abs`, `_control87`/`_controlfp`, `_fpmath`, `_cfltcvt_init`, `_cftoe`/`_cftof`/`_cftog`, `_fltout`, `_fltin2`, the `intrncvt.c` 12-byte float helpers, `fpexcept` (`_except1`, `_handle_exc`, `_raise_exc`, `_umatherr`, `_87except`) |
| 10 | C++ EH | `__CxxFrameHandler`, `__InternalCxxFrameHandler`, `FindHandler`, `CatchIt`, `CallCatchBlock`, `BuildCatchObject`, `__FrameUnwindToState`, `__DestructExceptionObject`, `terminate`, `_inconsistency`, `_XcptFilter` |

- 11 tiny internals stay unnamed (x87 helper stubs `0x0043028e`/`0x00430438`/`0x00430446`/`0x00430585`/`0x0043060e`/`0x00430659`/`0x00433d10`/`0x00434501`, the second `pow` entry `0x0042ab82`, the `CallCatchBlock` cleanup funclet `0x0042f810`, the empty stub `0x0042c903`).
- Game-relevant uses: `sprintf`/`vsprintf` for all text, `fopen`/`fread`/`fgets`/`fscanf`/`strtok` for `PIUKEY.CFG`, `STAGE.CFG` and WAV files, `fwrite`/`remove` for the temporary music file, `atol`/`atoi`/`atof` for config values, `rand`/`srand`/`time` for random modifiers.

## Statically linked zlib

- zlib 1.1.4 (`"1.1.4"` passed to `inflateInit_`), `0x0041e5cc`–`0x00420386`, used only by `uncompress` in `load_stx_step_file` (and by libpng).
  - All functions are named: `uncompress`, `inflateInit_`, `inflateInit2_`, `inflateReset`, `inflate`, `inflateEnd`, `inflate_blocks_new`/`_reset`/`_free`, `inflate_blocks` (`"invalid block type"`), `inflate_codes_new`/`_free`, `inflate_codes`, `inflate_fast` (`"invalid distance code"`), `huft_build`, `inflate_trees_bits`/`_dynamic`/`_fixed`, `inflate_flush`, `zcalloc`, `zlib_adler32`, `crc32`.
- The game's own `piu_adler32` (`0x0041d560`; renamed from `adler32` so it does not clash with zlib's in a rebuild, used by `res_load`) is a separate copy next to the resource-pack code.

## Statically linked libpng

- libpng 1.2.5 (`"1.2.5"` passed to `png_create_read_struct`), `0x00420386`–`0x00429c7c`, used only by `tm_decode_png_from_res`, `sgl_load_png` and `decode_png_from_memory`.
  - All functions are named.
  - Method: each libpng error/warning string in the binary was mapped to the function that contains it in the libpng 1.2.5 source (e.g. `"Missing IHDR before gAMA"` → `png_handle_gAMA`)
    - functions without strings were identified by body against the source and by source-file order (`png.c`, `pngerror.c`, `pngmem.c`, `pngread.c`, `pngrio.c`, `pngrtran.c`, `pngrutil.c`, `pngset.c`, `pngtrans.c`)
    - the transform functions were confirmed by the call order in `png_do_read_transformations`.
- CRT `free` (`0x0042a07c`, small-block heap or `HeapFree`).
