/* PIU32.EXE (Pump It Up Prex 3) types, globals and game function prototypes.
   Hand-maintained: first written from the Ghidra project by tools/export_header.py, edited by hand since the
   project left Ghidra (do not regenerate; the path keeps the name src/generated for the build scripts). */
#ifndef PIU32_H
#define PIU32_H

#include "win32_compat.h"   /* the Win32/DirectX/MSVC names the game code uses (src/platform) */
#include <stdbool.h>
#include "png.h"   /* libpng 1.2.5, third_party/ (includes zlib.h, setjmp.h) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <GL/gl.h>
#include <GL/glu.h>

#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
#include <stdarg.h>

/* Ghidra built-in type names used by the decompiled code. */
typedef unsigned char      byte;
typedef unsigned char      uchar;
typedef unsigned char      undefined;
typedef unsigned char      undefined1;
typedef unsigned short     ushort;
typedef unsigned short     word;
typedef unsigned short     undefined2;
typedef unsigned short     wchar16;
typedef unsigned int       uint;
typedef unsigned int       dword;
typedef unsigned int       undefined4;
typedef unsigned long      ulong;
typedef long long          longlong;
typedef unsigned long long ulonglong;
typedef unsigned long long undefined8;
typedef unsigned int       undefined3;  /* upper bytes of a register (CONCAT31) */
typedef double             float10;     /* x87 80-bit value; double (multiplatform-support.md, section 6) */
typedef int                code();      /* unprototyped: Ghidra calls through (code *) */

/* Windows struct tags Ghidra uses as type names. */
typedef struct tagRECT tagRECT;
typedef struct tagMSG tagMSG;
typedef struct _OSVERSIONINFOA _OSVERSIONINFOA;
typedef struct _OVERLAPPED _OVERLAPPED;

/* Ghidra p-code helpers (little-endian pieces). */
#define CONCAT11(h, l) ((ushort)(((uint)(byte)(h) << 8) | (byte)(l)))
#define CONCAT22(h, l) ((uint)(((uint)(ushort)(h) << 16) | (ushort)(l)))
#define CONCAT31(h, l) ((uint)(((uint)(h) << 8) | (byte)(l)))
#define CONCAT44(h, l) ((ulonglong)(((ulonglong)(uint)(h) << 32) | (uint)(l)))
#define SBORROW4(a, b) ((((int)(a) ^ (int)(b)) & ((int)(a) ^ (int)((int)(a) - (int)(b)))) < 0)
#define ABS(x) ((x) < 0 ? -(x) : (x))

#ifdef __cplusplus
#define _Static_assert static_assert
#define _Alignof alignof
#endif
#define PIU_ASSERT_SIZE(t, n) _Static_assert(sizeof(t) == (n), #t " size")
#define PIU_ASSERT_OFFSET(t, f, n) _Static_assert(offsetof(t, f) == (n), #t "." #f " offset")
/* structs with pointers have their original layout only with 4-byte pointers */
#define PIU_32BIT (UINTPTR_MAX == 0xffffffffu)
#define PIU_ASSERT_SIZE32(t, n) _Static_assert(!PIU_32BIT || sizeof(t) == (n), #t " size")
#define PIU_ASSERT_OFFSET32(t, f, n) _Static_assert(!PIU_32BIT || offsetof(t, f) == (n), #t "." #f " offset")

/* ---- Enums ---- */

typedef int GameInput;
enum {
    GI_P1_1 = 0x1,
    GI_P1_3 = 0x2,
    GI_P1_5 = 0x4,
    GI_P1_7 = 0x8,
    GI_P1_9 = 0x10,
    GI_P2_1 = 0x100,
    GI_P2_3 = 0x200,
    GI_P2_5 = 0x400,
    GI_P2_7 = 0x800,
    GI_P2_9 = 0x1000,
    GI_TEST = 0x10000,
    GI_SERVICE = 0x20000,
    GI_CLEAR = 0x40000,
    GI_COIN = 0x100000,
    GI_COIN2 = 0x200000,
};

typedef int Judgment;
enum {
    JUDGE_NONE = 0x0,
    JUDGE_PERFECT = 0x1,
    JUDGE_GREAT = 0x2,
    JUDGE_GOOD = 0x3,
    JUDGE_BAD = 0x4,
    JUDGE_MISS = 0x5,
    JUDGE_STEPG = 0x6,
    JUDGE_STEPW = 0x7,
};

typedef int StepMode;
enum {
    STEP_PRACTICE = 0x0,
    STEP_NORMAL = 0x1,
    STEP_HARD = 0x2,
    STEP_NIGHTMARE = 0x3,
    STEP_CRAZY = 0x4,
    STEP_FULL_DOUBLE = 0x5,
    STEP_HALF_DOUBLE = 0x6,
    STEP_DIVISION = 0x7,
    STEP_LIGHTMAP = 0x8,
};

typedef unsigned char StepNote;
enum {
    SS_NONE = 0x0,
    SS_NORMAL = 0x1,
    SS_STEPG = 0x2,
    SS_STEPW = 0x3,
    SS_ATTENTION = 0x4,
    SS_STEPB = 0x5,
    SS_LONG_START = 0xA,
    SS_LONG_MIDDLE = 0xB,
    SS_LONG_END = 0xC,
};

/* ---- Function types ---- */

typedef void ConsoleCommandFn(void);
typedef void __stdcall GlColorTableFn(GLenum target, GLenum internalformat, GLsizei width, GLenum format, GLenum type, const void *table);

/* ---- Structs ---- */

typedef struct AnimTexture AnimTexture;
typedef struct Bga Bga;
typedef struct BgaEvent BgaEvent;
typedef struct BgaLayer BgaLayer;
typedef struct ConsoleCommand ConsoleCommand;
typedef struct EepromImage EepromImage;
typedef struct ExFileEntry ExFileEntry;
typedef struct ExFileHandle ExFileHandle;
typedef struct ExFileHeader ExFileHeader;
typedef struct Han Han;
typedef struct LogObject LogObject;
typedef struct MediaPlayer MediaPlayer;
typedef struct PlayerState PlayerState;
typedef struct ResHandle ResHandle;
typedef struct ResPackEntry ResPackEntry;
typedef struct ResPackHeader ResPackHeader;
typedef struct ResPack ResPack;
typedef struct STXBlock STXBlock;
typedef struct STXBlockHeader STXBlockHeader;
typedef struct STXHeader STXHeader;
typedef struct SglImage SglImage;
typedef struct SglMaterial SglMaterial;
typedef struct SongBanner SongBanner;
typedef struct SongEntry SongEntry;
typedef struct SongModeList SongModeList;
typedef struct Sprite Sprite;
typedef struct SpriteFrame SpriteFrame;
typedef struct StageSlot StageSlot;
typedef struct TextureSlot TextureSlot;
typedef struct VslFrameMatrix VslFrameMatrix;
typedef struct VslMaterialSlot VslMaterialSlot;
typedef struct VslMesh VslMesh;
typedef struct VslModel VslModel;
typedef struct VslSceneFrame VslSceneFrame;

#pragma pack(push, 1)

struct AnimTexture {
    int frame_count;
    int unaccessed_4;   /* no instruction of PIU32.EXE reads or writes it: the AnimTexture methods (0x402f30-0x402fb0) and the g_vsl_material_slots users touch +0, +8 and +0xc only */
    uint *frame_flags;
    int *textures;
#ifdef __cplusplus
    AnimTexture * anim_texture_init();
    int anim_texture_alloc(int frame_count);
    void anim_texture_release_arrays();
#endif
};

struct SpriteFrame {
    char name[32];
    int texture;
    short x1;
    short y1;
    short x2;
    short y2;
    float u1;
    float v1;
    float u2;
    float v2;
};

struct Sprite {
    char name[32];
    short type;
    short frame_count;
    int pattern_a;
    int pattern_b;
    SpriteFrame frames[64];
};

struct BgaEvent {
    float x;
    float y;
    float center_x;
    float center_y;
    float scale_x;
    float scale_y;
    float rotation;
    float color[4];
    short time;
    short visible;
    short blend_mode;
    byte unread_32[14];   /* the tail of the 0x40-byte BGA2 event record: filled by res_fread(,0x40,) in bga_parse_bga2 (0x4036b0), read by nothing */
};

struct BgaLayer {
    char name[64];
    int event_count;
    Sprite sprite;
    BgaEvent events[300];
};

struct Bga {
    uint magic;   /* the only access in PIU32.EXE is one dword store, `mov dword [ecx],0x32414742` ("BGA2" in file order) at 0x004035fd (bga_parse_legacy) */
    int header[3];   /* the three dwords after "BGA2" in the file: bga_parse_bga2 reads them with one res_fread(,4,3,) (0x4036b0); nothing reads them back, so their meaning is unproven */
    byte unaccessed_10[244];   /* only the whole-object memset of bga_load (0x403790) covers it; the layers start at +0x104 (`add esi,0x104`) */
    BgaLayer layers[50];
};

struct ConsoleCommand {
    char *name;
    ConsoleCommandFn *handler;
};

struct EepromImage {
    byte unaccessed_000[1676];   /* no field access below +0x68c in PIU32.EXE: only the 0x800-byte block read/write (0x4176b0, 0x417740) and the 0xff fill of reset_eeprom_options (0x417670) cover it */
    uint ident;
    uint checksum;
    ushort song_play_counts[90];
    uint highscore_scores[20];
    char highscore_names[20][4];   /* 20 names of 4 bytes, one per highscore_scores entry: insert_highscore, set_highscore_entry and highscore_screen_init build 20 pointers 4 bytes apart (`lea ecx,[eax+0xedb410]`, eax stepping by 4 up to 0x50) */
    byte event_mode;
    byte game_level;
    byte stage_break;
    byte language;
    byte demo_sound;
    byte show_help;
    byte coin1_coins_per_credit;
    byte coin2_credits_per_coin;
    uint bookkeeping_coin1_count;
    uint bookkeeping_coin2_count;
    byte unread_7f8[4];   /* set_default_game_options (0x417410) stores 0 in each with four byte moves (0xedb470..0xedb473); nothing reads them, they are outside the 8 checksummed option bytes */
    uint bookkeeping_service_count;
};

struct ExFileEntry {
    char name[32];
    int32_t offset;
    int32_t size;
};

struct ExFileHandle {
    int32_t entry;
    int32_t position;
};

