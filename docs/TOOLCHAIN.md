# The original compilers

The verification needs the compilers that built the game, because no other compiler produces the same bytes.
This page says which they are, where they come from and how to run them. They are Microsoft software, they are not
part of this repository, and they are downloaded from public archives. Building the port does not need them.

| Role | Product | Versions, as the tools report them | Used for |
| --- | --- | --- | --- |
| Game code and libpng | Visual C++ 6.0 SP5 with the Processor Pack | `c1.dll` 12.00.8867, `c1xx.dll` 12.00.8964, `c2.dll` 13.00.9044, `link.exe` 6.00.8447 | `tools/match`, `tools/link` |
| zlib | Visual C++ 7.0 RTM | `cl.exe` 13.00.9466 | zlib 1.1.4 only, with `/O1` |

These two were identified from the original: its Rich header lists build 9044 for the game's own objects and build
9466 for the nine zlib objects. Section 1 of [VERIFICATION.md](VERIFICATION.md) has the evidence.

## Install

```sh
tools/fetch_toolchains.sh           # downloads, checks SHA-256, installs on the Windows drive
tools/fetch_toolchains.sh --check   # prints the versions found
```

The archives are the ones pinned by
[github.com/maci0/recompile-toolchains](https://github.com/maci0/recompile-toolchains) (directories
`msvc/6.0-sp5-pp-win32` and `msvc/7.0-rtm-win32`):

| Toolchain | Archive | SHA-256 |
| --- | --- | --- |
| VC6 SP5 + Processor Pack | `https://codeload.github.com/archaic-msvc/msvc600_sp5_vcpp/tar.gz/762e9382c751613c341daa766f0e22cdeb07152c` | `f07b22eef2382fbb901fbef72540c76c163ffc65cdcd9656bc073eacd02d54c5` |
| VC7.0 RTM | `https://codeload.github.com/archaic-msvc/msvc700/tar.gz/97fe4cdeaeb0bb934591d4b05eb52c2e8ab3e34b` | `e8de768278175a56ace7ef79648a4ac6136bfb074dd5ba991356b16c5d0bcf46` |

The licensing of these archives is the concern of their publishers. This repository does not redistribute them.

## Running them

1. WSL2 on Windows is the supported setup. WSL2 starts Windows `.exe` files directly, so neither Wine nor a container
   is needed. The compilers are installed inside the repository (default `.toolchains/vc6` and
   `.toolchains/vc7`, override with `VC6PP` and `VC7DIR`). Linux folders are case-sensitive, so
   `tools/fetch_toolchains.sh` adds copies of the compiler files under the other spellings. At the tag `v1.0-exact`,
   `tools/verify.sh` has passed with everything inside the repository, with `INCLUDE=.` set as the README shows. The
   current scripts have not been run that way.
2. The build scripts copy `src/` to a work directory and compile there: `MATCH_WORK` (default `build/match`) and
   `LINK_WORK` (default `build/link`). They never write into `src/`.
3. The archives carry no execute bit. `fetch_toolchains.sh` sets it and copies `MSPDB60.DLL` next to `CL.EXE`.
4. On Linux or macOS without WSL you would need a Windows machine or Wine. Wine was not used for this project and is
   untested.

## Compatibility shims

VC6 predates C99. `tools/match/shim/` provides `stdbool.h`, `stdint.h`, an empty `dshow.h` and a few typedefs, and the
build rewrites `long long` to `__int64` in its scratch copy only. `src/` keeps standard C. The shims are covered by
the byte comparison like everything else: if one of them changed the generated code, the function would no longer be
identical.
