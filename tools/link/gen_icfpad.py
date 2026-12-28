#!/usr/bin/env python3
"""gen_icfpad.py OUT_OBJ N
Write a COFF object with N unreferenced one-byte COMDAT functions (`ret`), named __link_icfpad_<i>. The linker drops
them (/OPT:REF); nothing of them reaches the EXE. They exist to steer one decision of VC6 LINK's identical-COMDAT
folding (/OPT:ICF), which tools/link/build.sh calibrates:
  LINK sorts ALL external and COMDAT symbols of the link with qsort by (section size, relocation count) and then folds
  neighbours with equal contents into the first of them. qsort is not stable, so which of two identical functions
  survives depends on the number and order of every symbol in the link. The original's symbol table is not known (its
  objects were not this repository's), so the survivor cannot be derived; it can only be observed in PIU32.EXE:
  libc's a_map.obj and a_cmp.obj each have a static `strncnt` with the same bytes, and the original kept a_map's
  (0x004300f7) and dropped a_cmp's. N extra symbols shift the sort; build.sh takes the smallest N that gives the
  original's choice. See README.md, "COMDAT folding"."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'layout_data'))
from coff import Writer
w = Writer()
for i in range(int(sys.argv[2])):
    w.comdat('.text', b'\xc3', 0x60100020, '__link_icfpad_%d' % i)
w.write(sys.argv[1])
