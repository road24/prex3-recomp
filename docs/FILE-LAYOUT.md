# Which variables belong to which file

This document explains how [VARIABLES-PER-FILE.md](VARIABLES-PER-FILE.md) was worked out: the rules Visual C++ 6 follows
when it places variables, the tests that established them, how they were applied to `PIU32.EXE`, and where the result
is weak.

The list is an inference. It is not part of the byte comparison described in [VERIFICATION.md](VERIFICATION.md), and
nothing in the build depends on it.

**The result in short:** the original game was built from at least 21 source files, and most variables can be placed in
one of them (96% of initialised ones, 91% of zero-initialised ones).

## Terms

| # | Term | Meaning |
| --- | --- | --- |
| 1 | `.data` | The part of the program that holds variables that start with a value, and text strings |
| 2 | `.bss` | The part that holds variables that start as zero |
| 3 | `.rdata` | The part that holds read-only data, such as constants |
| 4 | Common block | A separate area where the C compiler's uninitialised global variables end up |
| 5 | `static` | A variable visible only inside its own file, function or class |
| 6 | Link order | The order in which the files are given to the linker |

## The idea

The original source files are gone, but the linker keeps each file's data together and puts the files in a fixed order.
If the rules for that are known, the addresses a function uses say something about which file it came from, and which
variables that file owned.

## The test setup

The tests used the compiler and linker that built the game: Visual C++ 6 SP5 with the Processor Pack (compiler back end
13.00.9044, linker 6.00.8447), see [TOOLCHAIN.md](TOOLCHAIN.md). Each test is a small program written for one
question. It is compiled with `/O2 /MT`, and the position of every variable is read from the object file, from the
linker's map file, or from a table of pointers inside the linked program (which also reaches `static` variables).

## Test 1: order of variables inside one file