struct ExFileHeader {
    uchar unread_0[52];   /* ex_file_open (0x41dbb0) reads the 0x4c-byte header in one ovr_fread; only entry_count (0x12ff85c) and magic (0x12ff860) are used afterwards */
    int32_t entry_count;
    char magic[16];
    uchar unread_48[4];
};

struct Han {
#ifdef __cplusplus
    Han();
    virtual ~Han();   /* the compiler makes the scalar deleting destructor (0x00406560) and the vtable (0x00437304) */
#else
    void *vtable;
#endif
#ifdef __cplusplus
    ushort hangul_ks_to_johab(ushort ks_code);
    void bitmap_font_draw_ascii(float x,float y,char ch);
    void bitmap_font_draw_hangul_johab(float x,float y,ushort ks_code);
    void draw_text_string(float x,float y,char *text);
#endif
};

struct LogObject {
#ifdef __cplusplus
    LogObject();
    virtual ~LogObject();   /* the compiler makes the scalar deleting destructor (0x00406130) and the vtable (0x004372f8) */
#else
    void *vtable;
#endif
};

struct MediaPlayer {
#ifdef __cplusplus
    MediaPlayer();
    virtual ~MediaPlayer();   /* the compiler makes the scalar deleting destructor (0x0041cf70) and the vtable (0x00437588) */
#else
    void *vtable;
#endif
    /* unaccessed_*: no MediaPlayer method (0x41cf40-0x41d190) reads or writes these four dwords; the object is 0x28
       bytes (`push 0x28; call operator new` at 0x41d346 in create_media_player) */
    uint32_t unaccessed_4;
    int32_t is_open;
    int32_t is_playing;
    uint32_t unaccessed_10;
    uint32_t unaccessed_14;
    IGraphBuilder *graph;
    IMediaControl *control;
    IMediaEvent *event;
    uint32_t unaccessed_24;
#ifdef __cplusplus
    void media_open_file(char *path);
    void media_run();
    double media_get_current_position();
    int media_is_playing();
    int media_poll_complete_event();
    void media_stop_and_rewind();
#endif
};

struct PlayerState {
    uint score;
    uint total_score;
    float score_judge;
    int dv_perfect;
    int dv_great;
    int dv_good;
    int dv_bad;
    int dv_miss;
    int prev_stepw_count;
    int prev_stepg_count;
    int stepw_count;
    int stepg_count;
    int stepa_count;
    int stepb_count;
    int stepc_count;
    int perfect;
    int great;
    int good;
    int bad;
    int miss;
    int combo;
    int miss_combo;
    int max_combo;
    int gauge;
    int gauge_factor;
    int pending_judgment;
    int judgment;
    int display_judgment;
    int judgment_display_timer;
    int attention_flag;
    int div_step_g_w_compare;   /* written only (draw_and_advance_step_rows): 1 at each block change, then in division mode (flag 0x100) 2 when the block's div_step_g[0] > div_step_w[0], 3 when it is smaller; nothing reads it */
    int block_sub_index;
    int block_index;
    int next_sub_index;
    double block_tempo;
    uint *mode_flags_ptr;
    int unaccessed_94;   /* no access in PIU32.EXE (absolute 0xed5134/0xed51cc or through a PlayerState pointer); the 0x98 stride is proven by mode_flags_ptr of player 2 at 0xed51c8 */
};

struct ResHandle {
    int32_t in_use;
    int32_t size;
    int32_t position;
    uchar *data;
    FILE *file;   /* res_fclose (0x0041da00) passes it to the CRT fclose (0x00429fdd) when it is not NULL; nothing stores one */
};

struct ResPackEntry {
    char name[16];
    int32_t size;
    int32_t offset;
    uint32_t checksum;
    uchar key[16];
};

struct ResPackHeader {
    /* unread_*: res_load (0x41d839) reads the 0x18-byte header from the file; it uses entry_count (0x1309574),
       data_size (0x1309578) and checksum (0x1309580) only */
    uint32_t unread_0;
    uint32_t unread_4;
    int32_t entry_count;
    int32_t data_size;
    uint32_t unread_10;
    uint32_t checksum;
};

/* The loaded resource pack, one object at 0x01309568: ovr_init (0x0041d670) and res_unload (0x0041d6c0) clear it with a
   single `rep stos` of 0x2c08 dwords (0xb020 bytes) that starts at never_set_0 and ends with data. never_set_0 is only tested
   by res_unload (`mov eax,[0x1309568]; test eax,eax`) and cleared; no code of PIU32.EXE stores another value in it,
   so its meaning is unproven. header is read from the file as 0x18 bytes at 0x0130956c (res_load 0x0041d839). */
struct ResPack {
    int32_t never_set_0;
    ResPackHeader header;
    ResPackEntry entries[1024];
    uchar *data;
};

/* One pad's sensor word (g_p1_sensor 0x00f3ee64, g_p2_sensor 0x00f3ee6c): one nibble per sensor group, bit k of a
   nibble is scan phase k. scan_step_sensors (0x0041aab0) clears and sets the four low nibbles with 32-bit and/or on
   the whole word (`and edi,0xffffeeee`) and updates the fifth nibble as a 4-bit bitfield at bit 16 (byte load of
   [+2], `and edx,0xf`, shift, merge with `and esi,0xfff0ffff`); update_game_input (0x0041b340) tests it with
   `test byte [+2],0xf`. Whether the low 16 bits were one field or several in the original is unproven. */
typedef union PadSensorBits {
    uint all;
    struct { uint lo:16; uint hi:4; } s;
} PadSensorBits;

/* Shadow of an output port word (port 0x2a0: p1, port 0x2a2: p2). Bits 0-1 are a 2-bit bitfield (the sensor scan
   phase, stored by scan_step_sensors as `and al,0xfc` / `and eax,0xfffd; or al,1` / `or al,3`); the other bits are
   and/or-ed on the whole word by the light_* and coin functions. */
typedef union OutPortWord {
    ushort all;
    struct { ushort sel:2; } s;
} OutPortWord;

/* The two shadows are ONE 4-byte object at 0x00f3ee60: in scan phases 1 and 2 the original loads the first word with
   a 32-bit `mov eax,[0x00f3ee60]` (0x0041ac37, 0x0041ad93) and the second with a 16-bit `mov ax,[0x00f3ee62]`; VC6
   widens a 16-bit load only when 4 bytes of the object are there. With two separate ushort globals the compiler emits
   `mov ax` for both; with this type scan_step_sensors compiles to the original bytes from plain bitfield stores.
   Struct of two members or array of two: not decidable from the code. */
typedef struct OutPortWords {
    OutPortWord p1;
    OutPortWord p2;
} OutPortWords;

struct STXBlockHeader {
    float bpm;
    int beat_per_measure;
    int beat_split;
    int start_pos;
    int div_perfect[2];
    int div_great[2];
    int div_good[2];
    int div_bad[2];
    int div_miss[2];
    int div_step_g[2];
    int div_step_w[2];
    int div_step_a[2];
    int div_step_b[2];
    int div_step_c[2];
    uint high_speed;
    float pixel_per_tick;
    byte reserved[24];
};

struct STXBlock {
    STXBlockHeader header;
    int num_lines;
    BYTE *lines;
};

struct STXHeader {
    int ident;
    int step_version;
    int cipher_version;
    byte reserved[48];
    char song_name[64];
    char artist_name[64];
    char author_name[64];
    int offset_practice;
    int offset_normal;
    int offset_hard;
    int offset_nightmare;
    int offset_crazy;
    int offset_full_double;
    int offset_half_double;
    int offset_division;
    int offset_lightmap;
};

struct SglImage {
    int loaded;
    int width;
    int height;
    int pitch;
    int channels;
    byte pixels[262144];
};

struct SglMaterial {
    char name[32];
    uint flags;
    int key_count;
    int unread_28;   /* vsl_load_material reads 4 file bytes into it after flags (0x401236) and sgl_create_material copies it (0x4d06d8); nothing reads it */
    float *ambient;
    float *diffuse;
    float *specular;
    float *emission;
    float *shininess;
    float line_width;
#ifdef __cplusplus
    SglMaterial * material_init_keys();
    void material_reset_keys();
    int material_alloc_keys(int key_count);
    void material_free_keys();
#endif
};

struct SongBanner {
    char *tga_name;
    int texture;
    /* the two song numbers are an array: draw_song_banner indexes them with a counter 0..1
       (0x416c4e lea eax,[edi+4] from &texture; 0x416c51 cmp [eax],ebx; 0x416c56 add eax,4; 0x416c59 cmp esi,2) */
    int song_ids[2];
};

struct SongEntry {
    /* unaccessed_*: no access in PIU32.EXE. The 76-byte stride is proven (every index is scaled by 19*4); the last
       named byte is name[59]. The table starts 4 bytes before the first accessed field (0x00ed6fb0): 150 entries of 76
       bytes end exactly at 0x00ed9c38, where the module's static float (written by static_init_unused_f4096_00413b50)
       starts, and the table begins where g_png_mem_pos ends. Inferred from that exact tiling (no instruction touches the
       leading int); the accessed addresses are the same in either reading. */
    int unaccessed_0;
    int number;
    float bpm;
    char name[60];
    int unaccessed_72;
};

struct SongModeList {
    short first_slot;
    short slot_count;
};

/* STAGE.CFG slot, 4 bytes (index scaled by 4 everywhere; build_song_list_for_mode 0x416b18 copies one as a dword).
   +0 byte: stage_cfg_parse_slot stores 1/0 (0x413372, 0x4133a3), build_song_list_for_mode tests it (0x416b13 cmp byte).
   +1 signed 8-bit: stored from al (0x413362), its one reader sign-extends it (0x4150e2 movsx ecx,BYTE PTR
      [eax*4+0xed5439]) and passes it to draw_difficulty_icons as the icon count.
   +2 short: stored from ax (0x413393), read with movsx WORD (0x4169e1, 0x416cb7, 0x410e55). */
struct StageSlot {
    byte enabled;
    signed char difficulty_icons;
    short song_number;
};

struct TextureSlot {
    char name[32];
    uint gl_texture;
    short load_tag;
    short width;
    short height;
    short bits_per_pixel;
    byte format;
    byte unaccessed_2d[7];   /* no access past format (+0x2c) in the tm_* functions; the 52-byte stride is proven (tm_init clears 128 slots as 0x1a00 bytes) */
};

struct VslFrameMatrix {
    float m[16];
#ifdef __cplusplus
    int vsl_read_matrix_4x3(int file);
#endif
};

struct VslMaterialSlot {
    int sgl_material;
    int key_count;
    int is_animated;
    int anim_frame_count;
    AnimTexture anim;
};

