# Files you supply

This repository contains source code only. Pump It Up and its data belong to Andamiro Co., Ltd., so the executable,
the game data and anything extracted from them are yours to bring. This page lists those files, where they go and how
to check them.

To build and play you need the executable and the game data. The repository has two folders for them, `bin/` and
`assets/`, which its own tools use by default. Both are in `.gitignore`, so the files cannot be committed by accident.
Playing does not require the game data to be inside the repository, see [Building and playing](#building-and-playing).

## 1. The executable

| Item | Value |
| --- | --- |
| Default path | `bin/PIU32.EXE` |
| What it is | `PIU32.EXE` of Pump It Up: The Premiere 3 / Prex 3, in the PC-hack form described in [PATCHES.md](PATCHES.md) |
| Size | 2 080 768 bytes |
| MD5 | `d3a7a2c4373152caa6d496fe12d38cde` |

The other documents call this file "the original". `tools/check_inputs.sh` checks its MD5. This repository describes
that one file: another version of the game, or the unpatched arcade build, will fail the byte comparison.

The original is used for three things:

1. Sound effects. `tools/extract_waves.py` writes the 35 sound effects stored in the original to `assets/wave/`, and
   every build compiles them in as C data (`tools/gen_waves.py`). Run it once before the first `make`:

   ```sh
   tools/extract_waves.py            # bin/PIU32.EXE -> assets/wave/wave_<id>.wav and index.tsv
   ```

2. Verification. `tools/verify.sh`, `tools/match/*` and `tools/link/*` compare what they build with it
   ([VERIFICATION.md](VERIFICATION.md)).
3. Tables. `tools/extract_tables.py` regenerates `src/generated/game_tables.c` and `lockchip_vectors.c` from it. The
   generated files are committed, so you only need this to check them.

## 2. The game data

Needed to run the game and the test scenarios. The verification does not need it.

| Item | Value |
| --- | --- |
| Contents | `AUDIO/`, `BGA/`, `STEP/`, `TITLE/` and `Stage.cfg` |
| Path for the test scripts | `assets/PIU/` |
| Checksums | `docs/data-checksums.md5`, 390 files |
| How to check | `cd assets && md5sum -c ../docs/data-checksums.md5`, or `tools/check_inputs.sh` |

The port works with the unencrypted (null-packed) data set as it is. With the original encrypted data, set
`PIU_LOCKCHIP=prex3`. The hook harness needs the unencrypted set, because it does not emulate the lock chip. The
checksums above are those of the unencrypted set. The lock chip section of [PATCHES.md](PATCHES.md) explains more.

## 3. Compilers and libraries

These are public downloads and do not belong to Andamiro, so scripts fetch them.

1. The two Microsoft compilers used for the verification: [TOOLCHAIN.md](TOOLCHAIN.md).
2. SDL2 for the Windows build of the port: `tools/fetch_sdl2.sh` downloads it.
3. zlib 1.1.4, libpng 1.2.5 and dr_mp3 are already in `third_party/`.

## Building and playing

1. Take the sound effects out of your executable. This is done once, and the executable can be anywhere:

   ```sh
   tools/extract_waves.py --exe /path/to/PIU32.EXE
   ```

2. Build the port with `make` (see [BUILDING.md](BUILDING.md) for each platform).
3. Put the built program wherever you like to play from, with the game data next to it:

   ```text
   your game folder/
   ├── piu32.exe          the program you built (piu32 on Linux)
   ├── AUDIO/
   ├── BGA/
   ├── STEP/
   ├── TITLE/
   └── Stage.cfg
   ```

   If you would rather leave the data where it is, set the `PIU_DATA` variable to the folder that holds those five
   items. On the Nintendo Switch the folder is `sdmc:/switch/prex3/`.

## Verifying and testing

This part is only for people who want to check the reconstruction or run the test scenarios. These tools look for the
files inside the repository:

```text
prex3-recomp/               the repository
├── bin/
│   └── PIU32.EXE           you copy this (section 1)
└── assets/
    └── PIU/                you copy the game data here (section 2), not needed by tools/verify.sh
        ├── AUDIO/
        ├── BGA/
        ├── STEP/
        ├── TITLE/
        └── Stage.cfg
```