Two public reports from other decompilation projects described the order as depending on variable names:
[an issue in openblack/bw1-decomp](https://github.com/openblack/bw1-decomp/issues/553) and
[a pull request in Open-EnB/EnB](https://github.com/Open-EnB/EnB/pull/811), which gives this formula:

```text
for each character c of the name:   h = (h >> 4) + 4 * h + c        (32 bit)
key = ((h >> 16) ^ h) & 0x3FF
```

Variables are sorted by `key`. Neither report was taken on trust: the formula was checked with four sets of names.

| # | Set of names | Count |
| --- | --- | --- |
| 1 | Variable names declared in a 3rd party game SDK | 957 |
| 2 | All identifiers from the same SDK | 2 901 |
| 3 | Generated names that follow its naming habits (`m_`, `dw`, `sz`, capitals, digits, underscores) | 11 887 |
| 4 | Sets 2 and 3 together | 14 788 |

The compiler does not accept a few identifiers as variable names, so they were left out: `abs`, `const_cast`,
`dynamic_cast`, `inpw`, `memcmp`, `memcpy`, `memset`, `outpw`, `pow`, `reinterpret_cast`, `static_cast`, `strcat`,
`strcmp`, `strcpy` and `strlen`.

| # | Kind of variable | What decides the order | Result |
| --- | --- | --- | --- |
| 1 | `static` at file level, C and C++ | `key` of the name | The whole order matched exactly |
| 2 | C++ global without an initialiser, also inside `extern "C"` | `key` of the name | The whole order matched exactly |
| 3 | C global without an initialiser | `key` of the name | The whole order matched exactly, within one file |
| 4 | `static` class member | `key` of the full decorated symbol | No variable out of order (956 names) |
| 5 | `static` inside a function | `key` of the full decorated symbol | No variable out of order (956 names) |
| 6 | Any variable with an initialiser, including `= 0` | Declaration order | The whole order matched exactly (C) |

In the table above, for rows 1 to 3, names with the same `key` come out in reverse definition order. Ties were not checked for rows 4 and 5.
Changing the order in which the code uses the variables changes nothing.

Inside one file, the variables of rows 1, 2, 4 and 5 form a single run sorted by `key`. This was checked with 120 `static` and global
variables per file, and with a mix of file, class and function-local statics. Initialised variables, function-local ones
included, stay among the other initialised variables of their file.

## Test 2: order of the files

Three small modules that mix every kind of variable were linked in different orders, in C and in C++, and also with one
of them taken from a library.

| # | Area, in address order | What is in it | Order of the files | Order inside one file |
| --- | --- | --- | --- | --- |
| 1 | `.data` | Variables with a non-zero initialiser, then the file's string literals | Link order | Declaration order, then strings |
| 2 | `.bss`, one block per file, first part | `static` variables and C++ globals without an initialiser | Link order | One run sorted by `key` |
| 3 | `.bss`, the same block, second part | Variables with `= 0` | Link order | Declaration order |
| 4 | Common block, after all of `.bss` | C globals without an initialiser | Reverse link order | Sorted by `key` |

Further results:

| # | Question | Result |
| --- | --- | --- |
| 1 | Can a variable follow a string literal inside one file? | No. Strings from initialised tables come first among the strings, in reverse definition order, then strings used by code. So a variable after a string starts a new file |
| 2 | Who gets a string used by several files? | The first file linked. It is stored once |
| 3 | Who gets a C global declared in several files? | The first file linked, also when the declared sizes differ |
| 4 | Where do float constants and vtables go? | In `.rdata`, one block per file, in link order |
| 5 | What order is the C++ initialiser table in? | Link order, then declaration order inside a file |
| 6 | Where does the compiler put a file's initialiser functions? | Right after the first function that follows the definition. For a header included at the top, that is after the file's first function |
| 7 | In what order do modules from libraries go? | Code, `.data` and `.bss` follow the order in which the linker pulls them in. The common block follows the libraries on the command line, then the order inside each library |
| 8 | What happens to unused items? | Unused initialised and `= 0` globals are kept. An unused C common global is removed, and so is an unused function with its string |

Alignment, as observed with a few samples per size and type. Treat it as a clue, not a rule:

| # | Where the variable is | Alignment observed |
| --- | --- | --- |
| 1 | Common block, 18 bytes or larger | 32 bytes |
| 2 | `.data` or `.bss`, 2 bytes | 2 bytes or more |
| 3 | `.data` or `.bss`, 3 bytes or larger | 4 bytes or more |

Test 2 used the linker option `/OPT:NOREF` for the area and file order tables. The further results were run with the
linker's default optimisation, which is what the build of this repository uses.

## Applying the rules to `PIU32.EXE`

1. Every instruction of every game function was read from the disassembly of the original, and the data addresses it
   uses were recorded.
2. File boundaries were taken from two independent markers:
   1. `.data` was cut wherever a variable follows a string literal. The functions that use each block's strings say
      where in the code that block's file lies. Strings that are only reached through a table were left out of this.
   2. The same pair of small initialisers appears many times in the code. It was read as coming from a header included
      at the top of each C++ file, so each occurrence marks a file that starts one function earlier.
3. Variables were then assigned area by area (`.data`, `.bss`, `.rdata`), under the rule that addresses must run in file
   order, choosing the assignment that puts the most variables in a file that uses them.

This gives at least 21 files.

## How well it fits

| Area | Variables placed in a file that uses them | The same with the file order reversed |
| --- | --- | --- |
| `.data` | 96% | 33% |
| `.bss` | 91% | 31% |
| `.rdata` | 97% | 51% |

The reversed order is a control: if the order of the files carried no information, both columns would be similar.

## Where it is weak

1. 21 is a minimum. The Rich header of the original (a block the build tools leave in the file) counts 34 game files (32 C++ and 2 C), so some large entries are probably
   several files.
2. A file with no data of its own and without the repeated initialisers leaves no trace.
3. The second boundary marker assumes that the header was included at the top of each file.
4. A file's string window is the stretch of code whose functions use that file's strings. These windows should follow one
   another in order. Four do not, two of them only just touching. This has not been explained.
5. A variable marked `*` in the list is used by no function of its file and is placed by position alone.
   `g_uptime_seconds` is an example: it is listed under the file with the keyboard and system functions, while the only
   function that uses it, `timer_tick_240hz`, is in the next file. Either the first file defines it, or that boundary is
   wrong. The data alone does not decide.
6. No tail in reverse order, as a common block would leave, was seen at the end of `.bss`. This suggests the game has
   few or no C globals without an initialiser, but it was not tested further.
7. The names in the list are the ones this repository uses. The order by name cannot be checked on the original, because
   the original names are unknown.

## Not tested

Jump tables, the linker's merging of identical constants, function-local and class statics spread over several files,
and the Visual C++ 7.0 compiler that built zlib.