struct VslMesh {
    int group_count;
    int *group_vertex_counts;
    int *group_materials;
    float *vertices_xyzuv;
    int frame_count;
    /* one 0x40-byte matrix per frame: vsl_mesh_load (0x401d60) allocates frame_count << 6 bytes and calls
       vsl_read_matrix_4x3 with this = base + i * 0x40; vsl_mesh_draw passes base + (frame << 6) to glMultMatrixf
       (0x401f4b `shl eax,6`) */
    VslFrameMatrix *frame_matrices;
#ifdef __cplusplus
    int vsl_mesh_load(int file);
    void vsl_mesh_free();
    int vsl_mesh_draw(int frame);
#endif
};

struct VslModel {
    int mesh_count;
    VslMesh *meshes;
    int material_count;
    int *materials;
    /* unread_*: vsl_model_load (0x401ba0) reads two file dwords into them before the mesh count; nothing reads them */
    int unread_10;
    int unread_14;
#ifdef __cplusplus
    int vsl_model_load(char *path);
    void vsl_model_free();
    void vsl_model_draw(int frame);
#endif
};

struct VslSceneFrame {
    short model[3];
    short model_frame[3];
};

#pragma pack(pop)

PIU_ASSERT_OFFSET32(AnimTexture, frame_count, 0);
PIU_ASSERT_OFFSET32(AnimTexture, unaccessed_4, 4);
PIU_ASSERT_OFFSET32(AnimTexture, frame_flags, 8);
PIU_ASSERT_OFFSET32(AnimTexture, textures, 12);
PIU_ASSERT_SIZE32(AnimTexture, 16);
PIU_ASSERT_OFFSET(SpriteFrame, name, 0);
PIU_ASSERT_OFFSET(SpriteFrame, texture, 32);
PIU_ASSERT_OFFSET(SpriteFrame, x1, 36);
PIU_ASSERT_OFFSET(SpriteFrame, y1, 38);
PIU_ASSERT_OFFSET(SpriteFrame, x2, 40);
PIU_ASSERT_OFFSET(SpriteFrame, y2, 42);
PIU_ASSERT_OFFSET(SpriteFrame, u1, 44);
PIU_ASSERT_OFFSET(SpriteFrame, v1, 48);
PIU_ASSERT_OFFSET(SpriteFrame, u2, 52);
PIU_ASSERT_OFFSET(SpriteFrame, v2, 56);
PIU_ASSERT_SIZE(SpriteFrame, 60);
PIU_ASSERT_OFFSET(Sprite, name, 0);
PIU_ASSERT_OFFSET(Sprite, type, 32);
PIU_ASSERT_OFFSET(Sprite, frame_count, 34);
PIU_ASSERT_OFFSET(Sprite, pattern_a, 36);
PIU_ASSERT_OFFSET(Sprite, pattern_b, 40);
PIU_ASSERT_OFFSET(Sprite, frames, 44);
PIU_ASSERT_SIZE(Sprite, 3884);
PIU_ASSERT_OFFSET(BgaEvent, x, 0);
PIU_ASSERT_OFFSET(BgaEvent, y, 4);
PIU_ASSERT_OFFSET(BgaEvent, center_x, 8);
PIU_ASSERT_OFFSET(BgaEvent, center_y, 12);
PIU_ASSERT_OFFSET(BgaEvent, scale_x, 16);
PIU_ASSERT_OFFSET(BgaEvent, scale_y, 20);
PIU_ASSERT_OFFSET(BgaEvent, rotation, 24);
PIU_ASSERT_OFFSET(BgaEvent, color, 28);
PIU_ASSERT_OFFSET(BgaEvent, time, 44);
PIU_ASSERT_OFFSET(BgaEvent, visible, 46);
PIU_ASSERT_OFFSET(BgaEvent, blend_mode, 48);
PIU_ASSERT_OFFSET(BgaEvent, unread_32, 50);
PIU_ASSERT_SIZE(BgaEvent, 64);
PIU_ASSERT_OFFSET(BgaLayer, name, 0);
PIU_ASSERT_OFFSET(BgaLayer, event_count, 64);
PIU_ASSERT_OFFSET(BgaLayer, sprite, 68);
PIU_ASSERT_OFFSET(BgaLayer, events, 3952);
PIU_ASSERT_SIZE(BgaLayer, 23152);
PIU_ASSERT_OFFSET(Bga, magic, 0);
PIU_ASSERT_OFFSET(Bga, header, 4);
PIU_ASSERT_OFFSET(Bga, unaccessed_10, 16);
PIU_ASSERT_OFFSET(Bga, layers, 260);
PIU_ASSERT_SIZE(Bga, 1157860);
PIU_ASSERT_OFFSET32(ConsoleCommand, name, 0);
PIU_ASSERT_OFFSET32(ConsoleCommand, handler, 4);
PIU_ASSERT_SIZE32(ConsoleCommand, 8);
PIU_ASSERT_OFFSET(EepromImage, unaccessed_000, 0);
PIU_ASSERT_OFFSET(EepromImage, ident, 1676);
PIU_ASSERT_OFFSET(EepromImage, checksum, 1680);
PIU_ASSERT_OFFSET(EepromImage, song_play_counts, 1684);
PIU_ASSERT_OFFSET(EepromImage, highscore_scores, 1864);
PIU_ASSERT_OFFSET(EepromImage, highscore_names, 1944);
PIU_ASSERT_OFFSET(EepromImage, event_mode, 2024);
PIU_ASSERT_OFFSET(EepromImage, game_level, 2025);
PIU_ASSERT_OFFSET(EepromImage, stage_break, 2026);
PIU_ASSERT_OFFSET(EepromImage, language, 2027);
PIU_ASSERT_OFFSET(EepromImage, demo_sound, 2028);
PIU_ASSERT_OFFSET(EepromImage, show_help, 2029);
PIU_ASSERT_OFFSET(EepromImage, coin1_coins_per_credit, 2030);
PIU_ASSERT_OFFSET(EepromImage, coin2_credits_per_coin, 2031);
PIU_ASSERT_OFFSET(EepromImage, bookkeeping_coin1_count, 2032);
PIU_ASSERT_OFFSET(EepromImage, bookkeeping_coin2_count, 2036);
PIU_ASSERT_OFFSET(EepromImage, unread_7f8, 2040);
PIU_ASSERT_OFFSET(EepromImage, bookkeeping_service_count, 2044);
PIU_ASSERT_SIZE(EepromImage, 2048);
PIU_ASSERT_OFFSET(ExFileEntry, name, 0);
PIU_ASSERT_OFFSET(ExFileEntry, offset, 32);
PIU_ASSERT_OFFSET(ExFileEntry, size, 36);
PIU_ASSERT_SIZE(ExFileEntry, 40);
PIU_ASSERT_OFFSET(ExFileHandle, entry, 0);
PIU_ASSERT_OFFSET(ExFileHandle, position, 4);
PIU_ASSERT_SIZE(ExFileHandle, 8);
PIU_ASSERT_OFFSET(ExFileHeader, unread_0, 0);
PIU_ASSERT_OFFSET(ExFileHeader, entry_count, 52);
PIU_ASSERT_OFFSET(ExFileHeader, magic, 56);
PIU_ASSERT_OFFSET(ExFileHeader, unread_48, 72);
PIU_ASSERT_SIZE(ExFileHeader, 76);
#ifndef __cplusplus
PIU_ASSERT_OFFSET32(Han, vtable, 0);
#endif
PIU_ASSERT_SIZE32(Han, 4);
#ifndef __cplusplus
PIU_ASSERT_OFFSET32(LogObject, vtable, 0);
#endif
PIU_ASSERT_SIZE32(LogObject, 4);
#ifndef __cplusplus
PIU_ASSERT_OFFSET32(MediaPlayer, vtable, 0);
#endif
PIU_ASSERT_OFFSET32(MediaPlayer, unaccessed_4, 4);
PIU_ASSERT_OFFSET32(MediaPlayer, is_open, 8);
PIU_ASSERT_OFFSET32(MediaPlayer, is_playing, 12);
PIU_ASSERT_OFFSET32(MediaPlayer, unaccessed_10, 16);
PIU_ASSERT_OFFSET32(MediaPlayer, unaccessed_14, 20);
PIU_ASSERT_OFFSET32(MediaPlayer, graph, 24);
PIU_ASSERT_OFFSET32(MediaPlayer, control, 28);
PIU_ASSERT_OFFSET32(MediaPlayer, event, 32);
PIU_ASSERT_OFFSET32(MediaPlayer, unaccessed_24, 36);
PIU_ASSERT_SIZE32(MediaPlayer, 40);
PIU_ASSERT_OFFSET32(PlayerState, score, 0);
PIU_ASSERT_OFFSET32(PlayerState, total_score, 4);
PIU_ASSERT_OFFSET32(PlayerState, score_judge, 8);
PIU_ASSERT_OFFSET32(PlayerState, dv_perfect, 12);
PIU_ASSERT_OFFSET32(PlayerState, dv_great, 16);
PIU_ASSERT_OFFSET32(PlayerState, dv_good, 20);
PIU_ASSERT_OFFSET32(PlayerState, dv_bad, 24);
PIU_ASSERT_OFFSET32(PlayerState, dv_miss, 28);
PIU_ASSERT_OFFSET32(PlayerState, prev_stepw_count, 32);
PIU_ASSERT_OFFSET32(PlayerState, prev_stepg_count, 36);
PIU_ASSERT_OFFSET32(PlayerState, stepw_count, 40);
PIU_ASSERT_OFFSET32(PlayerState, stepg_count, 44);
PIU_ASSERT_OFFSET32(PlayerState, stepa_count, 48);
PIU_ASSERT_OFFSET32(PlayerState, stepb_count, 52);
PIU_ASSERT_OFFSET32(PlayerState, stepc_count, 56);
PIU_ASSERT_OFFSET32(PlayerState, perfect, 60);
PIU_ASSERT_OFFSET32(PlayerState, great, 64);
PIU_ASSERT_OFFSET32(PlayerState, good, 68);
PIU_ASSERT_OFFSET32(PlayerState, bad, 72);
PIU_ASSERT_OFFSET32(PlayerState, miss, 76);
PIU_ASSERT_OFFSET32(PlayerState, combo, 80);
PIU_ASSERT_OFFSET32(PlayerState, miss_combo, 84);
PIU_ASSERT_OFFSET32(PlayerState, max_combo, 88);
PIU_ASSERT_OFFSET32(PlayerState, gauge, 92);
PIU_ASSERT_OFFSET32(PlayerState, gauge_factor, 96);
PIU_ASSERT_OFFSET32(PlayerState, pending_judgment, 100);
PIU_ASSERT_OFFSET32(PlayerState, judgment, 104);
PIU_ASSERT_OFFSET32(PlayerState, display_judgment, 108);
PIU_ASSERT_OFFSET32(PlayerState, judgment_display_timer, 112);
PIU_ASSERT_OFFSET32(PlayerState, attention_flag, 116);
PIU_ASSERT_OFFSET32(PlayerState, div_step_g_w_compare, 120);
PIU_ASSERT_OFFSET32(PlayerState, block_sub_index, 124);
PIU_ASSERT_OFFSET32(PlayerState, block_index, 128);
PIU_ASSERT_OFFSET32(PlayerState, next_sub_index, 132);
PIU_ASSERT_OFFSET32(PlayerState, block_tempo, 136);
PIU_ASSERT_OFFSET32(PlayerState, mode_flags_ptr, 144);
PIU_ASSERT_OFFSET32(PlayerState, unaccessed_94, 148);
PIU_ASSERT_SIZE32(PlayerState, 152);
PIU_ASSERT_OFFSET32(ResHandle, in_use, 0);
PIU_ASSERT_OFFSET32(ResHandle, size, 4);
PIU_ASSERT_OFFSET32(ResHandle, position, 8);
PIU_ASSERT_OFFSET32(ResHandle, data, 12);
PIU_ASSERT_OFFSET32(ResHandle, file, 16);
PIU_ASSERT_SIZE32(ResHandle, 20);
PIU_ASSERT_OFFSET(ResPackEntry, name, 0);
PIU_ASSERT_OFFSET(ResPackEntry, size, 16);
PIU_ASSERT_OFFSET(ResPackEntry, offset, 20);
PIU_ASSERT_OFFSET(ResPackEntry, checksum, 24);
PIU_ASSERT_OFFSET(ResPackEntry, key, 28);
PIU_ASSERT_SIZE(ResPackEntry, 44);
PIU_ASSERT_OFFSET(ResPackHeader, unread_0, 0);
PIU_ASSERT_OFFSET(ResPackHeader, unread_4, 4);
PIU_ASSERT_OFFSET(ResPackHeader, entry_count, 8);
PIU_ASSERT_OFFSET(ResPackHeader, data_size, 12);
PIU_ASSERT_OFFSET(ResPackHeader, unread_10, 16);
PIU_ASSERT_OFFSET(ResPackHeader, checksum, 20);
PIU_ASSERT_SIZE(ResPackHeader, 24);
PIU_ASSERT_OFFSET32(ResPack, never_set_0, 0);
PIU_ASSERT_OFFSET32(ResPack, header, 4);
PIU_ASSERT_OFFSET32(ResPack, entries, 28);
PIU_ASSERT_OFFSET32(ResPack, data, 45084);
PIU_ASSERT_SIZE32(ResPack, 45088);
PIU_ASSERT_SIZE(PadSensorBits, 4);
PIU_ASSERT_SIZE(OutPortWord, 2);
PIU_ASSERT_SIZE(OutPortWords, 4);
PIU_ASSERT_OFFSET(STXBlockHeader, bpm, 0);
PIU_ASSERT_OFFSET(STXBlockHeader, beat_per_measure, 4);
PIU_ASSERT_OFFSET(STXBlockHeader, beat_split, 8);
PIU_ASSERT_OFFSET(STXBlockHeader, start_pos, 12);
PIU_ASSERT_OFFSET(STXBlockHeader, div_perfect, 16);
PIU_ASSERT_OFFSET(STXBlockHeader, div_great, 24);
PIU_ASSERT_OFFSET(STXBlockHeader, div_good, 32);
PIU_ASSERT_OFFSET(STXBlockHeader, div_bad, 40);
PIU_ASSERT_OFFSET(STXBlockHeader, div_miss, 48);
PIU_ASSERT_OFFSET(STXBlockHeader, div_step_g, 56);
PIU_ASSERT_OFFSET(STXBlockHeader, div_step_w, 64);
PIU_ASSERT_OFFSET(STXBlockHeader, div_step_a, 72);
PIU_ASSERT_OFFSET(STXBlockHeader, div_step_b, 80);
PIU_ASSERT_OFFSET(STXBlockHeader, div_step_c, 88);
PIU_ASSERT_OFFSET(STXBlockHeader, high_speed, 96);
PIU_ASSERT_OFFSET(STXBlockHeader, pixel_per_tick, 100);
PIU_ASSERT_OFFSET(STXBlockHeader, reserved, 104);
PIU_ASSERT_SIZE(STXBlockHeader, 128);
PIU_ASSERT_OFFSET32(STXBlock, header, 0);
PIU_ASSERT_OFFSET32(STXBlock, num_lines, 128);
PIU_ASSERT_OFFSET32(STXBlock, lines, 132);
PIU_ASSERT_SIZE32(STXBlock, 136);
PIU_ASSERT_OFFSET(STXHeader, ident, 0);
PIU_ASSERT_OFFSET(STXHeader, step_version, 4);
PIU_ASSERT_OFFSET(STXHeader, cipher_version, 8);
PIU_ASSERT_OFFSET(STXHeader, reserved, 12);
PIU_ASSERT_OFFSET(STXHeader, song_name, 60);
PIU_ASSERT_OFFSET(STXHeader, artist_name, 124);
PIU_ASSERT_OFFSET(STXHeader, author_name, 188);
PIU_ASSERT_OFFSET(STXHeader, offset_practice, 252);
PIU_ASSERT_OFFSET(STXHeader, offset_normal, 256);
PIU_ASSERT_OFFSET(STXHeader, offset_hard, 260);
PIU_ASSERT_OFFSET(STXHeader, offset_nightmare, 264);
PIU_ASSERT_OFFSET(STXHeader, offset_crazy, 268);
PIU_ASSERT_OFFSET(STXHeader, offset_full_double, 272);
PIU_ASSERT_OFFSET(STXHeader, offset_half_double, 276);
PIU_ASSERT_OFFSET(STXHeader, offset_division, 280);
PIU_ASSERT_OFFSET(STXHeader, offset_lightmap, 284);
PIU_ASSERT_SIZE(STXHeader, 288);
PIU_ASSERT_OFFSET(SglImage, loaded, 0);
PIU_ASSERT_OFFSET(SglImage, width, 4);
PIU_ASSERT_OFFSET(SglImage, height, 8);
PIU_ASSERT_OFFSET(SglImage, pitch, 12);
PIU_ASSERT_OFFSET(SglImage, channels, 16);
PIU_ASSERT_OFFSET(SglImage, pixels, 20);
PIU_ASSERT_SIZE(SglImage, 262164);
PIU_ASSERT_OFFSET32(SglMaterial, name, 0);
PIU_ASSERT_OFFSET32(SglMaterial, flags, 32);
PIU_ASSERT_OFFSET32(SglMaterial, key_count, 36);
PIU_ASSERT_OFFSET32(SglMaterial, unread_28, 40);
PIU_ASSERT_OFFSET32(SglMaterial, ambient, 44);
PIU_ASSERT_OFFSET32(SglMaterial, diffuse, 48);
PIU_ASSERT_OFFSET32(SglMaterial, specular, 52);
PIU_ASSERT_OFFSET32(SglMaterial, emission, 56);
PIU_ASSERT_OFFSET32(SglMaterial, shininess, 60);
PIU_ASSERT_OFFSET32(SglMaterial, line_width, 64);
PIU_ASSERT_SIZE32(SglMaterial, 68);
PIU_ASSERT_OFFSET32(SongBanner, tga_name, 0);
PIU_ASSERT_OFFSET32(SongBanner, texture, 4);
PIU_ASSERT_OFFSET32(SongBanner, song_ids, 8);
PIU_ASSERT_SIZE32(SongBanner, 16);
PIU_ASSERT_OFFSET(SongEntry, unaccessed_0, 0);
PIU_ASSERT_OFFSET(SongEntry, number, 4);
PIU_ASSERT_OFFSET(SongEntry, bpm, 8);
PIU_ASSERT_OFFSET(SongEntry, name, 12);
PIU_ASSERT_OFFSET(SongEntry, unaccessed_72, 72);
PIU_ASSERT_SIZE(SongEntry, 76);
PIU_ASSERT_OFFSET(SongModeList, first_slot, 0);
PIU_ASSERT_OFFSET(SongModeList, slot_count, 2);
PIU_ASSERT_SIZE(SongModeList, 4);
PIU_ASSERT_OFFSET(StageSlot, enabled, 0);
PIU_ASSERT_OFFSET(StageSlot, difficulty_icons, 1);
PIU_ASSERT_OFFSET(StageSlot, song_number, 2);
PIU_ASSERT_SIZE(StageSlot, 4);
PIU_ASSERT_OFFSET(TextureSlot, name, 0);
PIU_ASSERT_OFFSET(TextureSlot, gl_texture, 32);
PIU_ASSERT_OFFSET(TextureSlot, load_tag, 36);
PIU_ASSERT_OFFSET(TextureSlot, width, 38);
PIU_ASSERT_OFFSET(TextureSlot, height, 40);
PIU_ASSERT_OFFSET(TextureSlot, bits_per_pixel, 42);
PIU_ASSERT_OFFSET(TextureSlot, format, 44);
PIU_ASSERT_OFFSET(TextureSlot, unaccessed_2d, 45);
PIU_ASSERT_SIZE(TextureSlot, 52);
PIU_ASSERT_OFFSET(VslFrameMatrix, m, 0);
PIU_ASSERT_SIZE(VslFrameMatrix, 64);
PIU_ASSERT_OFFSET32(VslMaterialSlot, sgl_material, 0);
PIU_ASSERT_OFFSET32(VslMaterialSlot, key_count, 4);
PIU_ASSERT_OFFSET32(VslMaterialSlot, is_animated, 8);
PIU_ASSERT_OFFSET32(VslMaterialSlot, anim_frame_count, 12);
PIU_ASSERT_OFFSET32(VslMaterialSlot, anim, 16);
PIU_ASSERT_SIZE32(VslMaterialSlot, 32);
PIU_ASSERT_OFFSET32(VslMesh, group_count, 0);
PIU_ASSERT_OFFSET32(VslMesh, group_vertex_counts, 4);
PIU_ASSERT_OFFSET32(VslMesh, group_materials, 8);
PIU_ASSERT_OFFSET32(VslMesh, vertices_xyzuv, 12);
PIU_ASSERT_OFFSET32(VslMesh, frame_count, 16);
PIU_ASSERT_OFFSET32(VslMesh, frame_matrices, 20);
PIU_ASSERT_SIZE32(VslMesh, 24);
PIU_ASSERT_OFFSET32(VslModel, mesh_count, 0);
PIU_ASSERT_OFFSET32(VslModel, meshes, 4);
PIU_ASSERT_OFFSET32(VslModel, material_count, 8);
PIU_ASSERT_OFFSET32(VslModel, materials, 12);
PIU_ASSERT_OFFSET32(VslModel, unread_10, 16);
PIU_ASSERT_OFFSET32(VslModel, unread_14, 20);
PIU_ASSERT_SIZE32(VslModel, 24);
PIU_ASSERT_OFFSET(VslSceneFrame, model, 0);
PIU_ASSERT_OFFSET(VslSceneFrame, model_frame, 6);
PIU_ASSERT_SIZE(VslSceneFrame, 12);

