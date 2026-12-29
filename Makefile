# Rebuild of PIU32.EXE (docs/FINDINGS.md): the hand-maintained game code in
# src/game, the data extracted from the EXE in src/generated, the platform
# layer in src/platform (SDL2), and the libraries the original linked
# statically (libpng 1.2.5, zlib 1.1.4).
#
#   make            build build/piu32.exe with MinGW (i686, 32-bit); fetches
#                   SDL2's MinGW package first (tools/fetch_sdl2.sh)
#   make linux      build build/linux/piu32, native 32-bit Linux (gcc -m32;
#                   needs gcc-multilib and the i386 SDL2, GL and GLU dev packages)
#   make linux64    build build/linux64/piu32, native 64-bit Linux (needs the
#                   amd64 SDL2, GL and GLU dev packages)
#   make switch     build build/switch/piu32.nro for the Nintendo Switch (needs
#                   devkitPro: devkitA64, libnx, switch-sdl2, switch-mesa)
#   make clean

PLATFORM ?= windows

ifeq ($(PLATFORM),linux)
CC      := gcc
CXX     := g++
BUILD   := build/linux
TARGET  := $(BUILD)/piu32
ARCH    := -march=i686 -m32
else ifeq ($(PLATFORM),linux64)
CC      := gcc
CXX     := g++
BUILD   := build/linux64
TARGET  := $(BUILD)/piu32
ARCH    := -m64
else ifeq ($(PLATFORM),switch)
DEVKITPRO ?= /opt/devkitpro
PORTLIBS  := $(DEVKITPRO)/portlibs/switch
CC      := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-gcc
CXX     := $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-g++
BUILD   := build/switch
TARGET  := $(BUILD)/piu32.nro
ARCH    := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -D__SWITCH__ \
           -idirafter $(DEVKITPRO)/libnx/include -idirafter $(PORTLIBS)/include
else
CC      := i686-w64-mingw32-gcc
CXX     := i686-w64-mingw32-g++
BUILD   := build
TARGET  := $(BUILD)/piu32.exe
ARCH    := -march=i686 -m32
endif

.DEFAULT_GOAL := $(TARGET)

.PHONY: linux linux64 switch
linux:
	$(MAKE) PLATFORM=linux
linux64:
	$(MAKE) PLATFORM=linux64
switch:
	$(MAKE) PLATFORM=switch

# Fixes for how current graphics drivers draw (see docs/BUILDING.md). MODERN_GL=0 builds without them.
MODERN_GL     ?= 1

# The decompiled code assumes MSVC 6 semantics: 32-bit time_t, signed char,
# no strict aliasing, wrapping signed arithmetic (multiplatform-support.md,
# section 6; char is unsigned by default on ARM).
CFLAGS_COMMON := -std=gnu11 -O1 -g $(ARCH) -fsigned-char -fno-strict-aliasing -fwrapv -fno-omit-frame-pointer \
                 -D_USE_32BIT_TIME_T -DPNG_NO_MMX_CODE
ifeq ($(PLATFORM),switch)
SDL2_DEP      :=
SDL2_CFLAGS   := -I$(PORTLIBS)/include/SDL2 -D_GNU_SOURCE
SDL2_LIBS     := -L$(PORTLIBS)/lib -lSDL2
else ifeq ($(PLATFORM),linux64)
SDL2_DEP      :=
SDL2_CFLAGS   := $(shell pkg-config --cflags sdl2)
SDL2_LIBS     := $(shell pkg-config --libs sdl2)
else ifeq ($(PLATFORM),linux)
SDL2_DEP      :=
SDL2_CFLAGS   := $(shell PKG_CONFIG_PATH=/usr/lib/i386-linux-gnu/pkgconfig pkg-config --cflags sdl2)
SDL2_LIBS     := $(shell PKG_CONFIG_PATH=/usr/lib/i386-linux-gnu/pkgconfig pkg-config --libs sdl2)
else
SDL2_DIR      := third_party/SDL2-2.32.10/i686-w64-mingw32
SDL2_DEP      := $(SDL2_DIR)/lib/libSDL2.a
SDL2_CFLAGS   := -I$(SDL2_DIR)/include/SDL2
SDL2_LIBS     := $(SDL2_DIR)/lib/libSDL2.a -lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 \
                 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid
