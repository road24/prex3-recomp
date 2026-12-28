#!/usr/bin/env python3
"""iat_order.py EXE [--verbose-log LINK_VERBOSE_LOG] [--search]
Model of how VC6 LINK 6.0 orders the import address table (IAT, `.idata$5`) and the import lookup table (`.idata$4`),
checked against an EXE. It is the evidence for the four "loaded, then discarded" imports of tools/link/build.sh.

What the linker does (read from LINK.EXE 6.00.8447: the function at 0x0040f580 and its caller at 0x004422a8):
  1. Every import member the linker loads adds one 4-byte contribution to the group `.idata$5`, at the end of the group's
     list: the list is in LOAD order. The member with the DLL's null terminator (`\\177<DLL>_NULL_THUNK_DATA`) is loaded
     at the end of the first visit of its import library, after the descriptor member.
  2. For the groups `.idata$4` and `.idata$5` the linker puts the list into an array and calls
     qsort(array, count, 4, compare) from MSVCRT.DLL, where compare is strcmp of the two members' names (the DLL name,
     e.g. "KERNEL32.dll"; byte order, so "ole32.dll" is last). All slots of one DLL compare EQUAL.
  3. It then moves each null terminator to the end of its DLL's run.
  qsort is not stable: the order of the slots inside one DLL is whatever the partitioning leaves, a pure function of
  the list (number and order of ALL slots of ALL DLLs). The hint/name table (`.idata$6`) is not sorted: it shows the
  load order. The list also holds the slots of imports that are loaded and later DISCARDED as unreferenced
  (/OPT:REF): they are in no table of the EXE, but they take part in the sort and shift the others.
  The qsort is the one of the MSVCRT.DLL the linker ran with: median of three, as in today's msvcrt.dll (new_qsort
  below, checked against msvcrt.dll with a test program); the VC6 static CRT's qsort (middle element) gives another
  order and does not fit PIU32.EXE.

For bin/PIU32.EXE the load order of the 171 imports is its hint/name table. The model reproduces its IAT exactly
(171 of 171 slots) with five discarded slots, and with no smaller number:
  KERNEL32  1  SetConsoleCtrlHandler: libc's winsig.obj refers to it, the code that uses it is not referenced. Its
               place (after GetEnvironmentStringsW) is read from the linker's /verbose output of the rebuilt link.
  USER32    3  loaded before the fifth USER32 import (DestroyWindow), i.e. among ValidateRect, ChangeDisplaySettingsA,
               EnumDisplaySettingsA, UnregisterClassA
  ADVAPI32  1  loaded right before or right after OpenServiceA, the last ADVAPI32 import
The original's objects therefore declared four more imports than the repository's code uses (symbols without a
reference: code the compiler removed, or code that was not linked). Their NAMES cannot be known: a discarded import
leaves nothing in the file. tools/link/build.sh declares four stand-ins at these places (gen_lead.py --extra).

Without options: prints the score of the model for EXE with and without the discarded slots. --search looks for the
discarded slots itself (beam search over up to 6 extra slots next to imports of the same DLL)."""
import os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'layout_data'))
from pe import PE

def new_qsort(a, cmp):
    """qsort of msvcrt.dll (median of three; elements equal to the pivot stay out of the recursion), CUTOFF 8"""
    def shortsort(lo, hi):
        while hi > lo:
            mx = lo
            for p in range(lo + 1, hi + 1):
                if cmp(a[p], a[mx]) > 0: mx = p
            a[mx], a[hi] = a[hi], a[mx]; hi -= 1
    if len(a) < 2: return a
    stack = []; lo = 0; hi = len(a) - 1
    while True:
        size = hi - lo + 1
        if size <= 8: shortsort(lo, hi)
        else:
            mid = lo + size // 2
            if cmp(a[lo], a[mid]) > 0: a[lo], a[mid] = a[mid], a[lo]
            if cmp(a[lo], a[hi]) > 0: a[lo], a[hi] = a[hi], a[lo]
            if cmp(a[mid], a[hi]) > 0: a[mid], a[hi] = a[hi], a[mid]
            loguy = lo; higuy = hi
            while True:
                if mid > loguy:
                    loguy += 1
                    while loguy < mid and cmp(a[loguy], a[mid]) <= 0: loguy += 1
                if mid <= loguy:
                    loguy += 1
                    while loguy <= hi and cmp(a[loguy], a[mid]) <= 0: loguy += 1
                higuy -= 1
                while higuy > mid and cmp(a[higuy], a[mid]) > 0: higuy -= 1
                if higuy < loguy: break
                a[loguy], a[higuy] = a[higuy], a[loguy]
                if mid == higuy: mid = loguy
            higuy += 1
            if mid < higuy:
                higuy -= 1
                while higuy > mid and cmp(a[higuy], a[mid]) == 0: higuy -= 1
            if mid >= higuy:
                higuy -= 1
                while higuy > lo and cmp(a[higuy], a[mid]) == 0: higuy -= 1
            if higuy - lo >= hi - loguy:
                if lo < higuy: stack.append((lo, higuy))
                if loguy < hi: lo = loguy; continue
            else:
                if loguy < hi: stack.append((loguy, hi))
                if lo < higuy: hi = higuy; continue
        if not stack: break
        lo, hi = stack.pop()
    return a