/* ---- Globals referenced by the game code (address, Ghidra type) ---- */

/* The BSS globals are declared at the end of the globals, as members of one struct (see "BSS"). */

extern char g_str_rb[3];  /* 0x0043a0c8 .data char[3] */
extern char g_str_rt[3];  /* 0x0043a20c .data char[3] */
extern char g_str__ifl[5];  /* 0x0043a210 .data char[5] */
extern char g_str__png[5];  /* 0x0043a300 .data char[5] */
extern char g_str_bmp[5];  /* 0x0043a308 .data char[5] */
extern char g_str_1_2_5[6];  /* 0x0043a484 .data string */
extern float g_bga_color_scale;  /* 0x0043a500 .data float */
extern float g_bga_alpha_scale;  /* 0x0043a504 .data float */
extern char g_str_Now_Loading__s___[18];  /* 0x0043a574 .data string */
extern int g_scene_state;  /* 0x0043a59c .data int */
extern char *g_dir_suffixes[2];  /* 0x0043a5a0 .data char *[2] */
extern char *g_unreferenced_string_ptrs[3];  /* 0x0043a5a8 .data char *[3] */
extern char g_str_font_tga[9];  /* 0x0043a790 .data string */
extern char g_str_wb[3];  /* 0x0043a7a8 .data char[3] */
extern ConsoleCommand g_console_commands[16];  /* 0x0043a848 .data ConsoleCommand[16] */
extern byte g_ascii_font_8x16[4096];  /* 0x0043acf8 .data byte[4096] */
extern byte g_hangul_initial_glyphs[5120];  /* 0x0043bcf8 .data byte[5120] */
extern byte g_hangul_vowel_glyphs[2816];  /* 0x0043d0f8 .data byte[2816] */
extern byte g_hangul_final_glyphs[3584];  /* 0x0043dbf8 .data byte[3584] */
extern ushort g_ks_to_johab[2350];  /* 0x0043e9f8 .data ushort[2350] */
extern BYTE g_johab_initial_index[32];  /* 0x0043fc54 .data BYTE[32] */
extern BYTE g_johab_vowel_index[32];  /* 0x0043fc74 .data BYTE[32] */
extern BYTE g_johab_final_index[32];  /* 0x0043fc94 .data BYTE[32] */
extern byte g_hangul_initial_set_no_final[24];  /* 0x0043fcb4 .data byte[24] */
extern byte g_hangul_initial_set_with_final[24];  /* 0x0043fccc .data byte[24] */
extern byte g_hangul_final_set[24];  /* 0x0043fce4 .data byte[24] */
extern char g_big_font_glyph_col[60];  /* 0x0043fcfc .data char[60] */
extern char g_big_font_glyph_row[60];  /* 0x0043fd38 .data char[60] */
extern char g_big_font_charset[60];  /* 0x0043fd74 .data char[60] */
extern int g_name_wheel_scroll_enabled;  /* 0x0043fdb0 .data int */
extern float g_name_wheel_x[6];  /* 0x0043fdb4 .data float[6] */
extern float g_name_wheel_y[6];  /* 0x0043fdcc .data float[6] */
extern float g_name_wheel_scale[5];  /* 0x0043fde4 .data float[5] */
extern char g_str_FONT4_TGA[10];  /* 0x0043fe1c .data string */
extern char g_str_FONT3_TGA[10];  /* 0x0043fe28 .data string */
extern char g_str_FONT2_TGA[10];  /* 0x0043fe34 .data string */
extern char g_str_FONT1_TGA[10];  /* 0x0043fe40 .data string */
extern char g_str__c_c_c_c[9];  /* 0x0043fe60 .data string */
extern uint g_attract_light_patterns[8];  /* 0x0043fe90 .data uint[8] */
extern int g_start_screen_frame_base[16];  /* 0x0043feb0 .data int[16] */
extern char g_str__s[3];  /* 0x0043ff18 .data char[3] */
extern int g_p1_scroll_speed;  /* 0x0043ff28 .data int */
extern int g_p2_scroll_speed;  /* 0x0043ff2c .data int */
extern int g_p1_high_speed;  /* 0x0043ff30 .data int */
extern int g_p2_high_speed;  /* 0x0043ff34 .data int */
extern uint g_game_flags;  /* 0x0043ff38 .data uint */
extern float g_panel_flash_alpha[9];  /* 0x0043ff3c .data float[9] */
extern int g_judgment_x[3];  /* 0x0043ff68 .data int[3] */
extern float g_judgment_stepgw_scale;  /* 0x0043ffac .data float */
extern float g_judgment_fade_x_scale[8];  /* 0x0043ffb0 .data float[8] */
extern int g_panel_column[10];  /* 0x0043ffd0 .data int[10] */
extern uint g_panel_input_mask[20];  /* 0x0043fff8 .data uint[20] */
extern int g_p1_speed_step;  /* 0x00440048 .data int */
extern int g_p2_speed_step;  /* 0x0044004c .data int */
extern float g_gauge_beat_pulse[60];  /* 0x00440050 .data float[60] */
extern byte g_step_codes_9[45];  /* 0x004402f0 .data byte[45] */
extern byte g_step_codes_5[10];  /* 0x00440320 .data byte[10] */
extern byte g_step_code_reset[6];  /* 0x0044032c .data byte[6] */
extern int g_song_list_mode;  /* 0x0044033c .data int */
extern int g_prev_select_channel;  /* 0x00440340 .data int */
extern char *g_stage_cfg_delimiters;  /* 0x00440344 .data char * */
extern int g_song_select_layer_frame_base[8];  /* 0x004403bc .data int[8] */
extern SongBanner g_song_banners[45];  /* 0x004403e0 .data SongBanner[45] */
extern byte g_title_card_color[4];  /* 0x004406b0 .data byte[4] */
extern char g_str_MODE[5];  /* 0x004408d4 .data char[5] */
extern char g_str_S[2];  /* 0x004408e0 .data char[2] */
extern float g_screen_test_colors[24];  /* 0x004409c8 .data float[24] */
extern int g_sound_test_wave;  /* 0x00440a28 .data int */
extern int g_sound_test_song;  /* 0x00440a2c .data int */
extern int g_eeprom_test_passed;  /* 0x00440a58 .data int */
extern char *g_sound_test_menu_text[6];  /* 0x00440a5c .data char *[6] */
extern char *g_clear_bookkeeping_text[4];  /* 0x00440a74 .data char *[4] */
extern char *g_bookkeeping_menu_text[4];  /* 0x00440a84 .data char *[4] */
extern char g_str_AUDIO__03d_AUD[15];  /* 0x00441094 .data string */
extern ushort g_coin1_debounce;  /* 0x0044130c .data ushort */
extern ushort g_coin2_debounce;  /* 0x0044130e .data ushort */
extern ushort g_port_2ae_eeprom_shadow;  /* 0x00441360 .data ushort */
extern int g_window_mode;  /* 0x00441364 .data int */
extern PIXELFORMATDESCRIPTOR g_pixel_format_template;  /* 0x00441368 .data PIXELFORMATDESCRIPTOR */
extern ushort g_port_2ae_shadow;  /* 0x00441648 .data ushort */
extern byte g_lockchip_test_challenges[1700];  /* 0x00441650 .data byte[1700] */
extern byte g_lockchip_test_responses[1700];  /* 0x00441cf8 .data byte[1700] */
extern byte g_lockchip_test_lengths[100];  /* 0x004423a0 .data byte[100] */
extern int g_current_res_pack;  /* 0x00442454 .data int */
extern char g_str_fa_____________[16];  /* 0x004424d0 .data char[16] */
extern VslMaterialSlot g_vsl_material_slots[500];  /* 0x004c89a0, defined in vsl_material.cpp */
extern int g_sgl_registry_color_count;  /* 0x004d9364, defined in anim_texture.cpp */
extern char g_sgl_registry_alpha_files[500][32];  /* 0x004d9370, defined in sgl_texture.c */
extern char g_sgl_registry_color_files[500][32];  /* 0x004e4ef8, defined in sgl_texture.c */
/* split_path_name_ext (0x4030f0) is the only user of both: it clears the two ints (0x403117, 0x40312a) and 0x96 dwords
   (2 * 300 bytes) at 0x575d68, appends each path byte to field 0 (name) or 1 (extension) at the field's length, and
   returns 0x575d68 and 0x575e94 (= +300) as *out_name and *out_ext. */
