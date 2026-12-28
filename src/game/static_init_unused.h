/* static_init_unused.h: the 23 C++ dynamic initializers of PIU32.EXE that only store a constant in a global nothing
   reads (FINDINGS.md, "_cinit"). Each is two functions in the EXE: the initializer `mov dword ptr [var],value; ret`
   at ADDRESS and, 16 bytes before it, the entry the CRT table points to, `jmp initializer`.
   X(function address, variable address). The variables have no other reference in the program; tools/link/gen_abs.py
   reads this list and gives each one its original address. */
#ifndef STATIC_INIT_UNUSED_H
#define STATIC_INIT_UNUSED_H

/* int = 30 */
#define STATIC_INIT_UNUSED_INT30(X) \
  X(00401010,004481a0) \
  X(00401300,004c81c8) \
  X(00401930,004cc828) \
  X(00401ec0,004d9358) \
  X(00402480,004d9360) \
  X(00403210,00569d50) \
  X(004034c0,005764a8) \
  X(00404b40,005e05ec) \
  X(00409390,00ed5078) \
  X(00409f70,00ed5090) \
  X(00413b30,00ed5400) \
  X(00417480,00edabd0)

/* float = 4096.0f */
#define STATIC_INIT_UNUSED_F4096(X) \
  X(00401030,004481a4) \
  X(00401320,004cc820) \
  X(00401950,004d9354) \
  X(00402010,004e9550) \
  X(00403230,00575d60) \
  X(004034e0,00576e14) \
  X(00404b60,00ed07cc) \
  X(004093b0,00ed508c) \
  X(00409f90,00ed53a4) \
  X(00413b50,00ed9c38) \
  X(004174a0,00edb478)

#endif