endif

PLAT_INCLUDES := -Isrc/platform $(if $(filter switch,$(PLATFORM)),-Isrc/platform/switch/include)
INCLUDES      := $(PLAT_INCLUDES) -Isrc/generated -Ithird_party/libpng-1.2.5 -Ithird_party/zlib-1.1.4
GAME_CFLAGS   := $(CFLAGS_COMMON) $(INCLUDES) -w
ifeq ($(MODERN_GL),1)
GAME_CFLAGS   += -DPIU_MODERN_GL
endif
ifneq ($(filter linux linux64 switch,$(PLATFORM)),)
# GCC 14+ makes pointer/integer mismatches errors in C; the decompiled code
# has some (libpng handles kept in int, time((int *)0)), harmless with 4-byte
# pointers, which MinGW's GCC 13 only warns about. Proper types come with the
# 64-bit pass.
GAME_CFLAGS   += -fpermissive
endif
# The classes recovered from the binary (thiscall: `this` in ecx, docs/FINDINGS.md) are C++ (src/game/*.cpp); the rest of the game is C.
GAME_CXXFLAGS = $(patsubst -std=gnu11,-std=gnu++11 -fno-exceptions -fno-rtti -fpermissive,$(GAME_CFLAGS))
LIB_CFLAGS    := $(CFLAGS_COMMON) -Ithird_party/zlib-1.1.4 -w
PLAT_CFLAGS   := $(CFLAGS_COMMON) $(PLAT_INCLUDES) -Ithird_party/dr_libs $(SDL2_CFLAGS) -Wall -Wextra

ifeq ($(PLATFORM),switch)
LDFLAGS := -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH)
LDLIBS  := $(SDL2_LIBS) -L$(PORTLIBS)/lib -lEGL -lstdc++ -lglapi -ldrm_nouveau -L$(DEVKITPRO)/libnx/lib -lnx -lm
else ifeq ($(PLATFORM),linux64)
LDFLAGS := -m64
LDLIBS  := $(SDL2_LIBS) -lGLU -lGL -lm -lpthread
else ifeq ($(PLATFORM),linux)
LDFLAGS := -m32
LDLIBS  := $(SDL2_LIBS) -lGLU -lGL -lm -lpthread
else
LDFLAGS := -mwindows -static-libgcc
LDLIBS  := $(SDL2_LIBS) -lopengl32 -lglu32 -lwinmm \
           -luuid -lgdi32 -luser32 -ladvapi32
endif