/* An array of 12-byte records: load_vsl_scene (0x403240) reads g_vsl_scene_frame_count records of 0xc bytes into it
   and draw_vsl_scene indexes it (0x403330: `lea ebx,[eax*4+0x576e18]` with eax = frame * 3). No code bounds the
   count; 36000 is the room up to the next referenced global (g_vsl_model_count 0x5e0598: 0x69780 bytes = 36000 * 12)
   and nothing else refers into that range, so the declared length is the layout's, not a tested limit. */
extern Bga g_bga_scene;  /* 0x00815bc0, defined in name_entry.c */
extern Sprite g_sprite_arrow545;  /* 0x009306a8, defined in system.cpp */
extern Sprite g_sprite_arrow542;  /* 0x009315d8, defined in system.cpp */
extern Sprite g_sprite_arrow544;  /* 0x00932508, defined in system.cpp */
extern Sprite g_sprite_arrow541;  /* 0x00933438, defined in system.cpp */
extern Sprite g_sprite_arrow543;  /* 0x00934368, defined in system.cpp */
extern Sprite g_sprite_01;  /* 0x00935320, defined in system.cpp */
extern Sprite g_sprite_02;  /* 0x0093624c, defined in system.cpp */
extern Sprite g_sprite_w03;  /* 0x00937178, defined in system.cpp */
extern Sprite g_sprite_03;  /* 0x00938fd0, defined in system.cpp */
extern Sprite g_sprite_04;  /* 0x00939efc, defined in system.cpp */
extern Sprite g_sprite_05;  /* 0x0093ae28, defined in system.cpp */
extern Sprite g_sprite_w05;  /* 0x0093bd54, defined in system.cpp */
extern uint g_frame_count;  /* 0x0093cc80, defined in credit.c */
extern int g_file_read_timeout_count;  /* 0x0093cc98, defined in respack.c */
extern uint g_key_char;  /* 0x0093cc9c, defined in winmain.c */
extern Sprite g_sprite_hd01;  /* 0x00a57808, defined in system.cpp */
extern Sprite g_sprite_hd02;  /* 0x00a58734, defined in system.cpp */
extern Sprite g_sprite_hd03;  /* 0x00a59660, defined in system.cpp */
extern Sprite g_sprite_hd05;  /* 0x00a5a58c, defined in system.cpp */
extern Sprite g_sprite_w01;  /* 0x00dab570, defined in system.cpp */
extern Sprite g_sprite_w02;  /* 0x00dac49c, defined in system.cpp */
extern Sprite g_sprite_arrowetc;  /* 0x00dad3d0, defined in system.cpp */
extern Sprite g_sprite_bt_mc01;  /* 0x00dae300, defined in system.cpp */
extern int g_coin_units;  /* 0x00db0164, defined in credit.c */
extern uint g_game_input;  /* 0x00ecac54, defined in keyboard.c */
extern int g_dec00_texture;  /* 0x00ecac58, defined in system.cpp */  /* tm_load_texture("dec00.tga") result (0x404089), argument of tm_bind_texture in combo_draw (0x409cd0) */
extern LogObject g_log_object;  /* 0x00ecac5c, defined in keyboard.c */
extern Sprite g_sprite_m01;  /* 0x00ecac68, defined in system.cpp */
extern Sprite g_sprite_m02;  /* 0x00ecbb94, defined in system.cpp */
extern Sprite g_sprite_m04;  /* 0x00ecd9ec, defined in system.cpp */
extern Sprite g_sprite_m05;  /* 0x00ece918, defined in system.cpp */
extern int g_file_load_error_count;  /* 0x00ecf89c, defined in system.cpp */
extern Sprite g_sprite_arrowf;  /* 0x00ecf8a0, defined in system.cpp */
extern uint g_key_scancode;  /* 0x00ed07d0, defined in credit.c */
extern uint g_game_input_stat;  /* 0x00ed07d4, defined in credit.c */
extern int g_file_load_count;  /* 0x00ed07d8, defined in system.cpp */
extern int g_stage_number;  /* 0x00ed07e8, defined in result.c */
extern byte g_draw_fps;  /* 0x00ed07f0, defined in console.c */
extern Han *g_han;  /* 0x00ed07f4, defined in system.cpp */
extern int g_screenshot_index;  /* 0x00ed07fc, defined in system.cpp; save_screenshot_tga 0x404335: `cdq; idiv` by 1000 for pr_%03d.TGA, then inc and store */
extern char g_empty_string[4];  /* 0x00ed080c, defined in console.c */
/* console command history, 8 lines of 80 bytes: cmd_history prints the rows 0xed0b80 + n*0x50, n = 0..7 ("1: %s".."8: %s");
   console_add_history moves row n-1 to row n from 0xed0db0 down to 0xed0bd0 (strncpy 0x4e) and copies the new line to row 0. */
