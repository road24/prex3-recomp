# tools/hooks: the MK5 hook DLL (dsound.dll proxy) for PIU32.EXE. See README.md.
#   make -C tools/hooks          builds build/hooks/dsound.dll
#   make -C tools/hooks clean
CC      := i686-w64-mingw32-gcc
OUT     := ../../build/hooks
CFLAGS  := -std=gnu11 -O2 -g -march=i686 -m32 -Wall -Wextra -fno-strict-aliasing
# --kill-at: undecorated stdcall names; --enable-stdcall-fixup: the .def aliases
LDFLAGS := -shared -m32 -static-libgcc -Wl,--kill-at -Wl,--enable-stdcall-fixup
LDLIBS  := -lwinmm -lgdi32 -ladvapi32 -luser32 -lkernel32
SRC     := hook_main.c io_board.c keys.c script.c dsound_proxy.c
OBJ     := $(SRC:%.c=$(OUT)/%.o)

all: $(OUT)/dsound.dll

$(OUT)/dsound.dll: $(OBJ) dsound.def
	$(CC) $(LDFLAGS) -o $@ $(OBJ) dsound.def $(LDLIBS)

$(OUT)/%.o: %.c hook.h | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT):
	mkdir -p $@

clean:
	rm -rf $(OUT)

.PHONY: all clean