GAME_SRC := $(wildcard src/game/*.c) $(wildcard src/game/*.cpp) src/generated/game_tables.c src/generated/piu32_globals.c \
            src/generated/lockchip_vectors.c
ZLIB_SRC := $(addprefix third_party/zlib-1.1.4/, adler32.c compress.c crc32.c deflate.c \
              gzio.c infblock.c infcodes.c inffast.c inflate.c inftrees.c infutil.c \
              trees.c uncompr.c zutil.c)
PNG_SRC  := $(addprefix third_party/libpng-1.2.5/, png.c pngerror.c pngget.c pngmem.c \
              pngpread.c pngread.c pngrio.c pngrtran.c pngrutil.c pngset.c pngtrans.c \
              pngwio.c pngwrite.c pngwtran.c pngwutil.c)

PLAT_SRC := src/platform/plat_sdl.c src/platform/plat_audio_sdl.c src/platform/vfs.c \
            src/platform/vfs_host.c src/platform/plat_crash.c src/platform/plat_main.c \
            src/platform/plat_env.c
ifeq ($(PLATFORM),switch)
PLAT_SRC += src/platform/switch/plat_fs_switch.c src/platform/switch/gl_switch.c \
            src/platform/switch/glu_mini.c src/platform/switch/plat_input_switch.c
else
PLAT_SRC += src/platform/plat_fs_desktop.c src/platform/plat_gl_desktop.c src/platform/plat_input_none.c
endif

GAME_OBJ := $(patsubst %.cpp,$(BUILD)/%.o,$(patsubst %.c,$(BUILD)/%.o,$(GAME_SRC)))
PLAT_OBJ := $(patsubst %.c,$(BUILD)/%.o,$(PLAT_SRC))
LIB_OBJ  := $(patsubst %.c,$(BUILD)/%.o,$(ZLIB_SRC) $(PNG_SRC))

# The 35 sound effects are WAVE resources in the original EXE
# (tools/extract_waves.py wrote them to assets/wave/); the rebuild compiles
# them in as C data (tools/gen_waves.py), the same on every platform.
$(BUILD)/waves_data.c: assets/wave/index.tsv tools/gen_waves.py
	@mkdir -p $(BUILD)
	tools/gen_waves.py $< $@

$(BUILD)/waves_data.o: $(BUILD)/waves_data.c src/game/wave_resources.h
	$(CC) $(LIB_CFLAGS) -Isrc/game -c $< -o $@

ifneq ($(SDL2_DEP),)
$(SDL2_DEP):
	tools/fetch_sdl2.sh
endif

ifeq ($(PLATFORM),switch)
$(BUILD)/piu32.elf: $(GAME_OBJ) $(PLAT_OBJ) $(LIB_OBJ) $(BUILD)/waves_data.o
	$(CC) $(LDFLAGS) -o $@ $(filter %.o,$^) $(LDLIBS)

$(BUILD)/piu32.nacp:
	@mkdir -p $(BUILD)
	$(DEVKITPRO)/tools/bin/nacptool --create "Pump It Up Prex 3" "prex3" "0.1" $@

$(TARGET): $(BUILD)/piu32.elf $(BUILD)/piu32.nacp
	$(DEVKITPRO)/tools/bin/elf2nro $< $@ --nacp=$(BUILD)/piu32.nacp
else
$(TARGET): $(GAME_OBJ) $(PLAT_OBJ) $(LIB_OBJ) $(BUILD)/waves_data.o $(SDL2_DEP)
	$(CC) $(LDFLAGS) -o $@ $(filter %.o,$^) $(LDLIBS)
endif

$(BUILD)/src/%.o: src/%.c src/generated/piu32.h src/platform/plat.h src/platform/vfs.h
	@mkdir -p $(dir $@)
	$(CC) $(GAME_CFLAGS) -c $< -o $@

$(BUILD)/src/%.o: src/%.cpp src/generated/piu32.h src/platform/plat.h src/platform/vfs.h
	@mkdir -p $(dir $@)
	$(CXX) $(GAME_CXXFLAGS) -c $< -o $@

$(BUILD)/src/platform/%.o: src/platform/%.c src/platform/plat.h src/platform/vfs.h $(SDL2_DEP)
	@mkdir -p $(dir $@)
	$(CC) $(PLAT_CFLAGS) -c $< -o $@

$(BUILD)/third_party/%.o: third_party/%.c
	@mkdir -p $(dir $@)
	$(CC) $(LIB_CFLAGS) -c $< -o $@

# Automated tests: every tests/*.piu script (src/game/autotest.c), under Wine
# for the Windows build (make test), natively (make test-linux) or in the
# Ryujinx emulator for the Switch build (make test-switch).
.PHONY: test test-linux test-linux64 test-switch
ifeq ($(PLATFORM),switch)
test: $(TARGET)
	@fail=0; for t in tests/*.piu; do echo "== $$t"; PIU_NRO=$(TARGET) tools/run_test_switch.sh $$t || fail=1; done; exit $$fail
else ifneq ($(filter linux linux64,$(PLATFORM)),)
test: $(TARGET)
	@fail=0; for t in tests/*.piu; do echo "== $$t"; PIU_EXE=$(TARGET) tools/run_test_native.sh $$t || fail=1; done; exit $$fail
else
test: $(TARGET)
	@fail=0; for t in tests/*.piu; do echo "== $$t"; tools/run_test.sh $$t || fail=1; done; exit $$fail
endif

test-linux:
	$(MAKE) PLATFORM=linux test
test-linux64:
	$(MAKE) PLATFORM=linux64 test
test-switch:
	$(MAKE) PLATFORM=switch test

.PHONY: clean
clean:
	rm -rf $(BUILD)