extern int g_console_argc;  /* 0x00ed0e04, defined in console.c */
extern char g_console_argv[8][80];  /* 0x00ed0e08, defined in console.c */
extern int g_font_texture;  /* 0x00ed2090, defined in font.c */
extern int g_big_font_textures[4];  /* 0x00ed20bc, defined in name_entry.c */
extern int g_ranking_frame;  /* 0x00ed30dc, defined in highscore.c */
extern int g_ranking_sub_frame;  /* 0x00ed30e8, defined in name_entry.c */
extern byte g_autoplay;  /* 0x00ed5094, defined in stage.c */
extern int g_lightmap_block;  /* 0x00ed5098, defined in play_draw.c */
extern uint g_draw_row;  /* 0x00ed509c, defined in play_draw.c */
extern PlayerState g_players[2];  /* 0x00ed50a0, defined in stage.c */
extern int g_stage_scene_frame;  /* 0x00ed52a4, defined in result.c */
extern byte g_testmode;  /* 0x00ed52a8, defined in stage.c */
extern float g_stage_score_judge[8];  /* 0x00ed52ac, defined in stage.c */
extern int g_beat_phase;  /* 0x00ed52cc, defined in play_draw.c */
extern int g_testmode_song_index;  /* 0x00ed52d0, defined in stage.c */
extern byte g_hit_effect_frame[10];  /* 0x00ed52e4, defined in play_judge.c */
extern byte g_panel_flash_frame[10];  /* 0x00ed52f0, defined in stage.c */
extern int g_lightmap_prev_block;  /* 0x00ed5300, defined in play_draw.c */
extern double g_lightmap_block_elapsed;  /* 0x00ed5308, defined in play_draw.c */
extern int g_gauge_factor_miss_delta;  /* 0x00ed5318, defined in stage.c */
extern int g_judge_windows[8];  /* 0x00ed531c, defined in play_draw.c */
extern int g_row_timer_base_00ed5340;  /* 0x00ed5340, defined in play_draw.c */
extern int g_gauge_factor_max;  /* 0x00ed5344, defined in stage.c */
extern uint g_lightmap_row;  /* 0x00ed5348, defined in play_draw.c */
extern int g_row_timers[20];  /* 0x00ed5350, defined in play_draw.c */
extern int g_draw_block;  /* 0x00ed53a0, defined in play_draw.c */
extern double g_block_start_offset[2];  /* 0x00ed53a8, defined in play_draw.c */
/* g_mode_flags, g_p2_mode_flags are signed int: check_step_codes_p1/p2 (0x413920, 0x413b60) only compile to the original
   bytes when the variable is signed (as uint both differ by 16 bytes); every other user is identical with either. */
extern int g_mode_flags;  /* 0x00ed53b8, defined in step_mode.c */
extern int g_p2_mode_flags;  /* 0x00ed53bc, defined in stage.c */
extern int g_gauge_factor_min;  /* 0x00ed53c0, defined in stage.c */
extern int g_testmode_mode_index;  /* 0x00ed53c4, defined in stage.c */
extern int g_media_tick_delta;  /* 0x00ed53c8, defined in stage.c */
extern byte g_hold_active[10];  /* 0x00ed53cc, defined in play_draw.c */
extern uint g_lightmap_scroll_row;  /* 0x00ed53d8, defined in play_draw.c */
extern uint g_lightmap_row_base;  /* 0x00ed53dc, defined in play_draw.c */
extern uint g_lightmap_scroll_row_prev;  /* 0x00ed53e0, defined in play_draw.c */
extern float g_lightmap_row_position;  /* 0x00ed53e4, defined in play_draw.c */
extern uint g_scroll_row;  /* 0x00ed53e8, defined in play_draw.c */
extern uint g_judge_row_base;  /* 0x00ed53ec, defined in play_draw.c */
extern uint g_scroll_row_prev;  /* 0x00ed53f0, defined in play_draw.c */
extern float g_draw_row_position;  /* 0x00ed53f4, defined in play_draw.c */
extern int g_song_list_count;  /* 0x00ed5418, defined in song_select.c */
/* 0x00ed541c is two objects, not char[20]: start_demo_play (0x416cc5, 0x416d00, 0x416d1b) only passes 0x00ed541c to
   sprintf ("%d -n -demo": at most 16 bytes for a short); 0x00ed542c is a dword of its own, zeroed in song_select_init
   (0x414012 mov [0xed542c],esi) and incremented once per frame in song_select_intro_frame (0x415512 mov eax,[..]; inc;
   0x415526 mov [..],eax). Nothing else reads it. */
extern StageSlot g_song_list[200];  /* 0x00ed5438, defined in song_select.c */
/* g_step_code_buffer9/5/6: per-player history of the last 9/5/6 pad codes. Rows of 9, 5 and 6 bytes indexed by player
   (0x4138c6 lea [eax+eax*8+0xed575c], 0x4138e6 lea [eax+eax*4+0xed582c], 0x413906-09 player*6+0xed5860); player 2's rows are
   read at 0xed5765, 0xed5831, 0xed5866 (check_step_codes_p2). push_step_code_bufferN shifts a row by one byte (rep movsb)
   and stores the new code in its last byte; check_step_codes_p1/p2 compare a row with g_step_codes_9 (repz cmpsb, 9),
   g_step_codes_5 (5) and g_step_code_reset (6). Element signedness is not shown by any instruction. */
extern int g_song_list_cursor[7];  /* 0x00ed57bc, defined in song_select.c */
extern SongModeList g_song_mode_lists[10];  /* 0x00ed5838, defined in song_select.c */
extern StageSlot g_stage_slots[450];  /* 0x00ed68a0, defined in song_select.c */
extern SongEntry g_song_table[150];  /* 0x00ed6fb0, defined in setup.c */
extern int g_song_count;  /* 0x00edabb0, defined in setup.c */
extern int g_stage_slot_count;  /* 0x00edabb4, defined in stage_cfg.c */
extern int g_select_channel;  /* 0x00edabbc, defined in song_select.c */
extern int g_wheel_scroll_direction;  /* 0x00edabc4, defined in song_select.c */
extern int g_setup_main_cursor;  /* 0x00edabd4, defined in setup.c */
extern int g_setup_cursor;  /* 0x00edabdc, defined in setup.c */
extern int g_setup_page;  /* 0x00edac30, defined in setup.c */
extern EepromImage g_eeprom_image;  /* 0x00edac78, defined in setup.c */
extern STXBlock g_stx_light_blocks[50][10];  /* 0x00edb490, defined in stx.c */  /* [block][sub-block]: strides 0x550 and 0x88 (free_step_data 0x419685/0x419692) */
extern STXBlock g_stx_blocks[50][10];  /* 0x00eec020, defined in stx.c */  /* [block][sub-block]: strides 0x550 and 0x88 (free_step_data 0x419637/0x419644) */
/* 0x40000 bytes up to the next global. tm_decode_png_from_res points the PNG row pointers into it (0x419d9d) and
   tm_load_texture passes it to glTexImage2D as the pixels (0x419956); bga_parse_legacy and bga_parse_bga2 also use it
   as the sink for the events past 300 of a layer (0x40359d, 0x40375f). */
