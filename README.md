# prex3-recomp

This project is a faithful recompilation of Pump It Up Prex 3 for MK5.

## Why another decompilation project

The main reason is that I've been working on this project for almost a year, mainly as a way to adopt AI in my day-to-day work. In addition to that, I observed that other projects use the MK3 version for that and still have gaps to cover or just have a different goal in mind.

This project focuses on being faithful to the original PIU32.EXE to the point that we can claim that our decompiled code can match the `.text` section of the original executable 1:1. This is something we can use to preserve the original game.

Lastly, in my personal opinion, I believe that preserving even those annoying bugs is the way to go back to those old arcades.

## What you need

As with many other projects of this kind, you will need to bring your own assets.

[docs/BRING-YOUR-OWN.md](docs/BRING-YOUR-OWN.md) says where each file goes and how to check that you have the right
ones.

## Building the game

```sh
cp /path/to/PIU32.EXE bin/PIU32.EXE      # your copy of the executable
tools/extract_waves.py                   # once: takes the sound effects out of it
make                                     # Windows build; also: make linux, make linux64, make switch
```

Then put the game data next to the program and start it. [docs/BUILDING.md](docs/BUILDING.md) lists what each
platform needs, the controls and the options.

## Platforms and status

| Platform | Command | Status |
| --- | --- | --- |
| Windows, 32-bit | `make` | Passes all 17 automated test scenarios |
| Linux, 32-bit | `make linux` | The test scenarios were not run for this release |
| Linux, 64-bit | `make linux64` | The test scenarios were not run for this release |
| Nintendo Switch (homebrew) | `make switch` | The test scenarios were not run for this release |

[docs/STATUS.md](docs/STATUS.md) has the details, including what is still open.

## How faithful is it?

The source was rebuilt one function at a time until the Microsoft compilers that built the original turned it back
into the original program. Compiled and linked with them, that source produces `PIU32.EXE` again, byte for byte,
apart from three things:

* A time stamp recording when the file was linked.
* A block of metadata the build tools leave in the file header.
* A 20-byte patch: the executable we used was modified to allow it to run on a PC instead of MK5 hardware.

We later obtained a copy without that patch. It differs from the patched one only where the patch is, and it matches
the checksum recorded for our build with just the first two items filled in.

That exact state of the source is kept under the tag `v1.0-exact`. If you want to rebuild the byte-for-byte copy, check
it out:

```sh
export VC6PP=$PWD/.toolchains/vc6 VC7DIR=$PWD/.toolchains/vc7
tools/fetch_toolchains.sh     # once, BEFORE the checkout: the tag has an older version of this script
git checkout v1.0-exact
# at this tag the scripts default to folders on the Windows drive; keep everything inside the repository instead
export MATCH_WORK=$PWD/build/match LINK_WORK=$PWD/build/link
export TMP=$PWD/build/tmp TEMP=$PWD/build/tmp INCLUDE=.
export WSLENV=TMP/p:TEMP/p:INCLUDE${WSLENV:+:$WSLENV}      # pass these on to the Windows compilers
mkdir -p build/match build/link build/tmp
tools/verify.sh               # builds it and compares it with your PIU32.EXE
```

Since that tag the code has been reorganised to be easier to read, and it no longer links into the same file. The 1:1
result still stands: it was proven on the tagged source, and every one of the game's 473 functions in the current source
still compiles to the original's instructions.

With the source proven to build 1:1, the port comes next. It is built from that same source, with SDL2 and a software
I/O board in place of the Windows, graphics, sound and arcade hardware code, and it is validated with functional tests:
all 17 automated test scenarios pass on its Windows build.

The evidence, the numbers and the limits are in [docs/VERIFICATION.md](docs/VERIFICATION.md).

NOTE: A build option, `PIU_NULLPACK`, reproduces the "PC-hack" patch behaviour from source.

## Documentation

1. [docs/BRING-YOUR-OWN.md](docs/BRING-YOUR-OWN.md): the files you supply, and how to check them.
2. [docs/BUILDING.md](docs/BUILDING.md): building and running the port, the controls, the options, and where things
   are in the repository.
3. [docs/STATUS.md](docs/STATUS.md): what is done, what was not tested, and what is open.
4. [docs/VERIFICATION.md](docs/VERIFICATION.md): how the reconstruction was checked against the original.
5. [docs/PATCHES.md](docs/PATCHES.md): the 20-byte patch and the copy-protection chip.
6. [docs/TOOLCHAIN.md](docs/TOOLCHAIN.md): the compilers and where to get them.
7. [docs/TEST-HARNESS.md](docs/TEST-HARNESS.md): the test scenarios and how they are run.
8. [docs/FINDINGS.md](docs/FINDINGS.md): notes from the analysis of the original program.
9. [docs/DATA.md](docs/DATA.md): the tables and sounds stored inside the executable.
10. [docs/multiplatform-support.md](docs/multiplatform-support.md): rules for adding a platform to the port.

## Ownership and licence

Pump It Up, its program and all of its content belong to Andamiro Co., Ltd.

The code in this repository is released under the MIT licence, see [LICENSE](LICENSE). That licence does not cover
Andamiro's program or content. Third-party code keeps its own licence: zlib 1.1.4,
libpng 1.2.5 and dr_libs are in `third_party/`, and SDL2 is downloaded at build time. The list, with each licence, is
in [docs/STATUS.md](docs/STATUS.md).

## Credits

This work builds on three earlier projects:

1. [pumptools](https://github.com/pumpitupdev/pumptools): the software model of the copy-protection chip that the
   port uses.
2. [mk5-loader](https://github.com/road24/mk5-loader): the EEPROM model, and the way of loading a helper library next
   to the original executable.
3. [andamiro_mk5](https://github.com/pumpitupdev/andamiro_mk5): the design for answering the arcade I/O board's
   hardware ports in software while the original executable runs.

The exact attribution and each project's licence are in [tools/hooks/README.md](tools/hooks/README.md) and in the
third-party table of [docs/STATUS.md](docs/STATUS.md).