def read(path):
    """-> (list in load order: (dll, name) per import and (dll, None) per null terminator; IAT order: [(dll, name)])"""
    p = PE(path); rva, size = p.dirs[1]; a = p.base + rva; ent = []; iat = {}
    while True:
        ilt, ts, fc, nm, ia = struct.unpack('<5I', p.get(a, 20)); a += 20
        if not nm: break
        o = p.off(p.base + nm); dll = p.d[o:p.d.index(b'\0', o)].decode(); k = 0
        while True:
            v, = struct.unpack('<I', p.get(p.base + ia + 4 * k, 4))
            if not v: break
            if v & 0x80000000: n = '#%d' % (v & 0xffff); key = nm - 1        # by ordinal: no hint/name; loaded before the DLL name
            else:
                o = p.off(p.base + v); n = p.d[o + 2:p.d.index(b'\0', o + 2)].decode(); key = v
            ent.append((key, dll, n)); iat[p.base + ia + 4 * k] = (dll, n); k += 1
        ent.append((nm + 0.5, dll, None))                                    # the null terminator: after the DLL name
    return [(d, n) for _, d, n in sorted(ent)], [iat[k] for k in sorted(iat)]

def score(lst, iat):
    arr = list(lst)
    new_qsort(arr, lambda x, y: (x[0] > y[0]) - (x[0] < y[0]))
    got = [x for x in arr if x[1] is not None and not x[1].startswith('(')]   # null terminators moved; discarded slots dropped
    return sum(1 for g, w in zip(got, iat) if g == w)

def insert(lst, dll, anchor, count=1, after=False):
    p = lst.index((dll, anchor)) + (1 if after else 0)
    return lst[:p] + [(dll, '(discarded)')] * count + lst[p:]

def main():
    a = sys.argv[1:]; search = '--search' in a
    if search: a.remove('--search')
    if not a: raise SystemExit(__doc__)
    lst, iat = read(a[0]); n = len(iat)
    print('%s: %d imports, %d DLLs' % (a[0], n, sum(1 for x in lst if x[1] is None)))
    print('  no discarded slot                                         %3d of %d slots as in the file' % (score(lst, iat), n))
    if ('KERNEL32.dll', 'GetEnvironmentStringsW') in lst:
        l1 = insert(lst, 'KERNEL32.dll', 'GetEnvironmentStringsW', after=True)
        print('  + KERNEL32 SetConsoleCtrlHandler                          %3d of %d' % (score(l1, iat), n))
        if ('USER32.dll', 'ValidateRect') in lst and ('ADVAPI32.dll', 'OpenServiceA') in lst:
            l2 = insert(insert(l1, 'USER32.dll', 'ValidateRect', 3), 'ADVAPI32.dll', 'OpenServiceA', after=True)
            print('  + 3 USER32 before ValidateRect, 1 ADVAPI32 after OpenServiceA %3d of %d' % (score(l2, iat), n))
    else: l1 = lst
    if search:
        dlls = sorted(set(x[0] for x in lst)); beam = [(score(l1, iat), tuple(l1), ())]; seen = set()
        for depth in range(6):
            nxt = []
            for sc, cur, hist in beam:
                cur = list(cur)
                for d in dlls:
                    for p in range(len(cur) + 1):
                        if not ((p > 0 and cur[p - 1][0] == d) or (p < len(cur) and cur[p][0] == d)): continue
                        arr = tuple(cur[:p] + [(d, '(discarded)')] + cur[p:])
                        if arr in seen: continue
                        seen.add(arr); nxt.append((score(arr, iat), arr, hist + ((d, 'before %s' % (cur[p][1] or 'the null terminator') if p < len(cur) else 'at the end'),)))
            nxt.sort(key=lambda t: -t[0]); beam = nxt[:25]
            print('  search, %d more discarded: best %d of %d  %s' % (depth + 1, beam[0][0], n, beam[0][2]))
            if beam[0][0] == n: break

main()