extern byte g_tm_pixel_buffer[262144];  /* 0x00efeca8, defined in texture_manager.c */
extern PadSensorBits g_p1_sensor;  /* 0x00f3ee64, defined in io_arcade.c */
extern uint g_input_held;  /* 0x00f3ee68, defined in io_arcade.c */
extern PadSensorBits g_p2_sensor;  /* 0x00f3ee6c, defined in io_arcade.c */
extern IDirectSoundBuffer *g_wave_sound_buffers[35];  /* 0x00f3ee80, defined in dsound.c */
extern int g_window_width;  /* 0x00f3ef10, defined in gl_window.c */
extern int g_window_height;  /* 0x00f3ef14, defined in gl_window.c */
extern HDC g_main_hdc;  /* 0x00f3ef18, defined in gl_window.c */
/* decode_file reads up to this many bytes into the buffer (it is passed to ovr_fread); the next global is 0x3c0020 bytes on */
#define PIU_WORK_BUFFER_SIZE 0x3c001e
extern byte g_work_buffer[PIU_WORK_BUFFER_SIZE];  /* 0x00f3f7c0, defined in winmain.c */
/* One work area with two entry points. The code uses its start (g_scratch_buffer: decoded files, resource pack data,
   the decoded music file, which can be larger than 1 MiB) and the address 1 MiB into it (g_unpack_buffer: the step
   loader allows uncompress 0x200000 bytes there, 0x419277). Writes at the start run on into the second part. */
#define PIU_UNPACK_OFFSET 0x100000
extern MediaPlayer *g_media_player;  /* 0x012ff800, defined in music.cpp */
extern _OVERLAPPED g_ovr_overlapped;  /* 0x012ff874, defined in respack.c */
extern HINSTANCE g_main_hinstance;  /* 0x01314590, defined in winmain.c */
extern char g_window_title[260];  /* 0x01314598, defined in winmain.c */
extern HWND g_main_hwnd;  /* 0x0131469c, defined in winmain.c */
extern int g_kb_p1_step_pressed[10];  /* 0x013147ac, defined in winmain.c */
extern int g_kb_p2_step_pressed[10];  /* 0x013147d4, defined in winmain.c */

/* two entry points into the work buffer */
#define g_scratch_buffer (g_work_buffer)
#define g_unpack_buffer (g_work_buffer + PIU_UNPACK_OFFSET)

/* ---- Game functions ---- */

void static_init_unused_int30_00401010(void);
void static_init_unused_f4096_00401030(void);
void static_init_anim_textures_500(void);
int init_vsl_and_sgl_tables(void);
int sgl_free_materials_and_textures(void);
int vsl_get_blank_material_slot(void);
int vsl_load_material(int file);
void static_init_unused_int30_00401300(void);
void static_init_unused_f4096_00401320(void);
int vsl_find_material(char *name);
int vsl_apply_material(int id,int frame,uint flags,int force_blend_b,int additive_blend);
int vsl_get_material_color(int id,int frame,float *out_rgba);
int vsl_free_material(int id);
void static_init_materials_500(void);
int sgl_clear_material_table(void);
int sgl_find_material(char *name);
int sgl_get_blank_material_slot(void);
int sgl_create_material(SglMaterial *src);
void sgl_delete_material(int id);
int apply_material_gl_state(int id,int key,int force_blend_a,int force_blend_b,int additive_blend);
void static_init_unused_int30_00401930(void);
void static_init_unused_f4096_00401950(void);
int sgl_get_material_diffuse(int id,int key,float *out_rgba);
int sgl_find_material_lowercase(char *name);









void static_init_unused_int30_00401ec0(void);


void static_init_unused_f4096_00402010(void);
int anim_texture_load(AnimTexture *anim,char *color_files,char *alpha_files);
int anim_texture_free(AnimTexture *anim);
int anim_texture_bind_frame(AnimTexture *anim,int frame);
int sgl_registry_file_name(char *color_file,char *alpha_file);
void static_init_unused_int30_00402480(void);
int sgl_clear_texture_tables(void);
void sgl_delete_all_textures(void);
int sgl_mix_image(char *color_file,char *alpha_file);
int sgl_delete_one_texture(int id);
int sgl_bind_texture(int id);
int sgl_find_texture(char *color_file,char *alpha_file);
int sgl_load_image(int is_alpha,char *path);
int sgl_merge_alpha_image(void);
int sgl_get_blank_texture_slot(void);
uint sgl_create_gl_texture(void);
int sgl_load_bmp(int is_alpha,char *path);
void sgl_png_read_callback(png_structp png_ptr,png_bytep data,png_size_t length);  /* a libpng png_rw_ptr: passed to png_set_read_fn at 0x00402d39 */
int sgl_load_png(int is_alpha,char *path);



int split_whitespace_tokens(char **out_tokens,char *line);
int ex_fgets(char *buf,int max_len,int file);
int split_path_name_ext(char *path,char **out_name,char **out_ext);
void str_to_lower_inplace(char *s);
int init_stub_returns_1(void);
void static_init_unused_int30_00403210(void);
void static_init_unused_f4096_00403230(void);
int load_vsl_scene(char *path);
void draw_vsl_scene(int frame);
void unload_vsl_scene(void);
void static_init_unused_int30_004034c0(void);
void static_init_unused_f4096_004034e0(void);
int bga_parse_legacy(Bga *bga,char *name,int file);
int bga_parse_bga2(Bga *bga,char *name,int file);
int bga_load(Bga *bga,char *name);
void set_blend_mode(int mode);
int bga_layer_draw(BgaLayer *layer,int frame);
void bga_draw_frame(Bga *bga,int frame);
void bga_draw_layer_frame(Bga *bga,int frame,int layer);
void bga_set_color_alpha_scale(float rgb_scale,float alpha_scale);
void static_init_log_object(void);
void static_init_construct_log_object(void);
void static_init_register_log_object_dtor(void);
void static_dtor_log_object(void);
void load_piukey_config(void);
void apply_keyboard_game_input(int key);
void load_startup_resources(void);
void init_gl_state(void);
void save_screenshot_tga(void);
void attract_cycle_reset(void);
void attract_cycle_next(void);
void lockchip_startup_check(void);
void pump_set_dir(int advance);
void init_subsystems(void);
void shutdown_io_and_textures(void);
void draw_debug_status_line(char *fmt,...);
void draw_fps_overlay(void);
void static_init_unused_int30_00404b40(void);
void static_init_unused_f4096_00404b60(void);
void idle_frame_update(void);
void draw_credit_display(void);
void draw_small_number(int x,int y,int value);
void draw_small_digit(int x,int y,int digit);
void insert_coin(int source);
int get_credit_count(void);
int get_coin_units_or_free(void);
void consume_credit(void);
void timer_tick_240hz(void);
int get_uptime_ticks(void);
void set_media_tick(int tick);
int get_media_tick(void);
int get_scene_timer_ticks(void);
void reset_scene_timer(void);
void insert_highscore(uint score,char *name);
void set_highscore_entry(int rank,uint score,char *name);
void cmd_highscore(void);
void cmd_testmode(void);
void cmd_drawfps(void);
void cmd_credit(void);
void cmd_help(void);
void cmd_autoplay(void);
void cmd_history(void);
void cmd_set(void);
void console_add_history(char *line);
void console_execute_command(char *line);
void console_printf(char *fmt,...);
void console_draw_line(int line);
void console_draw(void);
void console_toggle(void);
byte console_is_open(void);
void console_history_older(void);
void console_history_newer(void);
void console_handle_key(int ch,int scancode);
void console_init_insert_mode(void);



void log_printf_noop(void *first,...);
void load_bga00_and_font(void);
void font_tga_draw_glyph(int x,int y,int ch);
int font_printf_8px(int x,int y,char *fmt,...);
void draw_line(float x1,float y1,float x2,float y2);
void draw_solid_rect(float x1,float y1,float x2,float y2);
void draw_screen_test_grid(void);
int gl_has_extension(char *name);







void draw_text_printf(Han *han,float x,float y,char *fmt,...);
int big_font_char_index(int ch);
int big_font_glyph_row_px(int index);
int big_font_glyph_col_px(int index);
void big_font_draw_glyph(float x,float y,int ch);
void big_font_draw_glyph_centered(float x,float y,int ch);
int big_font_printf_24px(float x,float y,char *fmt,...);
int big_font_printf_20px(float x,float y,char *fmt,...);
int find_highscore_rank(uint score);
void name_entry_init(void);
int wrap_name_charset_index(int index);
void name_entry_draw_wheel_char(float x,float y,char ch,float angle,float scale,float alpha);
void name_entry_intro_frame(void);
void draw_two_digit_number_font4(int x,int y,int value);
void draw_digit_font4(int x,int y,int digit);
void name_entry_draw_wheel(int direction,int frame);
float lerp(float a,float b,float t);
void name_entry_input_frame(void);
void name_entry_end(void);
void highscore_screen_init(void);
void highscore_screen_fadein_frame(void);
void highscore_screen_scroll_frame(void);
void highscore_screen_end(void);
void play_attract_light_pattern(uint step);
void warning_screen_init(void);
void warning_screen_frame(void);
void warning_screen_end(void);
void attract_bga81_init(void);
void attract_bga81_frame(void);
void attract_bga81_end(void);
void start_screen_init(void);
void start_screen_frame(void);
void static_init_unused_int30_00409390(void);
void static_init_unused_f4096_004093b0(void);
void start_screen_end(void);
void help_screen_init(void);
void help_screen_frame(void);
void help_screen_end(void);
void draw_icon_frame_at(int x,int y,int icon);
void draw_mode_and_stage_icons(void);
void draw_textured_quad_44x45(int cell);
void combo_draw(int combo);
void draw_number_digits(int x,int y,int value,int digits);
void draw_digit_font_tga(int x,int y,int digit);
void draw_number_rolling(int x,int y,int value,int digits,int frame);
void static_init_unused_int30_00409f70(void);
void static_init_unused_f4096_00409f90(void);
void draw_hit_effects(int column_base);
void draw_panel_press_flash(int column_base);
void draw_zone_sprites_with_beat_glow(int column_base,int beat_phase,int is_double);
void draw_zone_p1(void);
void draw_zone_p2(void);
void draw_zone_double(void);
void play_lightmap(void);
void draw_and_advance_step_rows(int column_base);
void draw_step_rows_p1(void);
void draw_step_rows_p2(void);
void draw_step_rows_double(void);
void draw_judgment_and_combo(int player);
void draw_judgments_all_players(void);
void autoplay_press_due_notes(int player);
void judge_player_steps(int player);
void cmd_mode(void);
void swap_bytes(byte *a,byte *b);
void clear_outer_columns_for_half_double(void);
void apply_mode_sync(void);
int get_long_note_code(int block,int sub_block,int row,int column);
int count_long_notes_in_range(int block,int sub_block,int row,int first_column,int last_column);
void shuffle_columns_range(int first_column,int last_column);
void apply_mode_random(void);
void apply_mode_mirror(void);
void start_stage(void);
void lockchip_stage_check(void);
void testmode_run_next_song(void);
void end_stage(void);
void update_p1_block_speed(void);
void update_p2_block_speed(void);
void draw_combo_digit_quad(int digit);
void draw_combo_compare_quad(int kind);
void max_combo_draw(int combo);
void play_stage_frame(void);
void draw_gauge_bar(int player);
void stage_outro_to_result_frame(void);
void stage_outro_to_end_frame(void);
void stage_break_screen_frame(void);
void game_end_screen_frame(void);
void result_screen_init(void);
void result_screen_frame(void);
void draw_number_rolling_p1(int x,int y,int value,int digits,int frame);
void result_screen_end(void);
void next_stage_transition_frame(void);
void stage_cfg_parse_slot(void);
void stage_cfg_parse_song(void);
void stage_cfg_parse_mode(void);
int load_stage_cfg(char *path);
int channel6_list_for_stage(void);
void song_select_handle_late_join(void);
void draw_difficulty_icons(int x,int y,int count);
void clear_step_code_buffer9(int player);
void clear_step_code_buffer5(int player);
void clear_step_code_buffer6(int player);
void check_step_codes_p1(void);
void static_init_unused_int30_00413b30(void);
void static_init_unused_f4096_00413b50(void);
void check_step_codes_p2(void);
void push_step_code_buffer9(int player,byte code);
void push_step_code_buffer5(int player,byte code);
void push_step_code_buffer6(int player,byte code);
void song_select_feed_step_codes(void);
void song_select_init(void);
void song_select_draw_banner_intro(int frame);
void song_select_draw_banner_carousel(int direction,float progress);
void song_select_intro_frame(void);
void song_select_frame(void);
void song_select_confirm(void);
void enable_all_song_slots(void);
void build_song_list_for_mode(void);
void load_song_banner_textures(void);
int wrap_song_list_index(int index);
void draw_banner_half(int half);
void draw_song_banner(int song_id);
void start_demo_play(int index);
void show_fullscreen_rgb_640x480(byte *rgb);
void show_title_card(char *name);
int decode_png_from_memory(byte *dest,void *src,int *width,int *height,int *bits_per_pixel);
void png_read_from_memory_callback(void *png_ptr,byte *data,uint length);
void sort_songs_by_play_count(void);
void draw_screen_test_gradient_bars(void);
void draw_screen_test_color_hexagon(void);
void enter_setup_menu(void);
void exit_setup_menu(void);
void exit_setup_menu_wrapper(void);  /* 0x00419040: a single jmp to exit_setup_menu */
void setup_menu_frame(void);
void set_default_game_options(void);
void static_init_unused_int30_00417480(void);
void static_init_unused_f4096_004174a0(void);
void set_default_coin_options(void);
void set_default_highscores(void);
void reset_eeprom_options(void);
int load_eeprom_options(void);
void save_eeprom_options(void);
void draw_setup_button_help(void);
void setup_main_menu(void);
void draw_io_test_sensors(void);
void draw_pad_sensor_groups(int x,int y,uint *sensor_bits);
void draw_rect_xywh(int x,int y,int w,int h);
void draw_sensor_group_bars(int x,int y,int sensor_bits);
void setup_io_test_menu(void);
void setup_eeprom_test(void);
void setup_screen_test(void);
void setup_game_option_menu(void);
void setup_coin_option_menu(void);
void setup_sound_test(void);
void setup_clear_bookkeeping(void);
void setup_bookkeeping_menu(void);
void setup_statistics_menu(void);
int read_stx_header(char *path,void *header);
int load_step_by_name(char *name,int chart);
int load_stx_step_file(char *path,int chart);
void free_step_data(void);
int tm_init(void);
int tm_shutdown(void);
void tm_set_load_tag(int tag);
int tm_load_texture(char *name);
int tm_find_texture(char *name);
int tm_get_blank_slot(void);
int tm_free_all_textures(void);
int tm_free_textures_by_tag(int tag);
int tm_bind_texture(int texture);
int tm_set_wrap_mode(int gl_wrap);
int tm_get_texture_info(int texture,int *width,int *height,int *bits_per_pixel,char *name);
int tm_decode_png_from_res(char *name,TextureSlot *slot);
void png_read_from_res_callback(void *png_ptr,byte *data,uint length);
void sp_draw_sprite(Sprite *sprite,float progress);
void draw_frame_quad_stretched(SpriteFrame *frame,int y_bottom,int y_top);
void draw_textured_frame_quad(SpriteFrame *frame);
void sp_draw_frame(SpriteFrame *frame);
int sp_load_sprite(Sprite *sprite,char *path);
int sp_load_targa(Sprite *sprite,char *path);
int sp_load_spr(Sprite *sprite,char *path);
void spr_parse_frame_line(Sprite *sprite);
void spr_parse_type_line(Sprite *sprite);
void spr_parse_num_line(Sprite *sprite);
int sp_load_sp2(Sprite *sprite,char *path);
void sp2_parse_frame_line(Sprite *sprite);
void replace_extension(char *path,char *ext);
int copy_path_basename(char *dest,char *path);
int get_build_number(void);
char * get_version_string(void);
void scan_step_sensors(void);
void light_all(int on);
void light_neon(int on);
void light_halogen(int on,ushort mask);
void light_p1_ccfl(int on,ushort mask);
void light_p2_ccfl(int on,ushort mask);
int poll_coin1_switch(void);
int poll_coin2_switch(void);
void set_coin_counter2(int on);
void update_game_input(void);
void flash_lights_at_startup(void);
void io_arcade_uninitialize(void);
void release_direct_sound(void);
int init_direct_sound(HWND hwnd);
IDirectSoundBuffer * create_sound_buffer_from_wave(IDirectSound *direct_sound,char *name);
int load_wave_resource_or_file(HMODULE module,char *name,WAVEFORMATEX **format,byte **data,uint *size);
int fill_sound_buffer(IDirectSoundBuffer *sound_buffer,byte *data,uint size);
int parse_wave_riff(void *riff,WAVEFORMATEX **format,byte **data,uint *size);  /* stores the address of the "fmt " chunk body in *format and of the "data" chunk body in *data; the caller (0x0041bd20) passes &DSBUFFERDESC.lpwfxFormat */
void eeprom_write_word(ushort value,int address);
void eeprom_select(void);
void eeprom_deselect(void);
void eeprom_send_opcode(byte opcode);
void eeprom_clock_high(void);
void eeprom_clock_low(void);
void eeprom_data_in_high(void);
void eeprom_data_in_low(void);
void eeprom_lines_low(void);
void eeprom_send_address(int address);
void eeprom_shift_out_word(uint value);
void eeprom_end_command(void);
ushort eeprom_read_word(int address);
ushort eeprom_shift_in_word(void);
void eeprom_end_read(void);
int eeprom_write_block(ushort *data,int size_bytes);
void eeprom_write_enable(void);
void eeprom_write_disable(void);
int eeprom_read_block(ushort *data,int size_bytes);
void create_main_window_640x480(void);
void resize_gl_viewport(int width,int height);
int set_fullscreen_display_mode(DWORD width,DWORD height,DWORD bits_per_pixel);
void kill_gl_window(void);
int init_gl_window(char *title,int width,int height,DWORD bits_per_pixel,int window_mode);
int install_giveio_driver(void);
int start_giveio_service(void);
int open_giveio_device(void);
void port_out_byte(ushort port,byte value);
ushort port_in_word(ushort port);
void port_out_word(ushort port,ushort value);
void lockchip_reset(void);
void lockchip_begin(void);
void lockchip_end(void);
void lockchip_data_high(void);
void lockchip_data_low(void);
void lockchip_clock_high(void);
void lockchip_clock_low(void);
void lockchip_dec_chunk(byte len,byte *src,byte *dest);
int lockchip_self_test(void);









byte inv_bits(byte value);
int lockchip_decrypt_buffer(int file_offset,byte *data,int size);
int decode_file(char *path,byte *dest);
int create_media_player(void);
int open_music_via_temp_file(char *path);
int music_play(void);
int music_stop(void);
int sync_media_tick_from_position(void);
int open_audio_aud(int number);
int open_audio_d_aud(int number);
int music_poll_complete(void);
uint piu_adler32(uint adler,byte *data,int size);
uint adler32_buffer(void *data,int size);
void res_descramble_directory(byte *data,int size);
byte res_decrypt_entry(byte *data,int size,byte *key16);
void ovr_init(void);
void res_unload(int pack);
HANDLE ovr_fopen(char *path);
DWORD ovr_fread(void *buf,DWORD size,HANDLE file);
void ovr_fclose(HANDLE file);
int res_load(char *path);
int res_fopen(char *name,int pack);
int res_alloc_handle(void);
void res_fclose(int handle);
void res_free_handle(int handle);
int res_fgets(char *buf,int max,int handle);
int res_fread(void *buf,int size,int count,int handle);
void init_ex_file(void);
int ex_file_open(char *path);
int ex_fopen(char *name,char *mode);
DWORD ex_fread(void *buf,int size,int count,int handle);
void ex_fclose(int handle);
int ex_feof(int handle);
void ex_file_close(void);
LRESULT __stdcall main_window_proc(HWND hwnd,uint msg,uint wparam,int lparam);
void __stdcall mm_timer_callback_1ms(uint timer_id,uint msg,DWORD user,DWORD reserved1,DWORD reserved2);
int __stdcall WinMain(HINSTANCE instance,HINSTANCE prev_instance,char *cmd_line,int show_cmd);

#ifdef __cplusplus
}
#endif

#endif /* PIU32_H */
