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

/* BSS globals (0x00449000-0x01315ec8 in PIU32.EXE) live in one zeroed block at their
   original offsets, so code that relies on the original layout (clears that
   span neighbors, one-past-the-end bounds) behaves as it did. Each name is a
   macro for an lvalue of its type; the block is defined in piu32_globals.c. */
extern byte g_piu_bss[];   /* PIU_BSS_SIZE bytes, see the BSS layout below */

extern char g_str_error__sgl_Load_BMP___Can_t_find[39];  /* 0x0043a0a0 .data string */
extern char g_str_rb[3];  /* 0x0043a0c8 .data char[3] */
extern char g_str_error__sgl_CreateMaterial___Can__0043a0cc[52];  /* 0x0043a0cc .data string */
extern char g_str_error__sgl_CreateMaterial___Can__0043a100[72];  /* 0x0043a100 .data string */
extern char g_str_error___sgl_RegistryFileName_____0043a148[47];  /* 0x0043a148 .data string */
extern char g_str_error___sgl_RegistryFileName___C_0043a178[48];  /* 0x0043a178 .data string */
extern char g_str_error___sgl_RegistryFileName_____0043a1a8[51];  /* 0x0043a1a8 .data string */
extern char g_str_error___sgl_RegistryFileName___C_0043a1dc[47];  /* 0x0043a1dc .data string */
extern char g_str_rt[3];  /* 0x0043a20c .data char[3] */
extern char g_str__ifl[5];  /* 0x0043a210 .data char[5] */
extern char g_str_error___sgl_MixImage___Maybe__s_a[69];  /* 0x0043a218 .data string */
extern char g_str_error___sgl_DeleteOneTexture___I[53];  /* 0x0043a260 .data string */
extern char g_str_error___sgl_BindTexture___Invali[48];  /* 0x0043a298 .data string */
extern char g_str_error___sgl_Load_Image_____s__is[53];  /* 0x0043a2c8 .data string */
extern char g_str__png[5];  /* 0x0043a300 .data char[5] */
extern char g_str_bmp[5];  /* 0x0043a308 .data char[5] */
extern char g_str_error___sgl_GetBlankTextureSlot__[77];  /* 0x0043a310 .data string */
extern char g_str_error__sgl_Load_PNG___file_read_e[40];  /* 0x0043a360 .data string */
extern char g_str_error__sgl_Load_PNG___invalid_fi[46];  /* 0x0043a388 .data string */
extern char g_str_error__sgl_Load_PNG___invalid_co[47];  /* 0x0043a3b8 .data string */
extern char g_str_error__sgl_Load_PNG___png_create_0043a3e8[75];  /* 0x0043a3e8 .data string */
extern char g_str_error__sgl_Load_PNG___png_create_0043a438[75];  /* 0x0043a438 .data string */
extern char g_str_1_2_5[6];  /* 0x0043a484 .data string */
extern char g_str_error__sgl_Load_PNG___can_t_find[44];  /* 0x0043a48c .data string */
extern char g_str_error___Can_t_Load__s_[26];  /* 0x0043a4c8 .data string */
extern char g_str_error___Can_t_find__s_[25];  /* 0x0043a4e4 .data string */
extern float g_bga_color_scale;  /* 0x0043a500 .data float */
extern float g_bga_alpha_scale;  /* 0x0043a504 .data float */
extern char g_str_Warning___pic___d______d__event_o[45];  /* 0x0043a508 .data char[45] */
extern char g_str_Error_in_BGA___PIC__d_[24];  /* 0x0043a538 .data string */
extern char g_str_Now_Loading__s___OK[20];  /* 0x0043a550 .data string */
extern char g_str_Load___s____[15];  /* 0x0043a564 .data string */
extern char g_str_Now_Loading__s___[18];  /* 0x0043a574 .data string */
extern char g_str__BGA[5];  /* 0x0043a588 .data char[5] */
extern char g_str_fail____s[11];  /* 0x0043a590 .data string */
extern int g_scene_state;  /* 0x0043a59c .data int */
extern char *g_dir_suffixes[2];  /* 0x0043a5a0 .data char *[2] */
extern char *g_unreferenced_string_ptrs[3];  /* 0x0043a5a8 .data char *[3] */
extern char g_str_colon_space[3];  /* 0x0043a5b4 .data char[3] */
extern char g_str__02x__02x__02x__02x__02x__02x__0[46];  /* 0x0043a5e4 .data string */
extern char g_str____OK[7];  /* 0x0043a614 .data string */
extern char g_str____FALSE[10];  /* 0x0043a61c .data string */
extern char g_str_piukey_cfg[11];  /* 0x0043a628 .data string */
extern char g_str_KEYInitialize___LOADING_PIUKEY_C[36];  /* 0x0043a634 .data string */
extern char g_str_BT_MC02_SPR[12];  /* 0x0043a658 .data string */
extern char g_str_BT_MC01_SPR[12];  /* 0x0043a664 .data string */
extern char g_str_HD05_SPR[9];  /* 0x0043a670 .data string */
extern char g_str_HD03_SPR[9];  /* 0x0043a67c .data string */
extern char g_str_HD02_SPR[9];  /* 0x0043a688 .data string */
extern char g_str_HD01_SPR[9];  /* 0x0043a694 .data string */
extern char g_str_m05_spr[8];  /* 0x0043a6a0 .data string */
extern char g_str_m04_spr[8];  /* 0x0043a6a8 .data string */
extern char g_str_m03_spr[8];  /* 0x0043a6b0 .data string */
extern char g_str_m02_spr[8];  /* 0x0043a6b8 .data string */
extern char g_str_m01_spr[8];  /* 0x0043a6c0 .data string */
extern char g_str_w05_spr[8];  /* 0x0043a6c8 .data string */
extern char g_str_05_spr[7];  /* 0x0043a6d0 .data string */
extern char g_str_w04_spr[8];  /* 0x0043a6d8 .data string */
extern char g_str_w03_spr[8];  /* 0x0043a6e0 .data string */
extern char g_str_04_spr[7];  /* 0x0043a6e8 .data string */
extern char g_str_03_spr[7];  /* 0x0043a6f0 .data string */
extern char g_str_w02_spr[8];  /* 0x0043a6f8 .data string */
extern char g_str_w01_spr[8];  /* 0x0043a700 .data string */
extern char g_str_02_spr[7];  /* 0x0043a708 .data string */
extern char g_str_01_spr[7];  /* 0x0043a710 .data string */
extern char g_str_arrowf_spr[11];  /* 0x0043a718 .data string */
extern char g_str_arrowETC_sp2[13];  /* 0x0043a724 .data string */
extern char g_str_arrow545_sp2[13];  /* 0x0043a734 .data string */
extern char g_str_arrow544_sp2[13];  /* 0x0043a744 .data string */
extern char g_str_arrow543_sp2[13];  /* 0x0043a754 .data string */
extern char g_str_arrow542_sp2[13];  /* 0x0043a764 .data string */
extern char g_str_arrow541_sp2[13];  /* 0x0043a774 .data string */
extern char g_str_dec00_tga[10];  /* 0x0043a784 .data string */
extern char g_str_font_tga[9];  /* 0x0043a790 .data string */
extern char g_str_BGA_00_DAT[11];  /* 0x0043a79c .data string */
extern char g_str_wb[3];  /* 0x0043a7a8 .data char[3] */
extern char g_str___cap_pr__03d_TGA[18];  /* 0x0043a7ac .data string */
extern char g_str_STAGE_CFG[10];  /* 0x0043a7d0 .data string */
extern char g_str_LOAD_ERR_TIMEOUT___d__d__d[27];  /* 0x0043a7dc .data string */
extern char g_str_FPS___3_1f[11];  /* 0x0043a7f8 .data string */
extern char g_str_PLTIME___02d_c_02d_c_02d[25];  /* 0x0043a804 .data string */
extern char g_str_UPTIME___02d_c_02d_c_02d[25];  /* 0x0043a820 .data string */
extern char g_str_delims_space_lf[3];  /* 0x0043a840 .data char[3] */
extern ConsoleCommand g_console_commands[16];  /* 0x0043a848 .data ConsoleCommand[16] */
extern char g_str__testmode2[11];  /* 0x0043a8d4 .data string */
extern char g_str__h[3];  /* 0x0043a930 .data char[3] */
extern char g_str__play[6];  /* 0x0043a940 .data string */
extern char g_str__02d___08d__c_c_c_c__02d___08d__[80];  /* 0x0043a950 .data string */
extern char g_str___H_I_G_H_S_C_O_R_E[20];  /* 0x0043a9a0 .data string */
extern char g_str_add[4];  /* 0x0043a9b4 .data char[4] */
extern char g_str_Developed_by_AM2[23];  /* 0x0043a9b8 .data string */
extern char g_str__c__1999_2003_Andamiro_Entertain[39];  /* 0x0043a9d0 .data string */
extern char g_str___PUMP_IT_UP___THE_PREMIERE_3[30];  /* 0x0043a9f8 .data string */
extern char g_str__highscore__add__n__dv__hd__d__s[67];  /* 0x0043aa18 .data string */
extern char g_str___mode____n___h___d___hd___dv___[52];  /* 0x0043aa5c .data string */
extern char g_str__testmode___toggle_testmode___tr[75];  /* 0x0043aa90 .data string */
extern char g_str__drawfps___toggle_fps_draw___inc[54];  /* 0x0043aadc .data string */
extern char g_str__help___to_get_help[21];  /* 0x0043ab14 .data string */
extern char g_str__credit___Andamiro_R_D2_Team[30];  /* 0x0043ab2c .data string */
extern char g_str__history___to_get_history[27];  /* 0x0043ab4c .data string */
extern char g_str__autoplay___Automatic_step_push[33];  /* 0x0043ab68 .data string */
extern char g_str__play_step_mode__n___h___d___c___[69];  /* 0x0043ab90 .data string */
extern char g_str_Command_List__[15];  /* 0x0043abd8 .data string */
extern char g_str_8___s[6];  /* 0x0043abe8 .data string */
extern char g_str_7___s[6];  /* 0x0043abf0 .data string */
extern char g_str_6___s[6];  /* 0x0043abf8 .data string */
extern char g_str_5___s[6];  /* 0x0043ac00 .data string */
extern char g_str_4___s[6];  /* 0x0043ac08 .data string */
extern char g_str_3___s[6];  /* 0x0043ac10 .data string */
extern char g_str_2___s[6];  /* 0x0043ac18 .data string */
extern char g_str_1___s[6];  /* 0x0043ac20 .data string */
extern char g_str_s2[3];  /* 0x0043ac28 .data char[3] */
extern char g_str_s1[3];  /* 0x0043ac2c .data char[3] */
extern char g_str_CurState___s1____d__s2____d[28];  /* 0x0043ac30 .data string */
extern char g_str_s2____2p_s_HighSpeed[40];  /* 0x0043ac4c .data char[40] */
extern char g_str_Variable___s1____1p_s_HighSpeed[40];  /* 0x0043ac74 .data char[40] */
extern char g_str_Usage____set_variable_value[28];  /* 0x0043ac9c .data string */
extern char g_str___Setting_System_Variable[26];  /* 0x0043acb8 .data string */
extern char g_str_CMD____s[10];  /* 0x0043acd4 .data string */
extern char g_str_close_bracket[2];  /* 0x0043ace0 .data char[2] */
extern char g_str_bga_00_dat[11];  /* 0x0043ace4 .data string */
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
extern char g_str_AUDIO_085_AUD[14];  /* 0x0043fdfc .data string */
extern char g_str_AL_FRAME_SPR[13];  /* 0x0043fe0c .data string */
extern char g_str_FONT4_TGA[10];  /* 0x0043fe1c .data string */
extern char g_str_FONT3_TGA[10];  /* 0x0043fe28 .data string */
extern char g_str_FONT2_TGA[10];  /* 0x0043fe34 .data string */
extern char g_str_FONT1_TGA[10];  /* 0x0043fe40 .data string */
extern char g_str_BGA_085_DAT[12];  /* 0x0043fe4c .data string */
extern char g_str__07d[5];  /* 0x0043fe58 .data char[5] */
extern char g_str__c_c_c_c[9];  /* 0x0043fe60 .data string */
extern char g_str__02d[5];  /* 0x0043fe6c .data char[5] */
extern char g_str_BGA_084_DAT[12];  /* 0x0043fe74 .data string */
extern char g_str__08d[5];  /* 0x0043fe80 .data char[5] */
extern char g_str__2d[5];  /* 0x0043fe88 .data char[5] */
extern uint g_attract_light_patterns[8];  /* 0x0043fe90 .data uint[8] */
extern int g_start_screen_frame_base[16];  /* 0x0043feb0 .data int[16] */
extern char g_str_BGA_R_WARN_DAT[15];  /* 0x0043fef0 .data string */
extern char g_str_BGA_81_DAT[11];  /* 0x0043ff00 .data string */
extern char g_str_bga_82_dat[11];  /* 0x0043ff0c .data string */
extern char g_str__s[3];  /* 0x0043ff18 .data char[3] */
extern char g_str_BGA_03_DAT[11];  /* 0x0043ff1c .data string */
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
extern char g_str_mirror[7];  /* 0x00440140 .data string */
extern char g_str_random[7];  /* 0x00440148 .data string */
extern char g_str_sync[5];  /* 0x00440150 .data char[5] */
extern char g_str_nonstep[8];  /* 0x00440158 .data string */
extern char g_str_mode____nonstep__sync__random__m[45];  /* 0x00440160 .data string */
extern char g_str__mode_step_mode[16];  /* 0x00440190 .data string */
extern char g_str__s___OK[8];  /* 0x004401a0 .data string */
extern char g_str__s___[6];  /* 0x004401a8 .data string */
extern char g_str_AUDIO__s_AUD[13];  /* 0x004401b0 .data string */
extern char g_str_BGA__s_DAT___OK[16];  /* 0x004401c0 .data string */
extern char g_str_main_vsl[9];  /* 0x004401d0 .data string */
extern char g_str_BGA__s_DAT[11];  /* 0x004401dc .data string */
extern char g_str_Now_Loading__s____OK[21];  /* 0x004401e8 .data string */
extern char g_str__demo2[7];  /* 0x00440200 .data string */
extern char g_str__demo[6];  /* 0x00440208 .data string */
extern char g_str__nm[4];  /* 0x00440210 .data char[4] */
extern char g_str__hd[4];  /* 0x00440214 .data char[4] */
extern char g_str__d[3];  /* 0x00440218 .data char[3] */
extern char g_str__dv[4];  /* 0x0044021c .data char[4] */
extern char g_str__c[3];  /* 0x00440220 .data char[3] */
extern char g_str__n[3];  /* 0x00440224 .data char[3] */
extern char g_str_T_s[4];  /* 0x00440228 .data char[4] */
extern char g_str__s_step_mode__n___h___d___c___hd[55];  /* 0x0044022c .data string */
extern char g_str__d___d__in__d_mode__Loop____d[30];  /* 0x00440264 .data string */
extern char g_str__testmode2__d__s[17];  /* 0x00440284 .data string */
extern char g_str_BGA_083_DAT[12];  /* 0x00440298 .data string */
extern char g_str_BGA_84_DAT[11];  /* 0x004402a4 .data string */
extern char g_str_AUDIO_83_AUD[13];  /* 0x004402b0 .data string */
extern char g_str_BGA_83_DAT[11];  /* 0x004402c0 .data string */
extern char g_str_BGA_LT03_DAT[13];  /* 0x004402cc .data string */
extern char g_str_BGA_LT01_DAT[13];  /* 0x004402dc .data string */
extern byte g_step_codes_9[45];  /* 0x004402f0 .data byte[45] */
extern byte g_step_codes_5[10];  /* 0x00440320 .data byte[10] */
extern byte g_step_code_reset[6];  /* 0x0044032c .data byte[6] */
extern char g_str_delims_space_lf_cr_tab[5];  /* 0x00440334 .data char[5] */
extern int g_song_list_mode;  /* 0x0044033c .data int */
extern int g_prev_select_channel;  /* 0x00440340 .data int */
extern char *g_stage_cfg_delimiters;  /* 0x00440344 .data char * */
extern int g_song_select_layer_frame_base[8];  /* 0x004403bc .data int[8] */
extern SongBanner g_song_banners[45];  /* 0x004403e0 .data SongBanner[45] */
extern byte g_title_card_color[4];  /* 0x004406b0 .data byte[4] */
extern char g_str_MODE[5];  /* 0x004408d4 .data char[5] */
extern char g_str_T[2];  /* 0x004408dc .data char[2] */
extern char g_str_S[2];  /* 0x004408e0 .data char[2] */
extern char g_str_8_9_TGA[8];  /* 0x004408e4 .data string */
extern char g_str_4_7_TGA[8];  /* 0x004408ec .data string */
extern char g_str_0_3_TGA[8];  /* 0x004408f4 .data string */
extern char g_str_diffnigh_spr[13];  /* 0x004408fc .data string */
extern char g_str_difflcul_spr[13];  /* 0x0044090c .data string */
extern char g_str_BGA_099_DAT[12];  /* 0x0044091c .data string */
extern char g_str_T_03d[6];  /* 0x00440928 .data string */
extern char g_str_run__d__n[10];  /* 0x00440930 .data string */
extern char g_str_run__d__c[10];  /* 0x0044093c .data string */
extern char g_str_run__d__h[10];  /* 0x00440948 .data string */
extern char g_str_run__d__dv[11];  /* 0x00440954 .data string */
extern char g_str_run__d__hd[11];  /* 0x00440960 .data string */
extern char g_str_run__d__d[10];  /* 0x0044096c .data string */
extern char g_str_run__d__nm[11];  /* 0x00440978 .data string */
extern char g_str_BGA_90_DAT[11];  /* 0x00440984 .data string */
extern char g_str_run__s__d[10];  /* 0x00440990 .data string */
extern char g_str__d__n__demo[12];  /* 0x0044099c .data string */
extern char g_str__d__h__demo[12];  /* 0x004409a8 .data string */
extern char g_str_TITLE__s_PNZ[13];  /* 0x004409b4 .data string */
extern float g_screen_test_colors[24];  /* 0x004409c8 .data float[24] */
extern int g_sound_test_wave;  /* 0x00440a28 .data int */
extern int g_sound_test_song;  /* 0x00440a2c .data int */
extern char g_str_ABCDEFGHIJKLMNOPQRSTUVWXYZ012345[40];  /* 0x00440a30 .data string */
extern int g_eeprom_test_passed;  /* 0x00440a58 .data int */
extern char *g_sound_test_menu_text[6];  /* 0x00440a5c .data char *[6] */
extern char *g_clear_bookkeeping_text[4];  /* 0x00440a74 .data char *[4] */
extern char *g_bookkeeping_menu_text[4];  /* 0x00440a84 .data char *[4] */
extern char g_str_EXIT[5];  /* 0x00440ab8 .data char[5] */
extern char g_str_KR_EXIT[7];  /* 0x00440ac0 .data char[7] */
extern char g_str_highscore_name_smiley[5];  /* 0x00440af0 .data char[5] */
extern char g_str_KURA[5];  /* 0x00440af8 .data char[5] */
extern char g_str_SMEP[5];  /* 0x00440b00 .data char[5] */
extern char g_str_MOON[5];  /* 0x00440b08 .data char[5] */
extern char g_str_YAPP[5];  /* 0x00440b10 .data char[5] */
extern char g_str_KANN[5];  /* 0x00440b18 .data char[5] */
extern char g_str_CATY[5];  /* 0x00440b20 .data char[5] */
extern char g_str_PIAH[5];  /* 0x00440b28 .data char[5] */
extern char g_str_SS[5];  /* 0x00440b30 .data char[5] */
extern char g_str_RANG[5];  /* 0x00440b38 .data char[5] */
extern char g_str_HWAO[5];  /* 0x00440b40 .data char[5] */
extern char g_str_HALO[5];  /* 0x00440b48 .data char[5] */
extern char g_str_GUN[5];  /* 0x00440b50 .data char[5] */
extern char g_str_BAE[5];  /* 0x00440b58 .data char[5] */
extern char g_str_HOON[5];  /* 0x00440b60 .data char[5] */
extern char g_str_SUN[5];  /* 0x00440b68 .data char[5] */
extern char g_str_NEXT[5];  /* 0x00440b70 .data char[5] */
extern char g_str_BOSS[5];  /* 0x00440b78 .data char[5] */
extern char g_str_MIRO[5];  /* 0x00440b80 .data char[5] */
extern char g_str_ANDA[5];  /* 0x00440b88 .data char[5] */
extern char g_str_Warning___EEPROM_chksum_err[28];  /* 0x00440b90 .data string */
extern char g_str_Warning___ident_mismatch[25];  /* 0x00440bac .data string */
extern char g_str_sizeof_struct_option_____d[28];  /* 0x00440bc8 .data string */
extern char g_str_EXIT___SERVICE_BUTTON_00440be4[27];  /* 0x00440be4 .data string */
extern char g_str_MOVE_PAGE___TEST_BUTTON[27];  /* 0x00440c00 .data string */
extern char g_str_EXIT___SERVICE_BUTTON_00440c1c[24];  /* 0x00440c1c .data string */
extern char g_str_SELECT___SERVICE_BUTTON[24];  /* 0x00440c34 .data string */
extern char g_str_MOVE___TEST_BUTTON[24];  /* 0x00440c4c .data string */
extern char g_str_1999_2003_ANDAMIRO_CO___LTD_[29];  /* 0x00440c64 .data string */
extern char g_str_PUMP_IT_UP__PREX_3____d_[25];  /* 0x00440c84 .data string */
extern char g_str_Lock_OK____d_Err____d[22];  /* 0x00440ca0 .data string */
extern char g_str_SETUP_MENU[11];  /* 0x00440cb8 .data string */
extern char g_str_KR_SETUP_MENU[10];  /* 0x00440cc4 .data char[10] */
extern char g_str_STATISTICS[11];  /* 0x00440cd0 .data string */
extern char g_str_KR_STATISTICS[10];  /* 0x00440cdc .data char[10] */
extern char g_str_BOOKEEPING[11];  /* 0x00440ce8 .data string */
extern char g_str_KR_BOOKEEPING[10];  /* 0x00440cf4 .data char[10] */
extern char g_str_SOUND_TEST[11];  /* 0x00440d00 .data string */
extern char g_str_KR_SOUND_TEST[14];  /* 0x00440d0c .data char[14] */
extern char g_str_COIN_OPTION[12];  /* 0x00440d1c .data string */
extern char g_str_KR_COIN_OPTION[10];  /* 0x00440d28 .data char[10] */
extern char g_str_GAME_OPTION[12];  /* 0x00440d34 .data string */
extern char g_str_KR_GAME_OPTION[10];  /* 0x00440d40 .data char[10] */
extern char g_str_SCREEN_TEST[12];  /* 0x00440d4c .data string */
extern char g_str_KR_SCREEN_TEST[14];  /* 0x00440d58 .data char[14] */
extern char g_str_EEPROM_TEST[12];  /* 0x00440d68 .data string */
extern char g_str_EEPROM[14];  /* 0x00440d74 .data char[14] */
extern char g_str_I_O_TEST[9];  /* 0x00440d84 .data string */
extern char g_str_I_O[11];  /* 0x00440d90 .data char[11] */
extern char g_str_5__COIN2____s[15];  /* 0x00440d9c .data string */
extern char g_str_4__COIN1____s[15];  /* 0x00440dac .data string */
extern char g_str_3__CLEAR_BUTTON____s[21];  /* 0x00440dbc .data string */
extern char g_str_2__SERVICE_BUTTON____s[23];  /* 0x00440dd4 .data string */
extern char g_str_ON[3];  /* 0x00440dec .data char[3] */
extern char g_str_1__TEST_BUTTON____s[20];  /* 0x00440df0 .data string */
extern char g_str_OFF[4];  /* 0x00440e04 .data char[4] */
extern char g_str_I_O_TEST_MENU[14];  /* 0x00440e08 .data string */
extern char g_str_SUCCESS[8];  /* 0x00440e18 .data string */
extern char g_str_FAIL[5];  /* 0x00440e20 .data char[5] */
extern char g_str_RESULT____[11];  /* 0x00440e28 .data string */
extern char g_str_READ____[11];  /* 0x00440e34 .data string */
extern char g_str_WRITE____[11];  /* 0x00440e40 .data string */
extern char g_str_KR_SCREEN_TEST_COLOR_HINT[56];  /* 0x00440e4c .data char[56] */
extern char g_str_KR_SCREEN_TEST_BORDER_HINT[65];  /* 0x00440e88 .data char[65] */
extern char g_str__d_STAGE[9];  /* 0x00440ecc .data string */
extern char g_str_EVENT[6];  /* 0x00440ed8 .data string */
extern char g_str_NORMAL[7];  /* 0x00440ee0 .data string */
extern char g_str_KR_ON[5];  /* 0x00440ee8 .data char[5] */
extern char g_str_KR_OFF[5];  /* 0x00440ef0 .data char[5] */
extern char g_str_SPANISH[8];  /* 0x00440ef8 .data string */
extern char g_str_KR_SPANISH[9];  /* 0x00440f00 .data char[9] */
extern char g_str_PORTUGUESE[11];  /* 0x00440f0c .data string */
extern char g_str_KR_PORTUGUESE[11];  /* 0x00440f18 .data char[11] */
extern char g_str_ENGLISH[8];  /* 0x00440f24 .data string */
extern char g_str_KR_ENGLISH[5];  /* 0x00440f2c .data char[5] */
extern char g_str_KOREAN[7];  /* 0x00440f34 .data string */
extern char g_str_KR_KOREAN[5];  /* 0x00440f3c .data char[5] */
extern char g_str_3__HARD[8];  /* 0x00440f44 .data string */
extern char g_str_KR_3_HARD[10];  /* 0x00440f4c .data char[10] */
extern char g_str_2__NORMAL[10];  /* 0x00440f58 .data string */
extern char g_str_KR_2_NORMAL[8];  /* 0x00440f64 .data char[8] */
extern char g_str_1__EASY[8];  /* 0x00440f6c .data string */
extern char g_str_KR_1_EASY[8];  /* 0x00440f74 .data char[8] */
extern char g_str_SAVE_AND_EXIT[14];  /* 0x00440f7c .data string */
extern char g_str_KR_SAVE_AND_EXIT[15];  /* 0x00440f8c .data char[15] */
extern char g_str_DEFAULT_SETTING[16];  /* 0x00440f9c .data string */
extern char g_str_KR_DEFAULT_SETTING[10];  /* 0x00440fac .data char[10] */
extern char g_str_SHOW_HELP[10];  /* 0x00440fb8 .data string */
extern char g_str_KR_SHOW_HELP[14];  /* 0x00440fc4 .data char[14] */
extern char g_str_DEMO_SOUND[11];  /* 0x00440fd4 .data string */
extern char g_str_KR_DEMO_SOUND[12];  /* 0x00440fe0 .data char[12] */
extern char g_str_LANGUAGE[9];  /* 0x00440fec .data string */
extern char g_str_KR_LANGUAGE[5];  /* 0x00440ff8 .data char[5] */
extern char g_str_STAGE_BREAK[12];  /* 0x00441000 .data string */
extern char g_str_KR_STAGE_BREAK[10];  /* 0x0044100c .data char[10] */
extern char g_str_LEVEL[6];  /* 0x00441018 .data string */
extern char g_str_KR_LEVEL[5];  /* 0x00441020 .data char[5] */
extern char g_str_GAME_MODE[10];  /* 0x00441028 .data string */
extern char g_str_KR_GAME_MODE[10];  /* 0x00441034 .data char[10] */
extern char g_str_1_CREDITS____d_COIN[20];  /* 0x00441040 .data string */
extern char g_str__d_CREDITS___1_COIN[20];  /* 0x00441054 .data string */
extern char g_str_FREE_PLAY[10];  /* 0x00441068 .data string */
extern char g_str_COIN2_SETTING[14];  /* 0x00441074 .data string */
extern char g_str_COIN1_SETTING[14];  /* 0x00441084 .data string */
extern char g_str_AUDIO__03d_AUD[15];  /* 0x00441094 .data string */
extern char g_str___02d[6];  /* 0x004410a4 .data string */
extern char g_str_hash_dashes[4];  /* 0x004410ac .data char[4] */
extern char g_str_CLEAR_BOOKKEEPING_DATA__[25];  /* 0x004410b0 .data string */
extern char g_str_KR_CLEAR_BOOKKEEPING_PROMPT[26];  /* 0x004410cc .data char[26] */
extern char g_str_BOOKKEEPING_MENU[17];  /* 0x004410e8 .data string */
extern char g_str_KR_CLEAR_BOOKKEEPING_TITLE[17];  /* 0x004410fc .data char[17] */
extern char g_str_COIN_2____d[13];  /* 0x00441110 .data string */
extern char g_str_COIN_1____d[13];  /* 0x00441120 .data string */
extern char g_str_SERVICE____d[13];  /* 0x00441130 .data string */
extern char g_str_KR_BOOKKEEPING_TITLE[5];  /* 0x00441140 .data char[5] */
extern char g_str__02d____24s___04d_[19];  /* 0x00441148 .data string */
extern char g_str_STATISTICS_MENU[16];  /* 0x0044115c .data string */
extern char g_str_STEP__s_STX[12];  /* 0x0044116c .data string */
extern char g_str_delims_space_tab_cr_lf[5];  /* 0x00441178 .data char[5] */
extern char g_str_GL_EXT_paletted_texture[24];  /* 0x00441180 .data string */
extern char g_str_glColorTable[13];  /* 0x00441198 .data string */
extern char g_str_OpenGL_Extensions____s[24];  /* 0x004411a8 .data string */
extern char g_str_TM___tmInit__[15];  /* 0x004411c0 .data string */
extern char g_str_TM___tmShutdown____tex__d_load__[35];  /* 0x004411d0 .data string */
extern char g_str_TM_____tmLoad___s___fail[26];  /* 0x004411f4 .data string */
extern char g_str_TM___Texture_Full___Empty_slot_n[42];  /* 0x00441210 .data string */
extern char g_str__PNG[5];  /* 0x0044123c .data char[5] */
extern char g_str_Read_Error[11];  /* 0x00441244 .data string */
extern char g_str_sp2[4];  /* 0x00441250 .data char[4] */
extern char g_str_spr[4];  /* 0x00441254 .data char[4] */
extern char g_str_tga[4];  /* 0x00441258 .data char[4] */
extern char g_str_delims_space_dot[3];  /* 0x0044125c .data char[3] */
extern char g_str_dot[2];  /* 0x00441260 .data char[2] */
extern char g_str_TM___SPRITE____spLoadTarga___s__[52];  /* 0x00441264 .data string */
extern char g_str_NUM[4];  /* 0x00441298 .data char[4] */
extern char g_str_TYPE[5];  /* 0x0044129c .data char[5] */
extern char g_str__spLoadSPR___s_____file_not_foun[36];  /* 0x004412a4 .data string */
extern char g_str_PATTERN[8];  /* 0x004412c8 .data string */
extern char g_str_ANI[4];  /* 0x004412d0 .data char[4] */
extern char g_str_TILE[5];  /* 0x004412d4 .data char[5] */
extern char g_str__spLoadSP2___s_____file_not_foun[36];  /* 0x004412dc .data string */
extern char g_str_X3_1_MK5[9];  /* 0x00441300 .data string */
extern ushort g_coin1_debounce;  /* 0x0044130c .data ushort */
extern ushort g_coin2_debounce;  /* 0x0044130e .data ushort */
extern char g_str_InitDSound_____Cannot_set_cooper[44];  /* 0x00441310 .data string */
extern char g_str_InitDSound_____Cannot_create_Dso[36];  /* 0x0044133c .data string */
extern ushort g_port_2ae_eeprom_shadow;  /* 0x00441360 .data ushort */
extern int g_window_mode;  /* 0x00441364 .data int */
extern PIXELFORMATDESCRIPTOR g_pixel_format_template;  /* 0x00441368 .data PIXELFORMATDESCRIPTOR */
extern char g_str_KillGLWindow_____Could_Not_Unreg[46];  /* 0x00441390 .data string */
extern char g_str_OpenGL[7];  /* 0x004413c0 .data string */
extern char g_str_KillGLWindow_____Could_Not_Relea[42];  /* 0x004413c8 .data string */
extern char g_str_KillGLWindow_____Release_Device_C[49];  /* 0x004413f4 .data string */
extern char g_str_KillGLWindow_____Release_Renderi[52];  /* 0x00441428 .data string */
extern char g_str_KillGLWindow_____Release_Of_DC_A[47];  /* 0x0044145c .data string */
extern char g_str_Shell_TrayWnd[14];  /* 0x0044148c .data string */
extern char g_str_InitGLWindow_____Can_t_Activate_T[59];  /* 0x0044149c .data string */
extern char g_str_InitGLWindow_____Can_t_Create_A_G[55];  /* 0x004414d8 .data string */
extern char g_str_InitGLWindow_____Can_t_Set_The_P[45];  /* 0x00441510 .data string */
extern char g_str_InitGLWindow_____Can_t_Find_A_Su[53];  /* 0x00441540 .data string */
extern char g_str_InitGLWindow_____Window_Creation[41];  /* 0x00441578 .data string */
extern char g_str_InitGLWindow_____Failed_To_Regis[55];  /* 0x004415a4 .data string */
extern char g_str_Cannot_Install_GIVEIO_SYS_Driver[58];  /* 0x004415dc .data string */
extern char lpCaption_00441618[4];  /* 0x00441618 .data char[4] */
extern char g_str_giveio[7];  /* 0x0044161c .data string */
extern char g_str_GIVEIO_SYS[11];  /* 0x00441624 .data string */
extern char g_str__GIVEIO_SYS[12];  /* 0x00441630 .data string */
extern char g_str_____giveio[11];  /* 0x0044163c .data string */
extern ushort g_port_2ae_shadow;  /* 0x00441648 .data ushort */
extern byte g_lockchip_test_challenges[1700];  /* 0x00441650 .data byte[1700] */
extern byte g_lockchip_test_responses[1700];  /* 0x00441cf8 .data byte[1700] */
extern byte g_lockchip_test_lengths[100];  /* 0x004423a0 .data byte[100] */
extern char g_str_Decode_File_Error____s__Cannot_L[38];  /* 0x00442404 .data string */
extern char g_str_c__pmusic_l[12];  /* 0x0044242c .data string */
extern char g_str_c__pmusic_k[12];  /* 0x00442438 .data string */
extern char g_str_AUDIO_D_03d_AUD[16];  /* 0x00442444 .data string */
extern int g_current_res_pack;  /* 0x00442454 .data int */
extern char g_str_ovr_fread_____Timeout_Error___[32];  /* 0x00442458 .data string */
extern char g_str_Res_load_Error____s__Check_sum_e[39];  /* 0x00442478 .data string */
extern char g_str_Res_load_Error____s__Resource_fi[47];  /* 0x004424a0 .data string */
extern char g_str_fa_____________[16];  /* 0x004424d0 .data char[16] */
extern char g_str_ExFileOpen_[35];  /* 0x004424e0 .data char[35] */
extern char g_str_ExFileOpen___[49];  /* 0x00442504 .data char[49] */
extern char g_str_PUMP_IT_UP_v_s__s____s___Windows[43];  /* 0x00442538 .data string */
extern char g_str_0_1[4];  /* 0x00442564 .data char[4] */
extern char g_str_Aug_14_2003[12];  /* 0x00442568 .data string */
extern char g_str_08_34_18[9];  /* 0x00442574 .data string */
extern char g_str_Illegal_use_or_copy_of_this_game[89];  /* 0x00442580 .data string */
extern char g_str_PUMP_IT_UP[11];  /* 0x004425dc .data string */
extern char g_str_CurrentDirectory____s[23];  /* 0x004425e8 .data string */
typedef int piu_t_g_vsl_material_used[500];
#define g_vsl_material_used (*(piu_t_g_vsl_material_used *)(g_piu_bss + PIU_BSS_g_vsl_material_used))  /* 0x004c81d0 .data int[500] */
typedef VslMaterialSlot piu_t_g_vsl_material_slots[500];
#define g_vsl_material_slots (*(piu_t_g_vsl_material_slots *)(g_piu_bss + PIU_BSS_g_vsl_material_slots))  /* 0x004c89a0 .data VslMaterialSlot[500] */
typedef char piu_t_g_sgl_material_names[500][32];
#define g_sgl_material_names (*(piu_t_g_sgl_material_names *)(g_piu_bss + PIU_BSS_g_sgl_material_names))  /* 0x004cc830 .data char[500][32] */
typedef SglMaterial piu_t_g_sgl_materials[500];
#define g_sgl_materials (*(piu_t_g_sgl_materials *)(g_piu_bss + PIU_BSS_g_sgl_materials))  /* 0x004d06b0 .data SglMaterial[500] */
typedef int piu_t_g_sgl_material_used[500];
#define g_sgl_material_used (*(piu_t_g_sgl_material_used *)(g_piu_bss + PIU_BSS_g_sgl_material_used))  /* 0x004d8b80 .data int[500] */
typedef int piu_t_g_sgl_material_count;
#define g_sgl_material_count (*(piu_t_g_sgl_material_count *)(g_piu_bss + PIU_BSS_g_sgl_material_count))  /* 0x004d9350 .data int */
typedef int piu_t_g_sgl_registry_color_count;
#define g_sgl_registry_color_count (*(piu_t_g_sgl_registry_color_count *)(g_piu_bss + PIU_BSS_g_sgl_registry_color_count))  /* 0x004d9364 .data int */
typedef int piu_t_g_sgl_internalformat_override;
#define g_sgl_internalformat_override (*(piu_t_g_sgl_internalformat_override *)(g_piu_bss + PIU_BSS_g_sgl_internalformat_override))  /* 0x004d9368 .data int */
typedef int piu_t_g_sgl_internalformat_override_enable;
#define g_sgl_internalformat_override_enable (*(piu_t_g_sgl_internalformat_override_enable *)(g_piu_bss + PIU_BSS_g_sgl_internalformat_override_enable))  /* 0x004d936c .data int */
typedef char piu_t_g_sgl_registry_alpha_files[500][32];
#define g_sgl_registry_alpha_files (*(piu_t_g_sgl_registry_alpha_files *)(g_piu_bss + PIU_BSS_g_sgl_registry_alpha_files))  /* 0x004d9370 .data char[500][32] */
typedef char piu_t_g_sgl_texture_alpha_names[500][32];
#define g_sgl_texture_alpha_names (*(piu_t_g_sgl_texture_alpha_names *)(g_piu_bss + PIU_BSS_g_sgl_texture_alpha_names))  /* 0x004dd1f0 .data char[500][32] */
typedef int piu_t_g_sgl_texture_count;
#define g_sgl_texture_count (*(piu_t_g_sgl_texture_count *)(g_piu_bss + PIU_BSS_g_sgl_texture_count))  /* 0x004e1070 .data int */
typedef int piu_t_g_sgl_png_ex_file;
#define g_sgl_png_ex_file (*(piu_t_g_sgl_png_ex_file *)(g_piu_bss + PIU_BSS_g_sgl_png_ex_file))  /* 0x004e1074 .data int */
typedef char piu_t_g_sgl_texture_color_names[500][32];
#define g_sgl_texture_color_names (*(piu_t_g_sgl_texture_color_names *)(g_piu_bss + PIU_BSS_g_sgl_texture_color_names))  /* 0x004e1078 .data char[500][32] */
typedef char piu_t_g_sgl_registry_color_files[500][32];
#define g_sgl_registry_color_files (*(piu_t_g_sgl_registry_color_files *)(g_piu_bss + PIU_BSS_g_sgl_registry_color_files))  /* 0x004e4ef8 .data char[500][32] */
typedef int piu_t_g_sgl_registry_alpha_count;
#define g_sgl_registry_alpha_count (*(piu_t_g_sgl_registry_alpha_count *)(g_piu_bss + PIU_BSS_g_sgl_registry_alpha_count))  /* 0x004e8d78 .data int */
typedef uint piu_t_g_sgl_texture_gl_ids[500];
#define g_sgl_texture_gl_ids (*(piu_t_g_sgl_texture_gl_ids *)(g_piu_bss + PIU_BSS_g_sgl_texture_gl_ids))  /* 0x004e8d80 .data uint[500] */
typedef SglImage piu_t_g_sgl_images[2];
#define g_sgl_images (*(piu_t_g_sgl_images *)(g_piu_bss + PIU_BSS_g_sgl_images))  /* 0x004e9558 .data SglImage[2] */
typedef int piu_t_g_sgl_texture_refcount[500];
#define g_sgl_texture_refcount (*(piu_t_g_sgl_texture_refcount *)(g_piu_bss + PIU_BSS_g_sgl_texture_refcount))  /* 0x00569580 .data int[500] */
/* split_path_name_ext (0x4030f0) is the only user of both: it clears the two ints (0x403117, 0x40312a) and 0x96 dwords
   (2 * 300 bytes) at 0x575d68, appends each path byte to field 0 (name) or 1 (extension) at the field's length, and
   returns 0x575d68 and 0x575e94 (= +300) as *out_name and *out_ext. */
typedef int piu_t_g_split_path_field_lengths[2];
#define g_split_path_field_lengths (*(piu_t_g_split_path_field_lengths *)(g_piu_bss + PIU_BSS_g_split_path_field_lengths))  /* 0x0056dd58 .data int[2] */
typedef char piu_t_g_split_path_fields[2][300];
#define g_split_path_fields (*(piu_t_g_split_path_fields *)(g_piu_bss + PIU_BSS_g_split_path_fields))  /* 0x00575d68 .data char[2][300] */
typedef VslModel piu_t_g_vsl_models[99];
#define g_vsl_models (*(piu_t_g_vsl_models *)(g_piu_bss + PIU_BSS_g_vsl_models))  /* 0x005764b0 .data VslModel[99] */
typedef int piu_t_g_vsl_scene_frame_count;
#define g_vsl_scene_frame_count (*(piu_t_g_vsl_scene_frame_count *)(g_piu_bss + PIU_BSS_g_vsl_scene_frame_count))  /* 0x00576e10 .data int */
/* An array of 12-byte records: load_vsl_scene (0x403240) reads g_vsl_scene_frame_count records of 0xc bytes into it
   and draw_vsl_scene indexes it (0x403330: `lea ebx,[eax*4+0x576e18]` with eax = frame * 3). No code bounds the
   count; 36000 is the room up to the next referenced global (g_vsl_model_count 0x5e0598: 0x69780 bytes = 36000 * 12)
   and nothing else refers into that range, so the declared length is the layout's, not a tested limit. */
typedef VslSceneFrame piu_t_g_vsl_scene_frames[36000];
#define g_vsl_scene_frames (*(piu_t_g_vsl_scene_frames *)(g_piu_bss + PIU_BSS_g_vsl_scene_frames))  /* 0x00576e18 .data VslSceneFrame[36000] */
typedef int piu_t_g_vsl_model_count;
#define g_vsl_model_count (*(piu_t_g_vsl_model_count *)(g_piu_bss + PIU_BSS_g_vsl_model_count))  /* 0x005e0598 .data int */
typedef char piu_t_g_bga_file_name[64];
#define g_bga_file_name (*(piu_t_g_bga_file_name *)(g_piu_bss + PIU_BSS_g_bga_file_name))  /* 0x005e05a0 .data char[64] */
typedef char piu_t_g_bga_file_magic[4];
#define g_bga_file_magic (*(piu_t_g_bga_file_magic *)(g_piu_bss + PIU_BSS_g_bga_file_magic))  /* 0x005e05e0 .data char[4] */
typedef int piu_t_g_attract_cycle_index;
#define g_attract_cycle_index (*(piu_t_g_attract_cycle_index *)(g_piu_bss + PIU_BSS_g_attract_cycle_index))  /* 0x005e05e8 .data int */
typedef Bga piu_t_g_bga_result;
#define g_bga_result (*(piu_t_g_bga_result *)(g_piu_bss + PIU_BSS_g_bga_result))  /* 0x006fb0d8 .data Bga */
typedef Bga piu_t_g_bga_scene;
#define g_bga_scene (*(piu_t_g_bga_scene *)(g_piu_bss + PIU_BSS_g_bga_scene))  /* 0x00815bc0 .data Bga */
typedef int piu_t_g_credit_display_frame_counter;
#define g_credit_display_frame_counter (*(piu_t_g_credit_display_frame_counter *)(g_piu_bss + PIU_BSS_g_credit_display_frame_counter))  /* 0x009306a4 .data int */
typedef Sprite piu_t_g_sprite_arrow545;
#define g_sprite_arrow545 (*(piu_t_g_sprite_arrow545 *)(g_piu_bss + PIU_BSS_g_sprite_arrow545))  /* 0x009306a8 .data Sprite */
typedef Sprite piu_t_g_sprite_arrow542;
#define g_sprite_arrow542 (*(piu_t_g_sprite_arrow542 *)(g_piu_bss + PIU_BSS_g_sprite_arrow542))  /* 0x009315d8 .data Sprite */
typedef Sprite piu_t_g_sprite_arrow544;
#define g_sprite_arrow544 (*(piu_t_g_sprite_arrow544 *)(g_piu_bss + PIU_BSS_g_sprite_arrow544))  /* 0x00932508 .data Sprite */
typedef Sprite piu_t_g_sprite_arrow541;
#define g_sprite_arrow541 (*(piu_t_g_sprite_arrow541 *)(g_piu_bss + PIU_BSS_g_sprite_arrow541))  /* 0x00933438 .data Sprite */
typedef Sprite piu_t_g_sprite_arrow543;
#define g_sprite_arrow543 (*(piu_t_g_sprite_arrow543 *)(g_piu_bss + PIU_BSS_g_sprite_arrow543))  /* 0x00934368 .data Sprite */
typedef char piu_t_g_start_directory[120];
#define g_start_directory (*(piu_t_g_start_directory *)(g_piu_bss + PIU_BSS_g_start_directory))  /* 0x00935298 .data char[120] */
typedef uint piu_t_g_last_frame_tick240;
#define g_last_frame_tick240 (*(piu_t_g_last_frame_tick240 *)(g_piu_bss + PIU_BSS_g_last_frame_tick240))  /* 0x0093531c .data uint */
typedef Sprite piu_t_g_sprite_01;
#define g_sprite_01 (*(piu_t_g_sprite_01 *)(g_piu_bss + PIU_BSS_g_sprite_01))  /* 0x00935320 .data Sprite */
typedef Sprite piu_t_g_sprite_02;
#define g_sprite_02 (*(piu_t_g_sprite_02 *)(g_piu_bss + PIU_BSS_g_sprite_02))  /* 0x0093624c .data Sprite */
typedef Sprite piu_t_g_sprite_w03;
#define g_sprite_w03 (*(piu_t_g_sprite_w03 *)(g_piu_bss + PIU_BSS_g_sprite_w03))  /* 0x00937178 .data Sprite */
typedef Sprite piu_t_g_sprite_w04;
#define g_sprite_w04 (*(piu_t_g_sprite_w04 *)(g_piu_bss + PIU_BSS_g_sprite_w04))  /* 0x009380a4 .data Sprite */
typedef Sprite piu_t_g_sprite_03;
#define g_sprite_03 (*(piu_t_g_sprite_03 *)(g_piu_bss + PIU_BSS_g_sprite_03))  /* 0x00938fd0 .data Sprite */
typedef Sprite piu_t_g_sprite_04;
#define g_sprite_04 (*(piu_t_g_sprite_04 *)(g_piu_bss + PIU_BSS_g_sprite_04))  /* 0x00939efc .data Sprite */
typedef Sprite piu_t_g_sprite_05;
#define g_sprite_05 (*(piu_t_g_sprite_05 *)(g_piu_bss + PIU_BSS_g_sprite_05))  /* 0x0093ae28 .data Sprite */
typedef Sprite piu_t_g_sprite_w05;
#define g_sprite_w05 (*(piu_t_g_sprite_w05 *)(g_piu_bss + PIU_BSS_g_sprite_w05))  /* 0x0093bd54 .data Sprite */
typedef uint piu_t_g_frame_count;
#define g_frame_count (*(piu_t_g_frame_count *)(g_piu_bss + PIU_BSS_g_frame_count))  /* 0x0093cc80 .data uint */
typedef byte piu_t_g_piukey_scancodes[18];
#define g_piukey_scancodes (*(piu_t_g_piukey_scancodes *)(g_piu_bss + PIU_BSS_g_piukey_scancodes))  /* 0x0093cc84 .data byte[18] */
typedef int piu_t_g_file_read_timeout_count;
#define g_file_read_timeout_count (*(piu_t_g_file_read_timeout_count *)(g_piu_bss + PIU_BSS_g_file_read_timeout_count))  /* 0x0093cc98 .data int */
typedef uint piu_t_g_key_char;
#define g_key_char (*(piu_t_g_key_char *)(g_piu_bss + PIU_BSS_g_key_char))  /* 0x0093cc9c .data uint */
typedef CHAR piu_t_g_dir_change_path[128];
#define g_dir_change_path (*(piu_t_g_dir_change_path *)(g_piu_bss + PIU_BSS_g_dir_change_path))  /* 0x0093cca0 .data CHAR[128] */
typedef Sprite piu_t_g_sprite_hd01;
#define g_sprite_hd01 (*(piu_t_g_sprite_hd01 *)(g_piu_bss + PIU_BSS_g_sprite_hd01))  /* 0x00a57808 .data Sprite */
typedef Sprite piu_t_g_sprite_hd02;
#define g_sprite_hd02 (*(piu_t_g_sprite_hd02 *)(g_piu_bss + PIU_BSS_g_sprite_hd02))  /* 0x00a58734 .data Sprite */
typedef Sprite piu_t_g_sprite_hd03;
#define g_sprite_hd03 (*(piu_t_g_sprite_hd03 *)(g_piu_bss + PIU_BSS_g_sprite_hd03))  /* 0x00a59660 .data Sprite */
typedef Sprite piu_t_g_sprite_hd05;
#define g_sprite_hd05 (*(piu_t_g_sprite_hd05 *)(g_piu_bss + PIU_BSS_g_sprite_hd05))  /* 0x00a5a58c .data Sprite */
typedef Bga piu_t_g_bga_stage_transition;
#define g_bga_stage_transition (*(piu_t_g_bga_stage_transition *)(g_piu_bss + PIU_BSS_g_bga_stage_transition))  /* 0x00a5b4b8 .data Bga */
typedef Bga piu_t_g_bga_song_select;
#define g_bga_song_select (*(piu_t_g_bga_song_select *)(g_piu_bss + PIU_BSS_g_bga_song_select))  /* 0x00b75fa0 .data Bga */
typedef int piu_t_g_demo_song_counter;
#define g_demo_song_counter (*(piu_t_g_demo_song_counter *)(g_piu_bss + PIU_BSS_g_demo_song_counter))  /* 0x00dab56c .data int */
typedef Sprite piu_t_g_sprite_w01;
#define g_sprite_w01 (*(piu_t_g_sprite_w01 *)(g_piu_bss + PIU_BSS_g_sprite_w01))  /* 0x00dab570 .data Sprite */
typedef Sprite piu_t_g_sprite_w02;
#define g_sprite_w02 (*(piu_t_g_sprite_w02 *)(g_piu_bss + PIU_BSS_g_sprite_w02))  /* 0x00dac49c .data Sprite */
typedef byte piu_t_g_post_display_value;
#define g_post_display_value (*(piu_t_g_post_display_value *)(g_piu_bss + PIU_BSS_g_post_display_value))  /* 0x00dad3c8 .data byte */
typedef Sprite piu_t_g_sprite_arrowetc;
#define g_sprite_arrowetc (*(piu_t_g_sprite_arrowetc *)(g_piu_bss + PIU_BSS_g_sprite_arrowetc))  /* 0x00dad3d0 .data Sprite */
typedef Sprite piu_t_g_sprite_bt_mc01;
#define g_sprite_bt_mc01 (*(piu_t_g_sprite_bt_mc01 *)(g_piu_bss + PIU_BSS_g_sprite_bt_mc01))  /* 0x00dae300 .data Sprite */
typedef Sprite piu_t_g_sprite_bt_mc02;
#define g_sprite_bt_mc02 (*(piu_t_g_sprite_bt_mc02 *)(g_piu_bss + PIU_BSS_g_sprite_bt_mc02))  /* 0x00daf22c .data Sprite */
typedef int piu_t_g_coin2_poll_result;
#define g_coin2_poll_result (*(piu_t_g_coin2_poll_result *)(g_piu_bss + PIU_BSS_g_coin2_poll_result))  /* 0x00db0158 .data int */
typedef uint piu_t_g_uptime_seconds;
#define g_uptime_seconds (*(piu_t_g_uptime_seconds *)(g_piu_bss + PIU_BSS_g_uptime_seconds))  /* 0x00db015c .data uint */
typedef int piu_t_g_coin1_poll_result;
#define g_coin1_poll_result (*(piu_t_g_coin1_poll_result *)(g_piu_bss + PIU_BSS_g_coin1_poll_result))  /* 0x00db0160 .data int */
typedef int piu_t_g_coin_units;
#define g_coin_units (*(piu_t_g_coin_units *)(g_piu_bss + PIU_BSS_g_coin_units))  /* 0x00db0164 .data int */
typedef uint piu_t_g_game_input_up;
#define g_game_input_up (*(piu_t_g_game_input_up *)(g_piu_bss + PIU_BSS_g_game_input_up))  /* 0x00db0168 .data uint */
typedef uint piu_t_g_game_input;
#define g_game_input (*(piu_t_g_game_input *)(g_piu_bss + PIU_BSS_g_game_input))  /* 0x00ecac54 .data uint */
typedef int piu_t_g_dec00_texture;  /* tm_load_texture("dec00.tga") result (0x404089), argument of tm_bind_texture in combo_draw (0x409cd0) */
#define g_dec00_texture (*(piu_t_g_dec00_texture *)(g_piu_bss + PIU_BSS_g_dec00_texture))  /* 0x00ecac58 .data int */
typedef LogObject piu_t_g_log_object;
#define g_log_object (*(piu_t_g_log_object *)(g_piu_bss + PIU_BSS_g_log_object))  /* 0x00ecac5c .data LogObject */
typedef Sprite piu_t_g_sprite_m01;
#define g_sprite_m01 (*(piu_t_g_sprite_m01 *)(g_piu_bss + PIU_BSS_g_sprite_m01))  /* 0x00ecac68 .data Sprite */
typedef Sprite piu_t_g_sprite_m02;
#define g_sprite_m02 (*(piu_t_g_sprite_m02 *)(g_piu_bss + PIU_BSS_g_sprite_m02))  /* 0x00ecbb94 .data Sprite */
typedef Sprite piu_t_g_sprite_m03;
#define g_sprite_m03 (*(piu_t_g_sprite_m03 *)(g_piu_bss + PIU_BSS_g_sprite_m03))  /* 0x00eccac0 .data Sprite */
typedef Sprite piu_t_g_sprite_m04;
#define g_sprite_m04 (*(piu_t_g_sprite_m04 *)(g_piu_bss + PIU_BSS_g_sprite_m04))  /* 0x00ecd9ec .data Sprite */
typedef Sprite piu_t_g_sprite_m05;
#define g_sprite_m05 (*(piu_t_g_sprite_m05 *)(g_piu_bss + PIU_BSS_g_sprite_m05))  /* 0x00ece918 .data Sprite */
typedef char piu_t_g_debug_status_line_text[80];  /* draw_debug_status_line (0x404770): vsprintf target, then drawn with font_printf_8px; no other reference */
#define g_debug_status_line_text (*(piu_t_g_debug_status_line_text *)(g_piu_bss + PIU_BSS_g_debug_status_line_text))  /* 0x00ecf848 .data char[80] */
typedef uint piu_t_g_init_subsystems_write_only_1;  /* one reference in PIU32.EXE: init_subsystems stores 1 (0x404736); never read, meaning unproven */
#define g_init_subsystems_write_only_1 (*(piu_t_g_init_subsystems_write_only_1 *)(g_piu_bss + PIU_BSS_g_init_subsystems_write_only_1))  /* 0x00ecf898 .data uint */
typedef int piu_t_g_file_load_error_count;
#define g_file_load_error_count (*(piu_t_g_file_load_error_count *)(g_piu_bss + PIU_BSS_g_file_load_error_count))  /* 0x00ecf89c .data int */
typedef Sprite piu_t_g_sprite_arrowf;
#define g_sprite_arrowf (*(piu_t_g_sprite_arrowf *)(g_piu_bss + PIU_BSS_g_sprite_arrowf))  /* 0x00ecf8a0 .data Sprite */
typedef uint piu_t_g_key_scancode;
#define g_key_scancode (*(piu_t_g_key_scancode *)(g_piu_bss + PIU_BSS_g_key_scancode))  /* 0x00ed07d0 .data uint */
typedef uint piu_t_g_game_input_stat;
#define g_game_input_stat (*(piu_t_g_game_input_stat *)(g_piu_bss + PIU_BSS_g_game_input_stat))  /* 0x00ed07d4 .data uint */
typedef int piu_t_g_file_load_count;
#define g_file_load_count (*(piu_t_g_file_load_count *)(g_piu_bss + PIU_BSS_g_file_load_count))  /* 0x00ed07d8 .data int */
typedef int piu_t_g_media_tick;
#define g_media_tick (*(piu_t_g_media_tick *)(g_piu_bss + PIU_BSS_g_media_tick))  /* 0x00ed07dc .data int */
typedef uint piu_t_g_uptime_ticks;
#define g_uptime_ticks (*(piu_t_g_uptime_ticks *)(g_piu_bss + PIU_BSS_g_uptime_ticks))  /* 0x00ed07e0 .data uint */
typedef uint piu_t_g_scene_timer_ticks;
#define g_scene_timer_ticks (*(piu_t_g_scene_timer_ticks *)(g_piu_bss + PIU_BSS_g_scene_timer_ticks))  /* 0x00ed07e4 .data uint */
typedef int piu_t_g_stage_number;
#define g_stage_number (*(piu_t_g_stage_number *)(g_piu_bss + PIU_BSS_g_stage_number))  /* 0x00ed07e8 .data int */
typedef byte piu_t_g_draw_fps;
#define g_draw_fps (*(piu_t_g_draw_fps *)(g_piu_bss + PIU_BSS_g_draw_fps))  /* 0x00ed07f0 .data byte */
typedef Han *piu_t_g_han;
#define g_han (*(piu_t_g_han *)(g_piu_bss + PIU_BSS_g_han))  /* 0x00ed07f4 .data Han * */
typedef uint piu_t_g_dir_suffix_index;
#define g_dir_suffix_index (*(piu_t_g_dir_suffix_index *)(g_piu_bss + PIU_BSS_g_dir_suffix_index))  /* 0x00ed07f8 .data uint */
typedef int piu_t_g_screenshot_index;  /* save_screenshot_tga 0x404335: `cdq; idiv` by 1000 for pr_%03d.TGA, then inc and store */
#define g_screenshot_index (*(piu_t_g_screenshot_index *)(g_piu_bss + PIU_BSS_g_screenshot_index))  /* 0x00ed07fc .data int */
typedef float piu_t_g_fps_value;  /* draw_fps_overlay: frames * 240 / elapsed ticks (fstp 0x404852), printed with "FPS : %3.1f" and compared with 57.0 */
#define g_fps_value (*(piu_t_g_fps_value *)(g_piu_bss + PIU_BSS_g_fps_value))  /* 0x00ed0800 .data float */
typedef int piu_t_g_fps_frame_count;
#define g_fps_frame_count (*(piu_t_g_fps_frame_count *)(g_piu_bss + PIU_BSS_g_fps_frame_count))  /* 0x00ed0804 .data int */
typedef int piu_t_g_fps_last_tick;
#define g_fps_last_tick (*(piu_t_g_fps_last_tick *)(g_piu_bss + PIU_BSS_g_fps_last_tick))  /* 0x00ed0808 .data int */
typedef char piu_t_g_empty_string[4];
#define g_empty_string (*(piu_t_g_empty_string *)(g_piu_bss + PIU_BSS_g_empty_string))  /* 0x00ed080c .data char[4] */
typedef int piu_t_g_console_history_count;
#define g_console_history_count (*(piu_t_g_console_history_count *)(g_piu_bss + PIU_BSS_g_console_history_count))  /* 0x00ed0810 .data int */
typedef char *piu_t_g_console_token;  /* strtok result, stored only: console_execute_command 0x405c5f, 0x405c9d */
#define g_console_token (*(piu_t_g_console_token *)(g_piu_bss + PIU_BSS_g_console_token))  /* 0x00ed0814 .data char * */
typedef int piu_t_g_console_blink_frame;
#define g_console_blink_frame (*(piu_t_g_console_blink_frame *)(g_piu_bss + PIU_BSS_g_console_blink_frame))  /* 0x00ed0818 .data int */
typedef char piu_t_g_console_lines[10][78];  /* console output lines, newest first: console_printf 0x405d20 moves rows 9..1 down with strncpy(,,78) (0xed0ade down to 0xed086e, step 0x4e) and vsprintf()s row 0; console_draw_line 0x405d97 indexes it by line*78 */
#define g_console_lines (*(piu_t_g_console_lines *)(g_piu_bss + PIU_BSS_g_console_lines))  /* 0x00ed0820 .data char[10][78] */
typedef char piu_t_g_console_input[80];
#define g_console_input (*(piu_t_g_console_input *)(g_piu_bss + PIU_BSS_g_console_input))  /* 0x00ed0b30 .data char[80] */
/* console command history, 8 lines of 80 bytes: cmd_history prints the rows 0xed0b80 + n*0x50, n = 0..7 ("1: %s".."8: %s");
   console_add_history moves row n-1 to row n from 0xed0db0 down to 0xed0bd0 (strncpy 0x4e) and copies the new line to row 0. */
typedef char piu_t_g_console_history[8][80];
#define g_console_history (*(piu_t_g_console_history *)(g_piu_bss + PIU_BSS_g_console_history))  /* 0x00ed0b80 .data char[8][80] */
typedef int piu_t_g_console_cursor;
#define g_console_cursor (*(piu_t_g_console_cursor *)(g_piu_bss + PIU_BSS_g_console_cursor))  /* 0x00ed0e00 .data int */
typedef int piu_t_g_console_argc;
#define g_console_argc (*(piu_t_g_console_argc *)(g_piu_bss + PIU_BSS_g_console_argc))  /* 0x00ed0e04 .data int */
typedef char piu_t_g_console_argv[8][80];
#define g_console_argv (*(piu_t_g_console_argv *)(g_piu_bss + PIU_BSS_g_console_argv))  /* 0x00ed0e08 .data char[8][80] */
typedef int piu_t_g_console_history_pos;
#define g_console_history_pos (*(piu_t_g_console_history_pos *)(g_piu_bss + PIU_BSS_g_console_history_pos))  /* 0x00ed1088 .data int */
typedef byte piu_t_g_console_insert_mode;
#define g_console_insert_mode (*(piu_t_g_console_insert_mode *)(g_piu_bss + PIU_BSS_g_console_insert_mode))  /* 0x00ed108c .data byte */
typedef byte piu_t_g_console_open;
#define g_console_open (*(piu_t_g_console_open *)(g_piu_bss + PIU_BSS_g_console_open))  /* 0x00ed108d .data byte */
typedef char piu_t_g_font_printf_buffer[4096];
#define g_font_printf_buffer (*(piu_t_g_font_printf_buffer *)(g_piu_bss + PIU_BSS_g_font_printf_buffer))  /* 0x00ed1090 .data char[4096] */
typedef int piu_t_g_font_texture;
#define g_font_texture (*(piu_t_g_font_texture *)(g_piu_bss + PIU_BSS_g_font_texture))  /* 0x00ed2090 .data int */
typedef BYTE piu_t_g_hangul_glyph_buffer[32];
#define g_hangul_glyph_buffer (*(piu_t_g_hangul_glyph_buffer *)(g_piu_bss + PIU_BSS_g_hangul_glyph_buffer))  /* 0x00ed2094 .data BYTE[32] */
typedef byte piu_t_g_han_char_bytes[2];  /* draw_text_string: lead byte to [1] (0x406836), trail byte to [0] (0x406845); never read back */
#define g_han_char_bytes (*(piu_t_g_han_char_bytes *)(g_piu_bss + PIU_BSS_g_han_char_bytes))  /* 0x00ed20b4 .data byte[2] */
typedef int piu_t_g_name_entry_write_only_0;  /* one reference: name_entry_init stores 0 (0x406dba); never read, meaning unproven */
#define g_name_entry_write_only_0 (*(piu_t_g_name_entry_write_only_0 *)(g_piu_bss + PIU_BSS_g_name_entry_write_only_0))  /* 0x00ed20b8 .data int */
typedef int piu_t_g_big_font_textures[4];
#define g_big_font_textures (*(piu_t_g_big_font_textures *)(g_piu_bss + PIU_BSS_g_big_font_textures))  /* 0x00ed20bc .data int[4] */
typedef int piu_t_g_name_entry_write_only_11;  /* one reference: name_entry_init stores 0xb (0x406dc0); never read, meaning unproven */
#define g_name_entry_write_only_11 (*(piu_t_g_name_entry_write_only_11 *)(g_piu_bss + PIU_BSS_g_name_entry_write_only_11))  /* 0x00ed20cc .data int */
typedef char piu_t_g_big_font_20px_buffer[4096];
#define g_big_font_20px_buffer (*(piu_t_g_big_font_20px_buffer *)(g_piu_bss + PIU_BSS_g_big_font_20px_buffer))  /* 0x00ed20d0 .data char[4096] */
typedef int piu_t_g_name_entry_p2_pending;
#define g_name_entry_p2_pending (*(piu_t_g_name_entry_p2_pending *)(g_piu_bss + PIU_BSS_g_name_entry_p2_pending))  /* 0x00ed30d0 .data int */
typedef int piu_t_g_name_entry_p1_pending;
#define g_name_entry_p1_pending (*(piu_t_g_name_entry_p1_pending *)(g_piu_bss + PIU_BSS_g_name_entry_p1_pending))  /* 0x00ed30d4 .data int */
typedef int piu_t_g_name_wheel_repeat;
#define g_name_wheel_repeat (*(piu_t_g_name_wheel_repeat *)(g_piu_bss + PIU_BSS_g_name_wheel_repeat))  /* 0x00ed30d8 .data int */
typedef int piu_t_g_ranking_frame;
#define g_ranking_frame (*(piu_t_g_ranking_frame *)(g_piu_bss + PIU_BSS_g_ranking_frame))  /* 0x00ed30dc .data int */
typedef uint *piu_t_g_highscore_view_scores;
#define g_highscore_view_scores (*(piu_t_g_highscore_view_scores *)(g_piu_bss + PIU_BSS_g_highscore_view_scores))  /* 0x00ed30e0 .data uint * */
typedef int piu_t_g_name_entry_cursor;
#define g_name_entry_cursor (*(piu_t_g_name_entry_cursor *)(g_piu_bss + PIU_BSS_g_name_entry_cursor))  /* 0x00ed30e4 .data int */
typedef int piu_t_g_ranking_sub_frame;
#define g_ranking_sub_frame (*(piu_t_g_ranking_sub_frame *)(g_piu_bss + PIU_BSS_g_ranking_sub_frame))  /* 0x00ed30e8 .data int */
typedef char piu_t_g_name_entry_p2_name[4];
#define g_name_entry_p2_name (*(piu_t_g_name_entry_p2_name *)(g_piu_bss + PIU_BSS_g_name_entry_p2_name))  /* 0x00ed30ec .data char[4] */
typedef char piu_t_g_name_entry_p1_name[4];
#define g_name_entry_p1_name (*(piu_t_g_name_entry_p1_name *)(g_piu_bss + PIU_BSS_g_name_entry_p1_name))  /* 0x00ed30f0 .data char[4] */
typedef Sprite piu_t_g_name_entry_frame_sprite;
#define g_name_entry_frame_sprite (*(piu_t_g_name_entry_frame_sprite *)(g_piu_bss + PIU_BSS_g_name_entry_frame_sprite))  /* 0x00ed30f8 .data Sprite */
typedef int piu_t_g_name_wheel_index;
#define g_name_wheel_index (*(piu_t_g_name_wheel_index *)(g_piu_bss + PIU_BSS_g_name_wheel_index))  /* 0x00ed4024 .data int */
typedef char piu_t_g_big_font_24px_buffer[4096];
#define g_big_font_24px_buffer (*(piu_t_g_big_font_24px_buffer *)(g_piu_bss + PIU_BSS_g_big_font_24px_buffer))  /* 0x00ed4028 .data char[4096] */
typedef char *piu_t_g_highscore_view_names[20];
#define g_highscore_view_names (*(piu_t_g_highscore_view_names *)(g_piu_bss + PIU_BSS_g_highscore_view_names))  /* 0x00ed5028 .data char *[20] */
typedef int piu_t_g_start_music_started;
#define g_start_music_started (*(piu_t_g_start_music_started *)(g_piu_bss + PIU_BSS_g_start_music_started))  /* 0x00ed507c .data int */
typedef int piu_t_g_attract_frame;
#define g_attract_frame (*(piu_t_g_attract_frame *)(g_piu_bss + PIU_BSS_g_attract_frame))  /* 0x00ed5080 .data int */
typedef int piu_t_g_start_fade_frame;
#define g_start_fade_frame (*(piu_t_g_start_fade_frame *)(g_piu_bss + PIU_BSS_g_start_fade_frame))  /* 0x00ed5084 .data int */
typedef int piu_t_g_start_join_frame;
#define g_start_join_frame (*(piu_t_g_start_join_frame *)(g_piu_bss + PIU_BSS_g_start_join_frame))  /* 0x00ed5088 .data int */
typedef byte piu_t_g_autoplay;
#define g_autoplay (*(piu_t_g_autoplay *)(g_piu_bss + PIU_BSS_g_autoplay))  /* 0x00ed5094 .data byte */
typedef int piu_t_g_lightmap_block;
#define g_lightmap_block (*(piu_t_g_lightmap_block *)(g_piu_bss + PIU_BSS_g_lightmap_block))  /* 0x00ed5098 .data int */
typedef uint piu_t_g_draw_row;
#define g_draw_row (*(piu_t_g_draw_row *)(g_piu_bss + PIU_BSS_g_draw_row))  /* 0x00ed509c .data uint */
typedef PlayerState piu_t_g_players[2];
#define g_players (*(piu_t_g_players *)(g_piu_bss + PIU_BSS_g_players))  /* 0x00ed50a0 .data PlayerState[2] */
typedef int piu_t_g_stage_media_tick;
#define g_stage_media_tick (*(piu_t_g_stage_media_tick *)(g_piu_bss + PIU_BSS_g_stage_media_tick))  /* 0x00ed51d0 .data int */
typedef char piu_t_g_stage_audio_name_override[64];
#define g_stage_audio_name_override (*(piu_t_g_stage_audio_name_override *)(g_piu_bss + PIU_BSS_g_stage_audio_name_override))  /* 0x00ed51d8 .data char[64] */
typedef CHAR piu_t_g_stage_path_buffer[128];
#define g_stage_path_buffer (*(piu_t_g_stage_path_buffer *)(g_piu_bss + PIU_BSS_g_stage_path_buffer))  /* 0x00ed5218 .data CHAR[128] */
typedef byte piu_t_g_stage_cleared;
#define g_stage_cleared (*(piu_t_g_stage_cleared *)(g_piu_bss + PIU_BSS_g_stage_cleared))  /* 0x00ed5298 .data byte */
typedef int piu_t_g_testmode_loop_count;
#define g_testmode_loop_count (*(piu_t_g_testmode_loop_count *)(g_piu_bss + PIU_BSS_g_testmode_loop_count))  /* 0x00ed529c .data int */
typedef int piu_t_g_media_tick_prev;
#define g_media_tick_prev (*(piu_t_g_media_tick_prev *)(g_piu_bss + PIU_BSS_g_media_tick_prev))  /* 0x00ed52a0 .data int */
typedef int piu_t_g_stage_scene_frame;
#define g_stage_scene_frame (*(piu_t_g_stage_scene_frame *)(g_piu_bss + PIU_BSS_g_stage_scene_frame))  /* 0x00ed52a4 .data int */
typedef byte piu_t_g_testmode;
#define g_testmode (*(piu_t_g_testmode *)(g_piu_bss + PIU_BSS_g_testmode))  /* 0x00ed52a8 .data byte */
typedef byte piu_t_g_stage_from_play_command;
#define g_stage_from_play_command (*(piu_t_g_stage_from_play_command *)(g_piu_bss + PIU_BSS_g_stage_from_play_command))  /* 0x00ed52a9 .data byte */
typedef float piu_t_g_stage_score_judge[8];
#define g_stage_score_judge (*(piu_t_g_stage_score_judge *)(g_piu_bss + PIU_BSS_g_stage_score_judge))  /* 0x00ed52ac .data float[8] */
typedef int piu_t_g_beat_phase;
#define g_beat_phase (*(piu_t_g_beat_phase *)(g_piu_bss + PIU_BSS_g_beat_phase))  /* 0x00ed52cc .data int */
typedef int piu_t_g_testmode_song_index;
#define g_testmode_song_index (*(piu_t_g_testmode_song_index *)(g_piu_bss + PIU_BSS_g_testmode_song_index))  /* 0x00ed52d0 .data int */
typedef int piu_t_g_lightmap_flash_frames[3];
#define g_lightmap_flash_frames (*(piu_t_g_lightmap_flash_frames *)(g_piu_bss + PIU_BSS_g_lightmap_flash_frames))  /* 0x00ed52d4 .data int[3] */
typedef int piu_t_g_stage_bg_is_vsl;
#define g_stage_bg_is_vsl (*(piu_t_g_stage_bg_is_vsl *)(g_piu_bss + PIU_BSS_g_stage_bg_is_vsl))  /* 0x00ed52e0 .data int */
typedef byte piu_t_g_hit_effect_frame[10];
#define g_hit_effect_frame (*(piu_t_g_hit_effect_frame *)(g_piu_bss + PIU_BSS_g_hit_effect_frame))  /* 0x00ed52e4 .data byte[10] */
typedef byte piu_t_g_panel_flash_frame[10];
#define g_panel_flash_frame (*(piu_t_g_panel_flash_frame *)(g_piu_bss + PIU_BSS_g_panel_flash_frame))  /* 0x00ed52f0 .data byte[10] */
typedef uint piu_t_g_result_frame;
#define g_result_frame (*(piu_t_g_result_frame *)(g_piu_bss + PIU_BSS_g_result_frame))  /* 0x00ed52fc .data uint */
typedef int piu_t_g_lightmap_prev_block;
#define g_lightmap_prev_block (*(piu_t_g_lightmap_prev_block *)(g_piu_bss + PIU_BSS_g_lightmap_prev_block))  /* 0x00ed5300 .data int */
typedef double piu_t_g_lightmap_block_elapsed;
#define g_lightmap_block_elapsed (*(piu_t_g_lightmap_block_elapsed *)(g_piu_bss + PIU_BSS_g_lightmap_block_elapsed))  /* 0x00ed5308 .data double */
typedef int piu_t_g_p1_target_speed;
#define g_p1_target_speed (*(piu_t_g_p1_target_speed *)(g_piu_bss + PIU_BSS_g_p1_target_speed))  /* 0x00ed5310 .data int */
typedef int piu_t_g_p2_target_speed;
#define g_p2_target_speed (*(piu_t_g_p2_target_speed *)(g_piu_bss + PIU_BSS_g_p2_target_speed))  /* 0x00ed5314 .data int */
typedef int piu_t_g_gauge_factor_miss_delta;
#define g_gauge_factor_miss_delta (*(piu_t_g_gauge_factor_miss_delta *)(g_piu_bss + PIU_BSS_g_gauge_factor_miss_delta))  /* 0x00ed5318 .data int */
typedef int piu_t_g_judge_windows[8];
#define g_judge_windows (*(piu_t_g_judge_windows *)(g_piu_bss + PIU_BSS_g_judge_windows))  /* 0x00ed531c .data int[8] */
typedef int piu_t_g_row_timer_base_00ed5340;
#define g_row_timer_base_00ed5340 (*(piu_t_g_row_timer_base_00ed5340 *)(g_piu_bss + PIU_BSS_g_row_timer_base_00ed5340))  /* 0x00ed5340 .data int */
typedef int piu_t_g_gauge_factor_max;
#define g_gauge_factor_max (*(piu_t_g_gauge_factor_max *)(g_piu_bss + PIU_BSS_g_gauge_factor_max))  /* 0x00ed5344 .data int */
typedef uint piu_t_g_lightmap_row;
#define g_lightmap_row (*(piu_t_g_lightmap_row *)(g_piu_bss + PIU_BSS_g_lightmap_row))  /* 0x00ed5348 .data uint */
typedef int piu_t_g_row_timers[20];
#define g_row_timers (*(piu_t_g_row_timers *)(g_piu_bss + PIU_BSS_g_row_timers))  /* 0x00ed5350 .data int[20] */
typedef int piu_t_g_draw_block;
#define g_draw_block (*(piu_t_g_draw_block *)(g_piu_bss + PIU_BSS_g_draw_block))  /* 0x00ed53a0 .data int */
typedef double piu_t_g_block_start_offset[2];
#define g_block_start_offset (*(piu_t_g_block_start_offset *)(g_piu_bss + PIU_BSS_g_block_start_offset))  /* 0x00ed53a8 .data double[2] */
/* g_mode_flags, g_p2_mode_flags are signed int: check_step_codes_p1/p2 (0x413920, 0x413b60) only compile to the original
   bytes when the variable is signed (as uint both differ by 16 bytes); every other user is identical with either. */
typedef int piu_t_g_mode_flags;
#define g_mode_flags (*(piu_t_g_mode_flags *)(g_piu_bss + PIU_BSS_g_mode_flags))  /* 0x00ed53b8 .data int */
typedef int piu_t_g_p2_mode_flags;
#define g_p2_mode_flags (*(piu_t_g_p2_mode_flags *)(g_piu_bss + PIU_BSS_g_p2_mode_flags))  /* 0x00ed53bc .data int */
typedef int piu_t_g_gauge_factor_min;
#define g_gauge_factor_min (*(piu_t_g_gauge_factor_min *)(g_piu_bss + PIU_BSS_g_gauge_factor_min))  /* 0x00ed53c0 .data int */
typedef int piu_t_g_testmode_mode_index;
#define g_testmode_mode_index (*(piu_t_g_testmode_mode_index *)(g_piu_bss + PIU_BSS_g_testmode_mode_index))  /* 0x00ed53c4 .data int */
typedef int piu_t_g_media_tick_delta;
#define g_media_tick_delta (*(piu_t_g_media_tick_delta *)(g_piu_bss + PIU_BSS_g_media_tick_delta))  /* 0x00ed53c8 .data int */
typedef byte piu_t_g_hold_active[10];
#define g_hold_active (*(piu_t_g_hold_active *)(g_piu_bss + PIU_BSS_g_hold_active))  /* 0x00ed53cc .data byte[10] */
typedef uint piu_t_g_lightmap_scroll_row;
#define g_lightmap_scroll_row (*(piu_t_g_lightmap_scroll_row *)(g_piu_bss + PIU_BSS_g_lightmap_scroll_row))  /* 0x00ed53d8 .data uint */
typedef uint piu_t_g_lightmap_row_base;
#define g_lightmap_row_base (*(piu_t_g_lightmap_row_base *)(g_piu_bss + PIU_BSS_g_lightmap_row_base))  /* 0x00ed53dc .data uint */
typedef uint piu_t_g_lightmap_scroll_row_prev;
#define g_lightmap_scroll_row_prev (*(piu_t_g_lightmap_scroll_row_prev *)(g_piu_bss + PIU_BSS_g_lightmap_scroll_row_prev))  /* 0x00ed53e0 .data uint */
typedef float piu_t_g_lightmap_row_position;
#define g_lightmap_row_position (*(piu_t_g_lightmap_row_position *)(g_piu_bss + PIU_BSS_g_lightmap_row_position))  /* 0x00ed53e4 .data float */
typedef uint piu_t_g_scroll_row;
#define g_scroll_row (*(piu_t_g_scroll_row *)(g_piu_bss + PIU_BSS_g_scroll_row))  /* 0x00ed53e8 .data uint */
typedef uint piu_t_g_judge_row_base;
#define g_judge_row_base (*(piu_t_g_judge_row_base *)(g_piu_bss + PIU_BSS_g_judge_row_base))  /* 0x00ed53ec .data uint */
typedef uint piu_t_g_scroll_row_prev;
#define g_scroll_row_prev (*(piu_t_g_scroll_row_prev *)(g_piu_bss + PIU_BSS_g_scroll_row_prev))  /* 0x00ed53f0 .data uint */
typedef float piu_t_g_draw_row_position;
#define g_draw_row_position (*(piu_t_g_draw_row_position *)(g_piu_bss + PIU_BSS_g_draw_row_position))  /* 0x00ed53f4 .data float */
typedef int piu_t_g_arrow_anim_frame;
#define g_arrow_anim_frame (*(piu_t_g_arrow_anim_frame *)(g_piu_bss + PIU_BSS_g_arrow_anim_frame))  /* 0x00ed53f8 .data int */
typedef int piu_t_g_song_select_centre_pressed;
#define g_song_select_centre_pressed (*(piu_t_g_song_select_centre_pressed *)(g_piu_bss + PIU_BSS_g_song_select_centre_pressed))  /* 0x00ed5404 .data int */
typedef char piu_t_g_title_card_name[16];
#define g_title_card_name (*(piu_t_g_title_card_name *)(g_piu_bss + PIU_BSS_g_title_card_name))  /* 0x00ed5408 .data char[16] */
typedef int piu_t_g_song_list_count;
#define g_song_list_count (*(piu_t_g_song_list_count *)(g_piu_bss + PIU_BSS_g_song_list_count))  /* 0x00ed5418 .data int */
/* 0x00ed541c is two objects, not char[20]: start_demo_play (0x416cc5, 0x416d00, 0x416d1b) only passes 0x00ed541c to
   sprintf ("%d -n -demo": at most 16 bytes for a short); 0x00ed542c is a dword of its own, zeroed in song_select_init
   (0x414012 mov [0xed542c],esi) and incremented once per frame in song_select_intro_frame (0x415512 mov eax,[..]; inc;
   0x415526 mov [..],eax). Nothing else reads it. */
typedef char piu_t_g_demo_step_args[16];
#define g_demo_step_args (*(piu_t_g_demo_step_args *)(g_piu_bss + PIU_BSS_g_demo_step_args))  /* 0x00ed541c .data char[16] */
typedef int piu_t_g_song_select_frame_counter_00ed542c;
#define g_song_select_frame_counter_00ed542c (*(piu_t_g_song_select_frame_counter_00ed542c *)(g_piu_bss + PIU_BSS_g_song_select_frame_counter_00ed542c))  /* 0x00ed542c .data int */
typedef int piu_t_g_song_select_last_beep;
#define g_song_select_last_beep (*(piu_t_g_song_select_last_beep *)(g_piu_bss + PIU_BSS_g_song_select_last_beep))  /* 0x00ed5430 .data int */
typedef StageSlot piu_t_g_song_list[200];
#define g_song_list (*(piu_t_g_song_list *)(g_piu_bss + PIU_BSS_g_song_list))  /* 0x00ed5438 .data StageSlot[200] */
typedef int piu_t_g_song_select_list_frame;
#define g_song_select_list_frame (*(piu_t_g_song_select_list_frame *)(g_piu_bss + PIU_BSS_g_song_select_list_frame))  /* 0x00ed5758 .data int */
/* g_step_code_buffer9/5/6: per-player history of the last 9/5/6 pad codes. Rows of 9, 5 and 6 bytes indexed by player
   (0x4138c6 lea [eax+eax*8+0xed575c], 0x4138e6 lea [eax+eax*4+0xed582c], 0x413906-09 player*6+0xed5860); player 2's rows are
   read at 0xed5765, 0xed5831, 0xed5866 (check_step_codes_p2). push_step_code_bufferN shifts a row by one byte (rep movsb)
   and stores the new code in its last byte; check_step_codes_p1/p2 compare a row with g_step_codes_9 (repz cmpsb, 9),
   g_step_codes_5 (5) and g_step_code_reset (6). Element signedness is not shown by any instruction. */
typedef byte piu_t_g_step_code_buffer9[2][9];
#define g_step_code_buffer9 (*(piu_t_g_step_code_buffer9 *)(g_piu_bss + PIU_BSS_g_step_code_buffer9))  /* 0x00ed575c .data byte[2][9] */
typedef char piu_t_g_song_select_run_command[64];
#define g_song_select_run_command (*(piu_t_g_song_select_run_command *)(g_piu_bss + PIU_BSS_g_song_select_run_command))  /* 0x00ed5770 .data char[64] */
typedef byte *piu_t_g_png_mem_data;  /* decode_png_from_memory 0x416ebe stores its src argument; png_read_from_memory_callback 0x417094 adds g_png_mem_pos and copies from it */
#define g_png_mem_data (*(piu_t_g_png_mem_data *)(g_piu_bss + PIU_BSS_g_png_mem_data))  /* 0x00ed57b0 .data byte * */
typedef char *piu_t_g_stage_cfg_token;  /* strtok result, stored only: stage_cfg_parse_slot 0x41334d, stage_cfg_parse_song, load_stage_cfg 0x4134e4 */
#define g_stage_cfg_token (*(piu_t_g_stage_cfg_token *)(g_piu_bss + PIU_BSS_g_stage_cfg_token))  /* 0x00ed57b8 .data char * */
typedef int piu_t_g_song_list_cursor[7];
#define g_song_list_cursor (*(piu_t_g_song_list_cursor *)(g_piu_bss + PIU_BSS_g_song_list_cursor))  /* 0x00ed57bc .data int[7] */
typedef int piu_t_g_song_select_bg_frame;
#define g_song_select_bg_frame (*(piu_t_g_song_select_bg_frame *)(g_piu_bss + PIU_BSS_g_song_select_bg_frame))  /* 0x00ed57d8 .data int */
typedef int piu_t_g_song_select_digit_textures[3];
#define g_song_select_digit_textures (*(piu_t_g_song_select_digit_textures *)(g_piu_bss + PIU_BSS_g_song_select_digit_textures))  /* 0x00ed57dc .data int[3] */
typedef char piu_t_g_title_card_path[64];  /* show_title_card (0x416e30): sprintf("TITLE\%s.PNZ") target passed to decode_file; no other reference */
#define g_title_card_path (*(piu_t_g_title_card_path *)(g_piu_bss + PIU_BSS_g_title_card_path))  /* 0x00ed57e8 .data char[64] */
typedef int piu_t_g_song_select_move_frame;
#define g_song_select_move_frame (*(piu_t_g_song_select_move_frame *)(g_piu_bss + PIU_BSS_g_song_select_move_frame))  /* 0x00ed5828 .data int */
typedef byte piu_t_g_step_code_buffer5[2][5];
#define g_step_code_buffer5 (*(piu_t_g_step_code_buffer5 *)(g_piu_bss + PIU_BSS_g_step_code_buffer5))  /* 0x00ed582c .data byte[2][5] */
typedef SongModeList piu_t_g_song_mode_lists[10];
#define g_song_mode_lists (*(piu_t_g_song_mode_lists *)(g_piu_bss + PIU_BSS_g_song_mode_lists))  /* 0x00ed5838 .data SongModeList[10] */
typedef byte piu_t_g_step_code_buffer6[2][6];
#define g_step_code_buffer6 (*(piu_t_g_step_code_buffer6 *)(g_piu_bss + PIU_BSS_g_step_code_buffer6))  /* 0x00ed5860 .data byte[2][6] */
typedef Sprite piu_t_g_difficulty_icon_sprite;
#define g_difficulty_icon_sprite (*(piu_t_g_difficulty_icon_sprite *)(g_piu_bss + PIU_BSS_g_difficulty_icon_sprite))  /* 0x00ed5870 .data Sprite */
typedef char piu_t_g_stage_cfg_line[256];  /* load_stage_cfg: the line buffer (fgets of 0xfa bytes, then strtok); no other reference */
#define g_stage_cfg_line (*(piu_t_g_stage_cfg_line *)(g_piu_bss + PIU_BSS_g_stage_cfg_line))  /* 0x00ed67a0 .data char[256] */
typedef StageSlot piu_t_g_stage_slots[450];
#define g_stage_slots (*(piu_t_g_stage_slots *)(g_piu_bss + PIU_BSS_g_stage_slots))  /* 0x00ed68a0 .data StageSlot[450] */
typedef int piu_t_g_song_preview_playing;
#define g_song_preview_playing (*(piu_t_g_song_preview_playing *)(g_piu_bss + PIU_BSS_g_song_preview_playing))  /* 0x00ed6fa8 .data int */
typedef uint piu_t_g_png_mem_pos;  /* read offset into g_png_mem_data: zeroed at 0x416eb4, += length at 0x4170c2 (dword; signedness not shown by the code) */
#define g_png_mem_pos (*(piu_t_g_png_mem_pos *)(g_piu_bss + PIU_BSS_g_png_mem_pos))  /* 0x00ed6fac .data uint */
typedef SongEntry piu_t_g_song_table[150];
#define g_song_table (*(piu_t_g_song_table *)(g_piu_bss + PIU_BSS_g_song_table))  /* 0x00ed6fb0 .data SongEntry[150] */
typedef char piu_t_g_demo_run_command[64];
#define g_demo_run_command (*(piu_t_g_demo_run_command *)(g_piu_bss + PIU_BSS_g_demo_run_command))  /* 0x00ed9c40 .data char[64] */
typedef Sprite piu_t_g_difficulty_icon_nightmare_sprite;
#define g_difficulty_icon_nightmare_sprite (*(piu_t_g_difficulty_icon_nightmare_sprite *)(g_piu_bss + PIU_BSS_g_difficulty_icon_nightmare_sprite))  /* 0x00ed9c80 .data Sprite */
typedef int piu_t_g_song_select_seconds_left;
#define g_song_select_seconds_left (*(piu_t_g_song_select_seconds_left *)(g_piu_bss + PIU_BSS_g_song_select_seconds_left))  /* 0x00edabac .data int */
typedef int piu_t_g_song_count;
#define g_song_count (*(piu_t_g_song_count *)(g_piu_bss + PIU_BSS_g_song_count))  /* 0x00edabb0 .data int */
typedef int piu_t_g_stage_slot_count;
#define g_stage_slot_count (*(piu_t_g_stage_slot_count *)(g_piu_bss + PIU_BSS_g_stage_slot_count))  /* 0x00edabb4 .data int */
typedef int piu_t_g_song_mode_list_count;
#define g_song_mode_list_count (*(piu_t_g_song_mode_list_count *)(g_piu_bss + PIU_BSS_g_song_mode_list_count))  /* 0x00edabb8 .data int */
typedef int piu_t_g_select_channel;
#define g_select_channel (*(piu_t_g_select_channel *)(g_piu_bss + PIU_BSS_g_select_channel))  /* 0x00edabbc .data int */
typedef int piu_t_g_song_select_highlight_panel;
#define g_song_select_highlight_panel (*(piu_t_g_song_select_highlight_panel *)(g_piu_bss + PIU_BSS_g_song_select_highlight_panel))  /* 0x00edabc0 .data int */
typedef int piu_t_g_wheel_scroll_direction;
#define g_wheel_scroll_direction (*(piu_t_g_wheel_scroll_direction *)(g_piu_bss + PIU_BSS_g_wheel_scroll_direction))  /* 0x00edabc4 .data int */
typedef int piu_t_g_demo_use_hard_list;
#define g_demo_use_hard_list (*(piu_t_g_demo_use_hard_list *)(g_piu_bss + PIU_BSS_g_demo_use_hard_list))  /* 0x00edabc8 .data int */
typedef int piu_t_g_setup_main_cursor;
#define g_setup_main_cursor (*(piu_t_g_setup_main_cursor *)(g_piu_bss + PIU_BSS_g_setup_main_cursor))  /* 0x00edabd4 .data int */
typedef int piu_t_g_setup_clear_cursor;
#define g_setup_clear_cursor (*(piu_t_g_setup_clear_cursor *)(g_piu_bss + PIU_BSS_g_setup_clear_cursor))  /* 0x00edabd8 .data int */
typedef int piu_t_g_setup_cursor;
#define g_setup_cursor (*(piu_t_g_setup_cursor *)(g_piu_bss + PIU_BSS_g_setup_cursor))  /* 0x00edabdc .data int */
typedef char piu_t_g_statistics_order[80];
#define g_statistics_order (*(piu_t_g_statistics_order *)(g_piu_bss + PIU_BSS_g_statistics_order))  /* 0x00edabe0 .data char[80] */
typedef int piu_t_g_setup_page;
#define g_setup_page (*(piu_t_g_setup_page *)(g_piu_bss + PIU_BSS_g_setup_page))  /* 0x00edac30 .data int */
typedef int piu_t_g_setup_text_english;
#define g_setup_text_english (*(piu_t_g_setup_text_english *)(g_piu_bss + PIU_BSS_g_setup_text_english))  /* 0x00edac34 .data int */
typedef char piu_t_g_eeprom_test_readback[64];
#define g_eeprom_test_readback (*(piu_t_g_eeprom_test_readback *)(g_piu_bss + PIU_BSS_g_eeprom_test_readback))  /* 0x00edac38 .data char[64] */
typedef EepromImage piu_t_g_eeprom_image;
#define g_eeprom_image (*(piu_t_g_eeprom_image *)(g_piu_bss + PIU_BSS_g_eeprom_image))  /* 0x00edac78 .data EepromImage */
typedef int piu_t_g_setup_lock_ok_count;
#define g_setup_lock_ok_count (*(piu_t_g_setup_lock_ok_count *)(g_piu_bss + PIU_BSS_g_setup_lock_ok_count))  /* 0x00edb47c .data int */
typedef int piu_t_g_setup_lock_err_count;
#define g_setup_lock_err_count (*(piu_t_g_setup_lock_err_count *)(g_piu_bss + PIU_BSS_g_setup_lock_err_count))  /* 0x00edb480 .data int */
typedef int piu_t_g_setup_eeprom_test_done;
#define g_setup_eeprom_test_done (*(piu_t_g_setup_eeprom_test_done *)(g_piu_bss + PIU_BSS_g_setup_eeprom_test_done))  /* 0x00edb484 .data int */
typedef uint piu_t_g_setup_io_test_frame;
#define g_setup_io_test_frame (*(piu_t_g_setup_io_test_frame *)(g_piu_bss + PIU_BSS_g_setup_io_test_frame))  /* 0x00edb488 .data uint */
typedef STXBlock piu_t_g_stx_light_blocks[50][10];  /* [block][sub-block]: strides 0x550 and 0x88 (free_step_data 0x419685/0x419692) */
#define g_stx_light_blocks (*(piu_t_g_stx_light_blocks *)(g_piu_bss + PIU_BSS_g_stx_light_blocks))  /* 0x00edb490 .data STXBlock[50][10] */
typedef int piu_t_g_stx_light_block_counts[50];
#define g_stx_light_block_counts (*(piu_t_g_stx_light_block_counts *)(g_piu_bss + PIU_BSS_g_stx_light_block_counts))  /* 0x00eebe30 .data int[50] */
typedef STXHeader piu_t_g_stx_header;
#define g_stx_header (*(piu_t_g_stx_header *)(g_piu_bss + PIU_BSS_g_stx_header))  /* 0x00eebef8 .data STXHeader */
typedef byte piu_t_g_stx_chart_first4[4];  /* load_stx_step_file 0x419207: fread(,1,4,) at the start of a chart section; never read */
#define g_stx_chart_first4 (*(piu_t_g_stx_chart_first4 *)(g_piu_bss + PIU_BSS_g_stx_chart_first4))  /* 0x00eec018 .data byte[4] */
typedef STXBlock piu_t_g_stx_blocks[50][10];  /* [block][sub-block]: strides 0x550 and 0x88 (free_step_data 0x419637/0x419644) */
#define g_stx_blocks (*(piu_t_g_stx_blocks *)(g_piu_bss + PIU_BSS_g_stx_blocks))  /* 0x00eec020 .data STXBlock[50][10] */
typedef int piu_t_g_stx_block_counts[50];
#define g_stx_block_counts (*(piu_t_g_stx_block_counts *)(g_piu_bss + PIU_BSS_g_stx_block_counts))  /* 0x00efc9c0 .data int[50] */
typedef int piu_t_g_stx_packed_size;
#define g_stx_packed_size (*(piu_t_g_stx_packed_size *)(g_piu_bss + PIU_BSS_g_stx_packed_size))  /* 0x00efca88 .data int */
typedef uint piu_t_g_stx_unpacked_size;  /* load_stx_step_file: set to 0x200000 and passed by address as uncompress's destLen (push 0xefca8c at 0x419287, 0x41948a) */
#define g_stx_unpacked_size (*(piu_t_g_stx_unpacked_size *)(g_piu_bss + PIU_BSS_g_stx_unpacked_size))  /* 0x00efca8c .data uint */
typedef byte piu_t_g_tm_palette[768];
#define g_tm_palette (*(piu_t_g_tm_palette *)(g_piu_bss + PIU_BSS_g_tm_palette))  /* 0x00efca90 .data byte[768] */
typedef int piu_t_g_tm_png_res_handle;
#define g_tm_png_res_handle (*(piu_t_g_tm_png_res_handle *)(g_piu_bss + PIU_BSS_g_tm_png_res_handle))  /* 0x00efcd90 .data int */
typedef char *piu_t_g_spr_token;  /* strtok result, stored only: spr_parse_frame_line 0x41a54a.. `mov ds:0xefcd94,eax` after call strtok */
#define g_spr_token (*(piu_t_g_spr_token *)(g_piu_bss + PIU_BSS_g_spr_token))  /* 0x00efcd94 .data char * */
typedef TextureSlot piu_t_g_tm_slots[128];
#define g_tm_slots (*(piu_t_g_tm_slots *)(g_piu_bss + PIU_BSS_g_tm_slots))  /* 0x00efd198 .data TextureSlot[128] */
typedef char piu_t_g_sp2_line[256];  /* sp_load_sp2: the line buffer (res_fgets of 0xfa bytes, then strtok); its address is also the end bound of the g_tm_slots loop in tm_find_texture */
#define g_sp2_line (*(piu_t_g_sp2_line *)(g_piu_bss + PIU_BSS_g_sp2_line))  /* 0x00efeb98 .data char[256] */
typedef int piu_t_g_tm_paletted_supported;
#define g_tm_paletted_supported (*(piu_t_g_tm_paletted_supported *)(g_piu_bss + PIU_BSS_g_tm_paletted_supported))  /* 0x00efec98 .data int */
typedef int piu_t_g_tm_full_count;
#define g_tm_full_count (*(piu_t_g_tm_full_count *)(g_piu_bss + PIU_BSS_g_tm_full_count))  /* 0x00efec9c .data int */
typedef int piu_t_g_tm_load_count;
#define g_tm_load_count (*(piu_t_g_tm_load_count *)(g_piu_bss + PIU_BSS_g_tm_load_count))  /* 0x00efeca0 .data int */
/* 0x40000 bytes up to the next global. tm_decode_png_from_res points the PNG row pointers into it (0x419d9d) and
   tm_load_texture passes it to glTexImage2D as the pixels (0x419956); bga_parse_legacy and bga_parse_bga2 also use it
   as the sink for the events past 300 of a layer (0x40359d, 0x40375f). */
typedef byte piu_t_g_tm_pixel_buffer[262144];
#define g_tm_pixel_buffer (*(piu_t_g_tm_pixel_buffer *)(g_piu_bss + PIU_BSS_g_tm_pixel_buffer))  /* 0x00efeca8 .data byte[262144] */
typedef uint piu_t_g_tm_init_write_only_0;  /* one reference: tm_init stores 0 (0x419729); never read, meaning unproven */
#define g_tm_init_write_only_0 (*(piu_t_g_tm_init_write_only_0 *)(g_piu_bss + PIU_BSS_g_tm_init_write_only_0))  /* 0x00f3eca8 .data uint */
typedef char piu_t_g_spr_texture_name[64];  /* one reference: spr_parse_frame_line passes it to tm_get_texture_info as the name output (strncpy of 0x20 bytes); never read */
#define g_spr_texture_name (*(piu_t_g_spr_texture_name *)(g_piu_bss + PIU_BSS_g_spr_texture_name))  /* 0x00f3ecb0 .data char[64] */
typedef char piu_t_g_spr_line[256];  /* sp_load_spr: the line buffer (res_fgets of 0xfa bytes, then strtok); no other reference */
#define g_spr_line (*(piu_t_g_spr_line *)(g_piu_bss + PIU_BSS_g_spr_line))  /* 0x00f3ecf0 .data char[256] */
typedef int piu_t_g_tm_load_tag;
#define g_tm_load_tag (*(piu_t_g_tm_load_tag *)(g_piu_bss + PIU_BSS_g_tm_load_tag))  /* 0x00f3edf0 .data int */
typedef char piu_t_g_tm_png_path[64];  /* tm_decode_png_from_res: strncpy of the texture name (0x3c), extension replaced by ".PNG", passed to res_fopen; no other reference */
#define g_tm_png_path (*(piu_t_g_tm_png_path *)(g_piu_bss + PIU_BSS_g_tm_png_path))  /* 0x00f3edf8 .data char[64] */
typedef int piu_t_g_tm_wrap_mode;
#define g_tm_wrap_mode (*(piu_t_g_tm_wrap_mode *)(g_piu_bss + PIU_BSS_g_tm_wrap_mode))  /* 0x00f3ee38 .data int */
typedef GlColorTableFn *piu_t_g_glColorTable;
#define g_glColorTable (*(piu_t_g_glColorTable *)(g_piu_bss + PIU_BSS_g_glColorTable))  /* 0x00f3ee3c .data GlColorTableFn * */
typedef uint piu_t_g_input_released;
#define g_input_released (*(piu_t_g_input_released *)(g_piu_bss + PIU_BSS_g_input_released))  /* 0x00f3ee5c .data uint */
typedef OutPortWords piu_t_g_ccfl_cmd;
#define g_ccfl_cmd (*(piu_t_g_ccfl_cmd *)(g_piu_bss + PIU_BSS_g_ccfl_cmd))  /* 0x00f3ee60 .data OutPortWords */
typedef PadSensorBits piu_t_g_p1_sensor;
#define g_p1_sensor (*(piu_t_g_p1_sensor *)(g_piu_bss + PIU_BSS_g_p1_sensor))  /* 0x00f3ee64 .data PadSensorBits */
typedef uint piu_t_g_input_held;
#define g_input_held (*(piu_t_g_input_held *)(g_piu_bss + PIU_BSS_g_input_held))  /* 0x00f3ee68 .data uint */
typedef PadSensorBits piu_t_g_p2_sensor;
#define g_p2_sensor (*(piu_t_g_p2_sensor *)(g_piu_bss + PIU_BSS_g_p2_sensor))  /* 0x00f3ee6c .data PadSensorBits */
typedef uint piu_t_g_input_held_prev;
#define g_input_held_prev (*(piu_t_g_input_held_prev *)(g_piu_bss + PIU_BSS_g_input_held_prev))  /* 0x00f3ee70 .data uint */
typedef uint piu_t_g_input_pressed;
#define g_input_pressed (*(piu_t_g_input_pressed *)(g_piu_bss + PIU_BSS_g_input_pressed))  /* 0x00f3ee74 .data uint */
typedef uint piu_t_g_sensor_scan_phase;
#define g_sensor_scan_phase (*(piu_t_g_sensor_scan_phase *)(g_piu_bss + PIU_BSS_g_sensor_scan_phase))  /* 0x00f3ee78 .data uint */
typedef ushort piu_t_g_coin1_switch_prev;
#define g_coin1_switch_prev (*(piu_t_g_coin1_switch_prev *)(g_piu_bss + PIU_BSS_g_coin1_switch_prev))  /* 0x00f3ee7c .data ushort */
typedef ushort piu_t_g_coin2_switch_prev;
#define g_coin2_switch_prev (*(piu_t_g_coin2_switch_prev *)(g_piu_bss + PIU_BSS_g_coin2_switch_prev))  /* 0x00f3ee7e .data ushort */
typedef IDirectSoundBuffer *piu_t_g_wave_sound_buffers[35];
#define g_wave_sound_buffers (*(piu_t_g_wave_sound_buffers *)(g_piu_bss + PIU_BSS_g_wave_sound_buffers))  /* 0x00f3ee80 .data IDirectSoundBuffer *[35] */
typedef IDirectSound *piu_t_g_direct_sound;
#define g_direct_sound (*(piu_t_g_direct_sound *)(g_piu_bss + PIU_BSS_g_direct_sound))  /* 0x00f3ef0c .data IDirectSound * */
typedef int piu_t_g_window_width;
#define g_window_width (*(piu_t_g_window_width *)(g_piu_bss + PIU_BSS_g_window_width))  /* 0x00f3ef10 .data int */
typedef int piu_t_g_window_height;
#define g_window_height (*(piu_t_g_window_height *)(g_piu_bss + PIU_BSS_g_window_height))  /* 0x00f3ef14 .data int */
typedef HDC piu_t_g_main_hdc;
#define g_main_hdc (*(piu_t_g_main_hdc *)(g_piu_bss + PIU_BSS_g_main_hdc))  /* 0x00f3ef18 .data HDC */
typedef HGLRC piu_t_g_gl_render_context;
#define g_gl_render_context (*(piu_t_g_gl_render_context *)(g_piu_bss + PIU_BSS_g_gl_render_context))  /* 0x00f3ef1c .data HGLRC */
typedef byte piu_t_g_pixel_format_template_init_guard;
#define g_pixel_format_template_init_guard (*(piu_t_g_pixel_format_template_init_guard *)(g_piu_bss + PIU_BSS_g_pixel_format_template_init_guard))  /* 0x00f3ef20 .data byte */
typedef HANDLE piu_t_g_giveio_handle;
#define g_giveio_handle (*(piu_t_g_giveio_handle *)(g_piu_bss + PIU_BSS_g_giveio_handle))  /* 0x00f3ef24 .data HANDLE */
typedef byte piu_t_g_lockchip_test_challenge[32];
#define g_lockchip_test_challenge (*(piu_t_g_lockchip_test_challenge *)(g_piu_bss + PIU_BSS_g_lockchip_test_challenge))  /* 0x00f3ef48 .data byte[32] */
typedef byte piu_t_g_lockchip_test_response[32];
#define g_lockchip_test_response (*(piu_t_g_lockchip_test_response *)(g_piu_bss + PIU_BSS_g_lockchip_test_response))  /* 0x00f3ef68 .data byte[32] */
typedef int piu_t_g_lockchip_test_fail_count;
#define g_lockchip_test_fail_count (*(piu_t_g_lockchip_test_fail_count *)(g_piu_bss + PIU_BSS_g_lockchip_test_fail_count))  /* 0x00f3efa8 .data int */
typedef int piu_t_g_lockchip_test_pass_count;
#define g_lockchip_test_pass_count (*(piu_t_g_lockchip_test_pass_count *)(g_piu_bss + PIU_BSS_g_lockchip_test_pass_count))  /* 0x00f3efac .data int */
typedef uint piu_t_g_lockchip_test_count;
#define g_lockchip_test_count (*(piu_t_g_lockchip_test_count *)(g_piu_bss + PIU_BSS_g_lockchip_test_count))  /* 0x00f3efb0 .data uint */
typedef byte piu_t_g_decode_key_stream[1024];
#define g_decode_key_stream (*(piu_t_g_decode_key_stream *)(g_piu_bss + PIU_BSS_g_decode_key_stream))  /* 0x00f3efb8 .data byte[1024] */
typedef int piu_t_g_music_sync_tick;  /* open_music_via_temp_file stores 0 (0x41d39a); sync_media_tick_from_position stores position * 240 - 13 (or 0) and passes the same value to set_media_tick (0x41d4af, 0x41d4c5); never loaded back */
#define g_music_sync_tick (*(piu_t_g_music_sync_tick *)(g_piu_bss + PIU_BSS_g_music_sync_tick))  /* 0x00f3f3b8 .data int */
typedef byte piu_t_g_decode_key_block[1024];
#define g_decode_key_block (*(piu_t_g_decode_key_block *)(g_piu_bss + PIU_BSS_g_decode_key_block))  /* 0x00f3f3c0 .data byte[1024] */
typedef byte piu_t_g_scratch_buffer[1048576];  /* 1 MiB up to g_unpack_buffer; show_fullscreen_rgb_640x480 fills 640*480*3 bytes of it (last row first: 0x416d59 `mov ebp,0x1020040` = base + 479*1920) */
#define g_scratch_buffer (*(piu_t_g_scratch_buffer *)(g_piu_bss + PIU_BSS_g_scratch_buffer))  /* 0x00f3f7c0 .data byte[1048576] */
typedef byte piu_t_g_unpack_buffer[2097152];
#define g_unpack_buffer (*(piu_t_g_unpack_buffer *)(g_piu_bss + PIU_BSS_g_unpack_buffer))  /* 0x0103f7c0 .data byte[2097152] */
typedef char piu_t_g_audio_aud_path[32];  /* open_audio_aud (0x41d4e0): sprintf("AUDIO\%03d.AUD") target; no other reference */
#define g_audio_aud_path (*(piu_t_g_audio_aud_path *)(g_piu_bss + PIU_BSS_g_audio_aud_path))  /* 0x012ff7e0 .data char[32] */
typedef MediaPlayer *piu_t_g_media_player;
#define g_media_player (*(piu_t_g_media_player *)(g_piu_bss + PIU_BSS_g_media_player))  /* 0x012ff800 .data MediaPlayer * */
typedef char piu_t_g_audio_d_aud_path[36];  /* open_audio_d_aud (0x41d510): sprintf("AUDIO\D%03d.AUD") target; no other reference */
#define g_audio_d_aud_path (*(piu_t_g_audio_d_aud_path *)(g_piu_bss + PIU_BSS_g_audio_d_aud_path))  /* 0x012ff804 .data char[36] */
typedef ExFileHeader piu_t_g_ex_file_header;
#define g_ex_file_header (*(piu_t_g_ex_file_header *)(g_piu_bss + PIU_BSS_g_ex_file_header))  /* 0x012ff828 .data ExFileHeader */
typedef _OVERLAPPED piu_t_g_ovr_overlapped;
#define g_ovr_overlapped (*(piu_t_g_ovr_overlapped *)(g_piu_bss + PIU_BSS_g_ovr_overlapped))  /* 0x012ff874 .data _OVERLAPPED */
typedef ExFileHandle piu_t_g_ex_file_handles[10];
#define g_ex_file_handles (*(piu_t_g_ex_file_handles *)(g_piu_bss + PIU_BSS_g_ex_file_handles))  /* 0x012ff888 .data ExFileHandle[10] */
typedef ExFileEntry piu_t_g_ex_file_entries[1000];
#define g_ex_file_entries (*(piu_t_g_ex_file_entries *)(g_piu_bss + PIU_BSS_g_ex_file_entries))  /* 0x012ff8d8 .data ExFileEntry[1000] */
typedef ResHandle piu_t_g_res_handles[4];
#define g_res_handles (*(piu_t_g_res_handles *)(g_piu_bss + PIU_BSS_g_res_handles))  /* 0x01309518 .data ResHandle[4] */
typedef ResPack piu_t_g_res_pack;
#define g_res_pack (*(piu_t_g_res_pack *)(g_piu_bss + PIU_BSS_g_res_pack))  /* 0x01309568 .data ResPack */
typedef intptr_t piu_t_g_ex_file_handle;  /* rebuild: holds a pointer */
#define g_ex_file_handle (*(piu_t_g_ex_file_handle *)(g_piu_bss + PIU_BSS_g_ex_file_handle))  /* 0x01314588 .data int */
typedef HINSTANCE piu_t_g_main_hinstance;
#define g_main_hinstance (*(piu_t_g_main_hinstance *)(g_piu_bss + PIU_BSS_g_main_hinstance))  /* 0x01314590 .data HINSTANCE */
typedef char piu_t_g_window_title[260];
#define g_window_title (*(piu_t_g_window_title *)(g_piu_bss + PIU_BSS_g_window_title))  /* 0x01314598 .data char[260] */
typedef HWND piu_t_g_main_hwnd;
#define g_main_hwnd (*(piu_t_g_main_hwnd *)(g_piu_bss + PIU_BSS_g_main_hwnd))  /* 0x0131469c .data HWND */
typedef uint piu_t_g_mm_timer_last_tick240;
#define g_mm_timer_last_tick240 (*(piu_t_g_mm_timer_last_tick240 *)(g_piu_bss + PIU_BSS_g_mm_timer_last_tick240))  /* 0x013146a0 .data uint */
typedef char piu_t_lpPathName_013146a8[260];
#define lpPathName_013146a8 (*(piu_t_lpPathName_013146a8 *)(g_piu_bss + PIU_BSS_lpPathName_013146a8))  /* 0x013146a8 .data char[260] */
typedef int piu_t_g_kb_p1_step_pressed[10];
#define g_kb_p1_step_pressed (*(piu_t_g_kb_p1_step_pressed *)(g_piu_bss + PIU_BSS_g_kb_p1_step_pressed))  /* 0x013147ac .data int[10] */
typedef int piu_t_g_kb_p2_step_pressed[10];
#define g_kb_p2_step_pressed (*(piu_t_g_kb_p2_step_pressed *)(g_piu_bss + PIU_BSS_g_kb_p2_step_pressed))  /* 0x013147d4 .data int[10] */
typedef uint piu_t_g_mm_timer_id;
#define g_mm_timer_id (*(piu_t_g_mm_timer_id *)(g_piu_bss + PIU_BSS_g_mm_timer_id))  /* 0x013147fc .data uint */
typedef byte piu_t_g_kb_p1_step_held[10];
#define g_kb_p1_step_held (*(piu_t_g_kb_p1_step_held *)(g_piu_bss + PIU_BSS_g_kb_p1_step_held))  /* 0x01314800 .data byte[10] */
typedef byte piu_t_g_kb_p2_step_held[10];
#define g_kb_p2_step_held (*(piu_t_g_kb_p2_step_held *)(g_piu_bss + PIU_BSS_g_kb_p2_step_held))  /* 0x0131480c .data byte[10] */
typedef int piu_t_g_window_active;
#define g_window_active (*(piu_t_g_window_active *)(g_piu_bss + PIU_BSS_g_window_active))  /* 0x01314818 .data int */
typedef uint piu_t_g_mm_timer_ms_count;
#define g_mm_timer_ms_count (*(piu_t_g_mm_timer_ms_count *)(g_piu_bss + PIU_BSS_g_mm_timer_ms_count))  /* 0x0131481c .data uint */

/* ---- BSS layout ---- */
/* Offsets of the BSS globals in g_piu_bss (tools/header_layout.py): each
   follows the previous one by sizeof(its type) plus the original gap. With
   4-byte pointers these are the original offsets (asserted); with 8-byte
   pointers each global is aligned to its type. */
#define PIU_BSS_PLACE(x, t) (PIU_32BIT ? (x) : \
    (((x) + (int)_Alignof(t) - 1) / (int)_Alignof(t) * (int)_Alignof(t)))
enum {
  PIU_BSS_g_vsl_material_used = 0x7f1d0,
  PIU_BSS_g_vsl_material_slots = PIU_BSS_PLACE(PIU_BSS_g_vsl_material_used + (int)sizeof(piu_t_g_vsl_material_used) + (0), piu_t_g_vsl_material_slots),
  PIU_BSS_g_sgl_material_names = PIU_BSS_PLACE(PIU_BSS_g_vsl_material_slots + (int)sizeof(piu_t_g_vsl_material_slots) + (16), piu_t_g_sgl_material_names),
  PIU_BSS_g_sgl_materials = PIU_BSS_PLACE(PIU_BSS_g_sgl_material_names + (int)sizeof(piu_t_g_sgl_material_names) + (0), piu_t_g_sgl_materials),
  PIU_BSS_g_sgl_material_used = PIU_BSS_PLACE(PIU_BSS_g_sgl_materials + (int)sizeof(piu_t_g_sgl_materials) + (0), piu_t_g_sgl_material_used),
  PIU_BSS_g_sgl_material_count = PIU_BSS_PLACE(PIU_BSS_g_sgl_material_used + (int)sizeof(piu_t_g_sgl_material_used) + (0), piu_t_g_sgl_material_count),
  PIU_BSS_g_sgl_registry_color_count = PIU_BSS_PLACE(PIU_BSS_g_sgl_material_count + (int)sizeof(piu_t_g_sgl_material_count) + (16), piu_t_g_sgl_registry_color_count),
  PIU_BSS_g_sgl_internalformat_override = PIU_BSS_PLACE(PIU_BSS_g_sgl_registry_color_count + (int)sizeof(piu_t_g_sgl_registry_color_count) + (0), piu_t_g_sgl_internalformat_override),
  PIU_BSS_g_sgl_internalformat_override_enable = PIU_BSS_PLACE(PIU_BSS_g_sgl_internalformat_override + (int)sizeof(piu_t_g_sgl_internalformat_override) + (0), piu_t_g_sgl_internalformat_override_enable),
  PIU_BSS_g_sgl_registry_alpha_files = PIU_BSS_PLACE(PIU_BSS_g_sgl_internalformat_override_enable + (int)sizeof(piu_t_g_sgl_internalformat_override_enable) + (0), piu_t_g_sgl_registry_alpha_files),
  PIU_BSS_g_sgl_texture_alpha_names = PIU_BSS_PLACE(PIU_BSS_g_sgl_registry_alpha_files + (int)sizeof(piu_t_g_sgl_registry_alpha_files) + (0), piu_t_g_sgl_texture_alpha_names),
  PIU_BSS_g_sgl_texture_count = PIU_BSS_PLACE(PIU_BSS_g_sgl_texture_alpha_names + (int)sizeof(piu_t_g_sgl_texture_alpha_names) + (0), piu_t_g_sgl_texture_count),
  PIU_BSS_g_sgl_png_ex_file = PIU_BSS_PLACE(PIU_BSS_g_sgl_texture_count + (int)sizeof(piu_t_g_sgl_texture_count) + (0), piu_t_g_sgl_png_ex_file),
  PIU_BSS_g_sgl_texture_color_names = PIU_BSS_PLACE(PIU_BSS_g_sgl_png_ex_file + (int)sizeof(piu_t_g_sgl_png_ex_file) + (0), piu_t_g_sgl_texture_color_names),
  PIU_BSS_g_sgl_registry_color_files = PIU_BSS_PLACE(PIU_BSS_g_sgl_texture_color_names + (int)sizeof(piu_t_g_sgl_texture_color_names) + (0), piu_t_g_sgl_registry_color_files),
  PIU_BSS_g_sgl_registry_alpha_count = PIU_BSS_PLACE(PIU_BSS_g_sgl_registry_color_files + (int)sizeof(piu_t_g_sgl_registry_color_files) + (0), piu_t_g_sgl_registry_alpha_count),
  PIU_BSS_g_sgl_texture_gl_ids = PIU_BSS_PLACE(PIU_BSS_g_sgl_registry_alpha_count + (int)sizeof(piu_t_g_sgl_registry_alpha_count) + (4), piu_t_g_sgl_texture_gl_ids),
  PIU_BSS_g_sgl_images = PIU_BSS_PLACE(PIU_BSS_g_sgl_texture_gl_ids + (int)sizeof(piu_t_g_sgl_texture_gl_ids) + (8), piu_t_g_sgl_images),
  PIU_BSS_g_sgl_texture_refcount = PIU_BSS_PLACE(PIU_BSS_g_sgl_images + (int)sizeof(piu_t_g_sgl_images) + (0), piu_t_g_sgl_texture_refcount),
  PIU_BSS_g_split_path_field_lengths = PIU_BSS_PLACE(PIU_BSS_g_sgl_texture_refcount + (int)sizeof(piu_t_g_sgl_texture_refcount) + (16392), piu_t_g_split_path_field_lengths),
  PIU_BSS_g_split_path_fields = PIU_BSS_PLACE(PIU_BSS_g_split_path_field_lengths + (int)sizeof(piu_t_g_split_path_field_lengths) + (32776), piu_t_g_split_path_fields),
  PIU_BSS_g_vsl_models = PIU_BSS_PLACE(PIU_BSS_g_split_path_fields + (int)sizeof(piu_t_g_split_path_fields) + (1264), piu_t_g_vsl_models),
  PIU_BSS_g_vsl_scene_frame_count = PIU_BSS_PLACE(PIU_BSS_g_vsl_models + (int)sizeof(piu_t_g_vsl_models) + (24), piu_t_g_vsl_scene_frame_count),
  PIU_BSS_g_vsl_scene_frames = PIU_BSS_PLACE(PIU_BSS_g_vsl_scene_frame_count + (int)sizeof(piu_t_g_vsl_scene_frame_count) + (4), piu_t_g_vsl_scene_frames),
  PIU_BSS_g_vsl_model_count = PIU_BSS_PLACE(PIU_BSS_g_vsl_scene_frames + (int)sizeof(piu_t_g_vsl_scene_frames) + (0), piu_t_g_vsl_model_count),
  PIU_BSS_g_bga_file_name = PIU_BSS_PLACE(PIU_BSS_g_vsl_model_count + (int)sizeof(piu_t_g_vsl_model_count) + (4), piu_t_g_bga_file_name),
  PIU_BSS_g_bga_file_magic = PIU_BSS_PLACE(PIU_BSS_g_bga_file_name + (int)sizeof(piu_t_g_bga_file_name) + (0), piu_t_g_bga_file_magic),
  PIU_BSS_g_attract_cycle_index = PIU_BSS_PLACE(PIU_BSS_g_bga_file_magic + (int)sizeof(piu_t_g_bga_file_magic) + (4), piu_t_g_attract_cycle_index),
  PIU_BSS_g_bga_result = PIU_BSS_PLACE(PIU_BSS_g_attract_cycle_index + (int)sizeof(piu_t_g_attract_cycle_index) + (1157868), piu_t_g_bga_result),
  PIU_BSS_g_bga_scene = PIU_BSS_PLACE(PIU_BSS_g_bga_result + (int)sizeof(piu_t_g_bga_result) + (4), piu_t_g_bga_scene),
  PIU_BSS_g_credit_display_frame_counter = PIU_BSS_PLACE(PIU_BSS_g_bga_scene + (int)sizeof(piu_t_g_bga_scene) + (0), piu_t_g_credit_display_frame_counter),
  PIU_BSS_g_sprite_arrow545 = PIU_BSS_PLACE(PIU_BSS_g_credit_display_frame_counter + (int)sizeof(piu_t_g_credit_display_frame_counter) + (0), piu_t_g_sprite_arrow545),
  PIU_BSS_g_sprite_arrow542 = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrow545 + (int)sizeof(piu_t_g_sprite_arrow545) + (4), piu_t_g_sprite_arrow542),
  PIU_BSS_g_sprite_arrow544 = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrow542 + (int)sizeof(piu_t_g_sprite_arrow542) + (4), piu_t_g_sprite_arrow544),
  PIU_BSS_g_sprite_arrow541 = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrow544 + (int)sizeof(piu_t_g_sprite_arrow544) + (4), piu_t_g_sprite_arrow541),
  PIU_BSS_g_sprite_arrow543 = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrow541 + (int)sizeof(piu_t_g_sprite_arrow541) + (4), piu_t_g_sprite_arrow543),
  PIU_BSS_g_start_directory = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrow543 + (int)sizeof(piu_t_g_sprite_arrow543) + (4), piu_t_g_start_directory),
  PIU_BSS_g_last_frame_tick240 = PIU_BSS_PLACE(PIU_BSS_g_start_directory + (int)sizeof(piu_t_g_start_directory) + (12), piu_t_g_last_frame_tick240),
  PIU_BSS_g_sprite_01 = PIU_BSS_PLACE(PIU_BSS_g_last_frame_tick240 + (int)sizeof(piu_t_g_last_frame_tick240) + (0), piu_t_g_sprite_01),
  PIU_BSS_g_sprite_02 = PIU_BSS_PLACE(PIU_BSS_g_sprite_01 + (int)sizeof(piu_t_g_sprite_01) + (0), piu_t_g_sprite_02),
  PIU_BSS_g_sprite_w03 = PIU_BSS_PLACE(PIU_BSS_g_sprite_02 + (int)sizeof(piu_t_g_sprite_02) + (0), piu_t_g_sprite_w03),
  PIU_BSS_g_sprite_w04 = PIU_BSS_PLACE(PIU_BSS_g_sprite_w03 + (int)sizeof(piu_t_g_sprite_w03) + (0), piu_t_g_sprite_w04),
  PIU_BSS_g_sprite_03 = PIU_BSS_PLACE(PIU_BSS_g_sprite_w04 + (int)sizeof(piu_t_g_sprite_w04) + (0), piu_t_g_sprite_03),
  PIU_BSS_g_sprite_04 = PIU_BSS_PLACE(PIU_BSS_g_sprite_03 + (int)sizeof(piu_t_g_sprite_03) + (0), piu_t_g_sprite_04),
  PIU_BSS_g_sprite_05 = PIU_BSS_PLACE(PIU_BSS_g_sprite_04 + (int)sizeof(piu_t_g_sprite_04) + (0), piu_t_g_sprite_05),
  PIU_BSS_g_sprite_w05 = PIU_BSS_PLACE(PIU_BSS_g_sprite_05 + (int)sizeof(piu_t_g_sprite_05) + (0), piu_t_g_sprite_w05),
  PIU_BSS_g_frame_count = PIU_BSS_PLACE(PIU_BSS_g_sprite_w05 + (int)sizeof(piu_t_g_sprite_w05) + (0), piu_t_g_frame_count),
  PIU_BSS_g_piukey_scancodes = PIU_BSS_PLACE(PIU_BSS_g_frame_count + (int)sizeof(piu_t_g_frame_count) + (0), piu_t_g_piukey_scancodes),
  PIU_BSS_g_file_read_timeout_count = PIU_BSS_PLACE(PIU_BSS_g_piukey_scancodes + (int)sizeof(piu_t_g_piukey_scancodes) + (2), piu_t_g_file_read_timeout_count),
  PIU_BSS_g_key_char = PIU_BSS_PLACE(PIU_BSS_g_file_read_timeout_count + (int)sizeof(piu_t_g_file_read_timeout_count) + (0), piu_t_g_key_char),
  PIU_BSS_g_dir_change_path = PIU_BSS_PLACE(PIU_BSS_g_key_char + (int)sizeof(piu_t_g_key_char) + (0), piu_t_g_dir_change_path),
  PIU_BSS_g_sprite_hd01 = PIU_BSS_PLACE(PIU_BSS_g_dir_change_path + (int)sizeof(piu_t_g_dir_change_path) + (1157864), piu_t_g_sprite_hd01),
  PIU_BSS_g_sprite_hd02 = PIU_BSS_PLACE(PIU_BSS_g_sprite_hd01 + (int)sizeof(piu_t_g_sprite_hd01) + (0), piu_t_g_sprite_hd02),
  PIU_BSS_g_sprite_hd03 = PIU_BSS_PLACE(PIU_BSS_g_sprite_hd02 + (int)sizeof(piu_t_g_sprite_hd02) + (0), piu_t_g_sprite_hd03),
  PIU_BSS_g_sprite_hd05 = PIU_BSS_PLACE(PIU_BSS_g_sprite_hd03 + (int)sizeof(piu_t_g_sprite_hd03) + (0), piu_t_g_sprite_hd05),
  PIU_BSS_g_bga_stage_transition = PIU_BSS_PLACE(PIU_BSS_g_sprite_hd05 + (int)sizeof(piu_t_g_sprite_hd05) + (0), piu_t_g_bga_stage_transition),
  PIU_BSS_g_bga_song_select = PIU_BSS_PLACE(PIU_BSS_g_bga_stage_transition + (int)sizeof(piu_t_g_bga_stage_transition) + (4), piu_t_g_bga_song_select),
  PIU_BSS_g_demo_song_counter = PIU_BSS_PLACE(PIU_BSS_g_bga_song_select + (int)sizeof(piu_t_g_bga_song_select) + (1157864), piu_t_g_demo_song_counter),
  PIU_BSS_g_sprite_w01 = PIU_BSS_PLACE(PIU_BSS_g_demo_song_counter + (int)sizeof(piu_t_g_demo_song_counter) + (0), piu_t_g_sprite_w01),
  PIU_BSS_g_sprite_w02 = PIU_BSS_PLACE(PIU_BSS_g_sprite_w01 + (int)sizeof(piu_t_g_sprite_w01) + (0), piu_t_g_sprite_w02),
  PIU_BSS_g_post_display_value = PIU_BSS_PLACE(PIU_BSS_g_sprite_w02 + (int)sizeof(piu_t_g_sprite_w02) + (0), piu_t_g_post_display_value),
  PIU_BSS_g_sprite_arrowetc = PIU_BSS_PLACE(PIU_BSS_g_post_display_value + (int)sizeof(piu_t_g_post_display_value) + (7), piu_t_g_sprite_arrowetc),
  PIU_BSS_g_sprite_bt_mc01 = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrowetc + (int)sizeof(piu_t_g_sprite_arrowetc) + (4), piu_t_g_sprite_bt_mc01),
  PIU_BSS_g_sprite_bt_mc02 = PIU_BSS_PLACE(PIU_BSS_g_sprite_bt_mc01 + (int)sizeof(piu_t_g_sprite_bt_mc01) + (0), piu_t_g_sprite_bt_mc02),
  PIU_BSS_g_coin2_poll_result = PIU_BSS_PLACE(PIU_BSS_g_sprite_bt_mc02 + (int)sizeof(piu_t_g_sprite_bt_mc02) + (0), piu_t_g_coin2_poll_result),
  PIU_BSS_g_uptime_seconds = PIU_BSS_PLACE(PIU_BSS_g_coin2_poll_result + (int)sizeof(piu_t_g_coin2_poll_result) + (0), piu_t_g_uptime_seconds),
  PIU_BSS_g_coin1_poll_result = PIU_BSS_PLACE(PIU_BSS_g_uptime_seconds + (int)sizeof(piu_t_g_uptime_seconds) + (0), piu_t_g_coin1_poll_result),
  PIU_BSS_g_coin_units = PIU_BSS_PLACE(PIU_BSS_g_coin1_poll_result + (int)sizeof(piu_t_g_coin1_poll_result) + (0), piu_t_g_coin_units),
  PIU_BSS_g_game_input_up = PIU_BSS_PLACE(PIU_BSS_g_coin_units + (int)sizeof(piu_t_g_coin_units) + (0), piu_t_g_game_input_up),
  PIU_BSS_g_game_input = PIU_BSS_PLACE(PIU_BSS_g_game_input_up + (int)sizeof(piu_t_g_game_input_up) + (1157864), piu_t_g_game_input),
  PIU_BSS_g_dec00_texture = PIU_BSS_PLACE(PIU_BSS_g_game_input + (int)sizeof(piu_t_g_game_input) + (0), piu_t_g_dec00_texture),
  PIU_BSS_g_log_object = PIU_BSS_PLACE(PIU_BSS_g_dec00_texture + (int)sizeof(piu_t_g_dec00_texture) + (0), piu_t_g_log_object),
  PIU_BSS_g_sprite_m01 = PIU_BSS_PLACE(PIU_BSS_g_log_object + (int)sizeof(piu_t_g_log_object) + (8), piu_t_g_sprite_m01),
  PIU_BSS_g_sprite_m02 = PIU_BSS_PLACE(PIU_BSS_g_sprite_m01 + (int)sizeof(piu_t_g_sprite_m01) + (0), piu_t_g_sprite_m02),
  PIU_BSS_g_sprite_m03 = PIU_BSS_PLACE(PIU_BSS_g_sprite_m02 + (int)sizeof(piu_t_g_sprite_m02) + (0), piu_t_g_sprite_m03),
  PIU_BSS_g_sprite_m04 = PIU_BSS_PLACE(PIU_BSS_g_sprite_m03 + (int)sizeof(piu_t_g_sprite_m03) + (0), piu_t_g_sprite_m04),
  PIU_BSS_g_sprite_m05 = PIU_BSS_PLACE(PIU_BSS_g_sprite_m04 + (int)sizeof(piu_t_g_sprite_m04) + (0), piu_t_g_sprite_m05),
  PIU_BSS_g_debug_status_line_text = PIU_BSS_PLACE(PIU_BSS_g_sprite_m05 + (int)sizeof(piu_t_g_sprite_m05) + (4), piu_t_g_debug_status_line_text),
  PIU_BSS_g_init_subsystems_write_only_1 = PIU_BSS_PLACE(PIU_BSS_g_debug_status_line_text + (int)sizeof(piu_t_g_debug_status_line_text) + (0), piu_t_g_init_subsystems_write_only_1),
  PIU_BSS_g_file_load_error_count = PIU_BSS_PLACE(PIU_BSS_g_init_subsystems_write_only_1 + (int)sizeof(piu_t_g_init_subsystems_write_only_1) + (0), piu_t_g_file_load_error_count),
  PIU_BSS_g_sprite_arrowf = PIU_BSS_PLACE(PIU_BSS_g_file_load_error_count + (int)sizeof(piu_t_g_file_load_error_count) + (0), piu_t_g_sprite_arrowf),
  PIU_BSS_g_key_scancode = PIU_BSS_PLACE(PIU_BSS_g_sprite_arrowf + (int)sizeof(piu_t_g_sprite_arrowf) + (4), piu_t_g_key_scancode),
  PIU_BSS_g_game_input_stat = PIU_BSS_PLACE(PIU_BSS_g_key_scancode + (int)sizeof(piu_t_g_key_scancode) + (0), piu_t_g_game_input_stat),
  PIU_BSS_g_file_load_count = PIU_BSS_PLACE(PIU_BSS_g_game_input_stat + (int)sizeof(piu_t_g_game_input_stat) + (0), piu_t_g_file_load_count),
  PIU_BSS_g_media_tick = PIU_BSS_PLACE(PIU_BSS_g_file_load_count + (int)sizeof(piu_t_g_file_load_count) + (0), piu_t_g_media_tick),
  PIU_BSS_g_uptime_ticks = PIU_BSS_PLACE(PIU_BSS_g_media_tick + (int)sizeof(piu_t_g_media_tick) + (0), piu_t_g_uptime_ticks),
  PIU_BSS_g_scene_timer_ticks = PIU_BSS_PLACE(PIU_BSS_g_uptime_ticks + (int)sizeof(piu_t_g_uptime_ticks) + (0), piu_t_g_scene_timer_ticks),
  PIU_BSS_g_stage_number = PIU_BSS_PLACE(PIU_BSS_g_scene_timer_ticks + (int)sizeof(piu_t_g_scene_timer_ticks) + (0), piu_t_g_stage_number),
  PIU_BSS_g_draw_fps = PIU_BSS_PLACE(PIU_BSS_g_stage_number + (int)sizeof(piu_t_g_stage_number) + (4), piu_t_g_draw_fps),
  PIU_BSS_g_han = PIU_BSS_PLACE(PIU_BSS_g_draw_fps + (int)sizeof(piu_t_g_draw_fps) + (3), piu_t_g_han),
  PIU_BSS_g_dir_suffix_index = PIU_BSS_PLACE(PIU_BSS_g_han + (int)sizeof(piu_t_g_han) + (0), piu_t_g_dir_suffix_index),
  PIU_BSS_g_screenshot_index = PIU_BSS_PLACE(PIU_BSS_g_dir_suffix_index + (int)sizeof(piu_t_g_dir_suffix_index) + (0), piu_t_g_screenshot_index),
  PIU_BSS_g_fps_value = PIU_BSS_PLACE(PIU_BSS_g_screenshot_index + (int)sizeof(piu_t_g_screenshot_index) + (0), piu_t_g_fps_value),
  PIU_BSS_g_fps_frame_count = PIU_BSS_PLACE(PIU_BSS_g_fps_value + (int)sizeof(piu_t_g_fps_value) + (0), piu_t_g_fps_frame_count),
  PIU_BSS_g_fps_last_tick = PIU_BSS_PLACE(PIU_BSS_g_fps_frame_count + (int)sizeof(piu_t_g_fps_frame_count) + (0), piu_t_g_fps_last_tick),
  PIU_BSS_g_empty_string = PIU_BSS_PLACE(PIU_BSS_g_fps_last_tick + (int)sizeof(piu_t_g_fps_last_tick) + (0), piu_t_g_empty_string),
  PIU_BSS_g_console_history_count = PIU_BSS_PLACE(PIU_BSS_g_empty_string + (int)sizeof(piu_t_g_empty_string) + (0), piu_t_g_console_history_count),
  PIU_BSS_g_console_token = PIU_BSS_PLACE(PIU_BSS_g_console_history_count + (int)sizeof(piu_t_g_console_history_count) + (0), piu_t_g_console_token),
  PIU_BSS_g_console_blink_frame = PIU_BSS_PLACE(PIU_BSS_g_console_token + (int)sizeof(piu_t_g_console_token) + (0), piu_t_g_console_blink_frame),
  PIU_BSS_g_console_lines = PIU_BSS_PLACE(PIU_BSS_g_console_blink_frame + (int)sizeof(piu_t_g_console_blink_frame) + (4), piu_t_g_console_lines),
  PIU_BSS_g_console_input = PIU_BSS_PLACE(PIU_BSS_g_console_lines + (int)sizeof(piu_t_g_console_lines) + (4), piu_t_g_console_input),
  PIU_BSS_g_console_history = PIU_BSS_PLACE(PIU_BSS_g_console_input + (int)sizeof(piu_t_g_console_input) + (0), piu_t_g_console_history),
  PIU_BSS_g_console_cursor = PIU_BSS_PLACE(PIU_BSS_g_console_history + (int)sizeof(piu_t_g_console_history) + (0), piu_t_g_console_cursor),
  PIU_BSS_g_console_argc = PIU_BSS_PLACE(PIU_BSS_g_console_cursor + (int)sizeof(piu_t_g_console_cursor) + (0), piu_t_g_console_argc),
  PIU_BSS_g_console_argv = PIU_BSS_PLACE(PIU_BSS_g_console_argc + (int)sizeof(piu_t_g_console_argc) + (0), piu_t_g_console_argv),
  PIU_BSS_g_console_history_pos = PIU_BSS_PLACE(PIU_BSS_g_console_argv + (int)sizeof(piu_t_g_console_argv) + (0), piu_t_g_console_history_pos),
  PIU_BSS_g_console_insert_mode = PIU_BSS_PLACE(PIU_BSS_g_console_history_pos + (int)sizeof(piu_t_g_console_history_pos) + (0), piu_t_g_console_insert_mode),
  PIU_BSS_g_console_open = PIU_BSS_PLACE(PIU_BSS_g_console_insert_mode + (int)sizeof(piu_t_g_console_insert_mode) + (0), piu_t_g_console_open),
  PIU_BSS_g_font_printf_buffer = PIU_BSS_PLACE(PIU_BSS_g_console_open + (int)sizeof(piu_t_g_console_open) + (2), piu_t_g_font_printf_buffer),
  PIU_BSS_g_font_texture = PIU_BSS_PLACE(PIU_BSS_g_font_printf_buffer + (int)sizeof(piu_t_g_font_printf_buffer) + (0), piu_t_g_font_texture),
  PIU_BSS_g_hangul_glyph_buffer = PIU_BSS_PLACE(PIU_BSS_g_font_texture + (int)sizeof(piu_t_g_font_texture) + (0), piu_t_g_hangul_glyph_buffer),
  PIU_BSS_g_han_char_bytes = PIU_BSS_PLACE(PIU_BSS_g_hangul_glyph_buffer + (int)sizeof(piu_t_g_hangul_glyph_buffer) + (0), piu_t_g_han_char_bytes),
  PIU_BSS_g_name_entry_write_only_0 = PIU_BSS_PLACE(PIU_BSS_g_han_char_bytes + (int)sizeof(piu_t_g_han_char_bytes) + (2), piu_t_g_name_entry_write_only_0),
  PIU_BSS_g_big_font_textures = PIU_BSS_PLACE(PIU_BSS_g_name_entry_write_only_0 + (int)sizeof(piu_t_g_name_entry_write_only_0) + (0), piu_t_g_big_font_textures),
  PIU_BSS_g_name_entry_write_only_11 = PIU_BSS_PLACE(PIU_BSS_g_big_font_textures + (int)sizeof(piu_t_g_big_font_textures) + (0), piu_t_g_name_entry_write_only_11),
  PIU_BSS_g_big_font_20px_buffer = PIU_BSS_PLACE(PIU_BSS_g_name_entry_write_only_11 + (int)sizeof(piu_t_g_name_entry_write_only_11) + (0), piu_t_g_big_font_20px_buffer),
  PIU_BSS_g_name_entry_p2_pending = PIU_BSS_PLACE(PIU_BSS_g_big_font_20px_buffer + (int)sizeof(piu_t_g_big_font_20px_buffer) + (0), piu_t_g_name_entry_p2_pending),
  PIU_BSS_g_name_entry_p1_pending = PIU_BSS_PLACE(PIU_BSS_g_name_entry_p2_pending + (int)sizeof(piu_t_g_name_entry_p2_pending) + (0), piu_t_g_name_entry_p1_pending),
  PIU_BSS_g_name_wheel_repeat = PIU_BSS_PLACE(PIU_BSS_g_name_entry_p1_pending + (int)sizeof(piu_t_g_name_entry_p1_pending) + (0), piu_t_g_name_wheel_repeat),
  PIU_BSS_g_ranking_frame = PIU_BSS_PLACE(PIU_BSS_g_name_wheel_repeat + (int)sizeof(piu_t_g_name_wheel_repeat) + (0), piu_t_g_ranking_frame),
  PIU_BSS_g_highscore_view_scores = PIU_BSS_PLACE(PIU_BSS_g_ranking_frame + (int)sizeof(piu_t_g_ranking_frame) + (0), piu_t_g_highscore_view_scores),
  PIU_BSS_g_name_entry_cursor = PIU_BSS_PLACE(PIU_BSS_g_highscore_view_scores + (int)sizeof(piu_t_g_highscore_view_scores) + (0), piu_t_g_name_entry_cursor),
  PIU_BSS_g_ranking_sub_frame = PIU_BSS_PLACE(PIU_BSS_g_name_entry_cursor + (int)sizeof(piu_t_g_name_entry_cursor) + (0), piu_t_g_ranking_sub_frame),
  PIU_BSS_g_name_entry_p2_name = PIU_BSS_PLACE(PIU_BSS_g_ranking_sub_frame + (int)sizeof(piu_t_g_ranking_sub_frame) + (0), piu_t_g_name_entry_p2_name),
  PIU_BSS_g_name_entry_p1_name = PIU_BSS_PLACE(PIU_BSS_g_name_entry_p2_name + (int)sizeof(piu_t_g_name_entry_p2_name) + (0), piu_t_g_name_entry_p1_name),
  PIU_BSS_g_name_entry_frame_sprite = PIU_BSS_PLACE(PIU_BSS_g_name_entry_p1_name + (int)sizeof(piu_t_g_name_entry_p1_name) + (4), piu_t_g_name_entry_frame_sprite),
  PIU_BSS_g_name_wheel_index = PIU_BSS_PLACE(PIU_BSS_g_name_entry_frame_sprite + (int)sizeof(piu_t_g_name_entry_frame_sprite) + (0), piu_t_g_name_wheel_index),
  PIU_BSS_g_big_font_24px_buffer = PIU_BSS_PLACE(PIU_BSS_g_name_wheel_index + (int)sizeof(piu_t_g_name_wheel_index) + (0), piu_t_g_big_font_24px_buffer),
  PIU_BSS_g_highscore_view_names = PIU_BSS_PLACE(PIU_BSS_g_big_font_24px_buffer + (int)sizeof(piu_t_g_big_font_24px_buffer) + (0), piu_t_g_highscore_view_names),
  PIU_BSS_g_start_music_started = PIU_BSS_PLACE(PIU_BSS_g_highscore_view_names + (int)sizeof(piu_t_g_highscore_view_names) + (4), piu_t_g_start_music_started),
  PIU_BSS_g_attract_frame = PIU_BSS_PLACE(PIU_BSS_g_start_music_started + (int)sizeof(piu_t_g_start_music_started) + (0), piu_t_g_attract_frame),
  PIU_BSS_g_start_fade_frame = PIU_BSS_PLACE(PIU_BSS_g_attract_frame + (int)sizeof(piu_t_g_attract_frame) + (0), piu_t_g_start_fade_frame),
  PIU_BSS_g_start_join_frame = PIU_BSS_PLACE(PIU_BSS_g_start_fade_frame + (int)sizeof(piu_t_g_start_fade_frame) + (0), piu_t_g_start_join_frame),
  PIU_BSS_g_autoplay = PIU_BSS_PLACE(PIU_BSS_g_start_join_frame + (int)sizeof(piu_t_g_start_join_frame) + (8), piu_t_g_autoplay),
  PIU_BSS_g_lightmap_block = PIU_BSS_PLACE(PIU_BSS_g_autoplay + (int)sizeof(piu_t_g_autoplay) + (3), piu_t_g_lightmap_block),
  PIU_BSS_g_draw_row = PIU_BSS_PLACE(PIU_BSS_g_lightmap_block + (int)sizeof(piu_t_g_lightmap_block) + (0), piu_t_g_draw_row),
  PIU_BSS_g_players = PIU_BSS_PLACE(PIU_BSS_g_draw_row + (int)sizeof(piu_t_g_draw_row) + (0), piu_t_g_players),
  PIU_BSS_g_stage_media_tick = PIU_BSS_PLACE(PIU_BSS_g_players + (int)sizeof(piu_t_g_players) + (0), piu_t_g_stage_media_tick),
  PIU_BSS_g_stage_audio_name_override = PIU_BSS_PLACE(PIU_BSS_g_stage_media_tick + (int)sizeof(piu_t_g_stage_media_tick) + (4), piu_t_g_stage_audio_name_override),
  PIU_BSS_g_stage_path_buffer = PIU_BSS_PLACE(PIU_BSS_g_stage_audio_name_override + (int)sizeof(piu_t_g_stage_audio_name_override) + (0), piu_t_g_stage_path_buffer),
  PIU_BSS_g_stage_cleared = PIU_BSS_PLACE(PIU_BSS_g_stage_path_buffer + (int)sizeof(piu_t_g_stage_path_buffer) + (0), piu_t_g_stage_cleared),
  PIU_BSS_g_testmode_loop_count = PIU_BSS_PLACE(PIU_BSS_g_stage_cleared + (int)sizeof(piu_t_g_stage_cleared) + (3), piu_t_g_testmode_loop_count),
  PIU_BSS_g_media_tick_prev = PIU_BSS_PLACE(PIU_BSS_g_testmode_loop_count + (int)sizeof(piu_t_g_testmode_loop_count) + (0), piu_t_g_media_tick_prev),
  PIU_BSS_g_stage_scene_frame = PIU_BSS_PLACE(PIU_BSS_g_media_tick_prev + (int)sizeof(piu_t_g_media_tick_prev) + (0), piu_t_g_stage_scene_frame),
  PIU_BSS_g_testmode = PIU_BSS_PLACE(PIU_BSS_g_stage_scene_frame + (int)sizeof(piu_t_g_stage_scene_frame) + (0), piu_t_g_testmode),
  PIU_BSS_g_stage_from_play_command = PIU_BSS_PLACE(PIU_BSS_g_testmode + (int)sizeof(piu_t_g_testmode) + (0), piu_t_g_stage_from_play_command),
  PIU_BSS_g_stage_score_judge = PIU_BSS_PLACE(PIU_BSS_g_stage_from_play_command + (int)sizeof(piu_t_g_stage_from_play_command) + (2), piu_t_g_stage_score_judge),
  PIU_BSS_g_beat_phase = PIU_BSS_PLACE(PIU_BSS_g_stage_score_judge + (int)sizeof(piu_t_g_stage_score_judge) + (0), piu_t_g_beat_phase),
  PIU_BSS_g_testmode_song_index = PIU_BSS_PLACE(PIU_BSS_g_beat_phase + (int)sizeof(piu_t_g_beat_phase) + (0), piu_t_g_testmode_song_index),
  PIU_BSS_g_lightmap_flash_frames = PIU_BSS_PLACE(PIU_BSS_g_testmode_song_index + (int)sizeof(piu_t_g_testmode_song_index) + (0), piu_t_g_lightmap_flash_frames),
  PIU_BSS_g_stage_bg_is_vsl = PIU_BSS_PLACE(PIU_BSS_g_lightmap_flash_frames + (int)sizeof(piu_t_g_lightmap_flash_frames) + (0), piu_t_g_stage_bg_is_vsl),
  PIU_BSS_g_hit_effect_frame = PIU_BSS_PLACE(PIU_BSS_g_stage_bg_is_vsl + (int)sizeof(piu_t_g_stage_bg_is_vsl) + (0), piu_t_g_hit_effect_frame),
  PIU_BSS_g_panel_flash_frame = PIU_BSS_PLACE(PIU_BSS_g_hit_effect_frame + (int)sizeof(piu_t_g_hit_effect_frame) + (2), piu_t_g_panel_flash_frame),
  PIU_BSS_g_result_frame = PIU_BSS_PLACE(PIU_BSS_g_panel_flash_frame + (int)sizeof(piu_t_g_panel_flash_frame) + (2), piu_t_g_result_frame),
  PIU_BSS_g_lightmap_prev_block = PIU_BSS_PLACE(PIU_BSS_g_result_frame + (int)sizeof(piu_t_g_result_frame) + (0), piu_t_g_lightmap_prev_block),
  PIU_BSS_g_lightmap_block_elapsed = PIU_BSS_PLACE(PIU_BSS_g_lightmap_prev_block + (int)sizeof(piu_t_g_lightmap_prev_block) + (4), piu_t_g_lightmap_block_elapsed),
  PIU_BSS_g_p1_target_speed = PIU_BSS_PLACE(PIU_BSS_g_lightmap_block_elapsed + (int)sizeof(piu_t_g_lightmap_block_elapsed) + (0), piu_t_g_p1_target_speed),
  PIU_BSS_g_p2_target_speed = PIU_BSS_PLACE(PIU_BSS_g_p1_target_speed + (int)sizeof(piu_t_g_p1_target_speed) + (0), piu_t_g_p2_target_speed),
  PIU_BSS_g_gauge_factor_miss_delta = PIU_BSS_PLACE(PIU_BSS_g_p2_target_speed + (int)sizeof(piu_t_g_p2_target_speed) + (0), piu_t_g_gauge_factor_miss_delta),
  PIU_BSS_g_judge_windows = PIU_BSS_PLACE(PIU_BSS_g_gauge_factor_miss_delta + (int)sizeof(piu_t_g_gauge_factor_miss_delta) + (0), piu_t_g_judge_windows),
  PIU_BSS_g_row_timer_base_00ed5340 = PIU_BSS_PLACE(PIU_BSS_g_judge_windows + (int)sizeof(piu_t_g_judge_windows) + (4), piu_t_g_row_timer_base_00ed5340),
  PIU_BSS_g_gauge_factor_max = PIU_BSS_PLACE(PIU_BSS_g_row_timer_base_00ed5340 + (int)sizeof(piu_t_g_row_timer_base_00ed5340) + (0), piu_t_g_gauge_factor_max),
  PIU_BSS_g_lightmap_row = PIU_BSS_PLACE(PIU_BSS_g_gauge_factor_max + (int)sizeof(piu_t_g_gauge_factor_max) + (0), piu_t_g_lightmap_row),
  PIU_BSS_g_row_timers = PIU_BSS_PLACE(PIU_BSS_g_lightmap_row + (int)sizeof(piu_t_g_lightmap_row) + (4), piu_t_g_row_timers),
  PIU_BSS_g_draw_block = PIU_BSS_PLACE(PIU_BSS_g_row_timers + (int)sizeof(piu_t_g_row_timers) + (0), piu_t_g_draw_block),
  PIU_BSS_g_block_start_offset = PIU_BSS_PLACE(PIU_BSS_g_draw_block + (int)sizeof(piu_t_g_draw_block) + (4), piu_t_g_block_start_offset),
  PIU_BSS_g_mode_flags = PIU_BSS_PLACE(PIU_BSS_g_block_start_offset + (int)sizeof(piu_t_g_block_start_offset) + (0), piu_t_g_mode_flags),
  PIU_BSS_g_p2_mode_flags = PIU_BSS_PLACE(PIU_BSS_g_mode_flags + (int)sizeof(piu_t_g_mode_flags) + (0), piu_t_g_p2_mode_flags),
  PIU_BSS_g_gauge_factor_min = PIU_BSS_PLACE(PIU_BSS_g_p2_mode_flags + (int)sizeof(piu_t_g_p2_mode_flags) + (0), piu_t_g_gauge_factor_min),
  PIU_BSS_g_testmode_mode_index = PIU_BSS_PLACE(PIU_BSS_g_gauge_factor_min + (int)sizeof(piu_t_g_gauge_factor_min) + (0), piu_t_g_testmode_mode_index),
  PIU_BSS_g_media_tick_delta = PIU_BSS_PLACE(PIU_BSS_g_testmode_mode_index + (int)sizeof(piu_t_g_testmode_mode_index) + (0), piu_t_g_media_tick_delta),
  PIU_BSS_g_hold_active = PIU_BSS_PLACE(PIU_BSS_g_media_tick_delta + (int)sizeof(piu_t_g_media_tick_delta) + (0), piu_t_g_hold_active),
  PIU_BSS_g_lightmap_scroll_row = PIU_BSS_PLACE(PIU_BSS_g_hold_active + (int)sizeof(piu_t_g_hold_active) + (2), piu_t_g_lightmap_scroll_row),
  PIU_BSS_g_lightmap_row_base = PIU_BSS_PLACE(PIU_BSS_g_lightmap_scroll_row + (int)sizeof(piu_t_g_lightmap_scroll_row) + (0), piu_t_g_lightmap_row_base),
  PIU_BSS_g_lightmap_scroll_row_prev = PIU_BSS_PLACE(PIU_BSS_g_lightmap_row_base + (int)sizeof(piu_t_g_lightmap_row_base) + (0), piu_t_g_lightmap_scroll_row_prev),
  PIU_BSS_g_lightmap_row_position = PIU_BSS_PLACE(PIU_BSS_g_lightmap_scroll_row_prev + (int)sizeof(piu_t_g_lightmap_scroll_row_prev) + (0), piu_t_g_lightmap_row_position),
  PIU_BSS_g_scroll_row = PIU_BSS_PLACE(PIU_BSS_g_lightmap_row_position + (int)sizeof(piu_t_g_lightmap_row_position) + (0), piu_t_g_scroll_row),
  PIU_BSS_g_judge_row_base = PIU_BSS_PLACE(PIU_BSS_g_scroll_row + (int)sizeof(piu_t_g_scroll_row) + (0), piu_t_g_judge_row_base),
  PIU_BSS_g_scroll_row_prev = PIU_BSS_PLACE(PIU_BSS_g_judge_row_base + (int)sizeof(piu_t_g_judge_row_base) + (0), piu_t_g_scroll_row_prev),
  PIU_BSS_g_draw_row_position = PIU_BSS_PLACE(PIU_BSS_g_scroll_row_prev + (int)sizeof(piu_t_g_scroll_row_prev) + (0), piu_t_g_draw_row_position),
  PIU_BSS_g_arrow_anim_frame = PIU_BSS_PLACE(PIU_BSS_g_draw_row_position + (int)sizeof(piu_t_g_draw_row_position) + (0), piu_t_g_arrow_anim_frame),
  PIU_BSS_g_song_select_centre_pressed = PIU_BSS_PLACE(PIU_BSS_g_arrow_anim_frame + (int)sizeof(piu_t_g_arrow_anim_frame) + (8), piu_t_g_song_select_centre_pressed),
  PIU_BSS_g_title_card_name = PIU_BSS_PLACE(PIU_BSS_g_song_select_centre_pressed + (int)sizeof(piu_t_g_song_select_centre_pressed) + (0), piu_t_g_title_card_name),
  PIU_BSS_g_song_list_count = PIU_BSS_PLACE(PIU_BSS_g_title_card_name + (int)sizeof(piu_t_g_title_card_name) + (0), piu_t_g_song_list_count),
  PIU_BSS_g_demo_step_args = PIU_BSS_PLACE(PIU_BSS_g_song_list_count + (int)sizeof(piu_t_g_song_list_count) + (0), piu_t_g_demo_step_args),
  PIU_BSS_g_song_select_frame_counter_00ed542c = PIU_BSS_PLACE(PIU_BSS_g_demo_step_args + (int)sizeof(piu_t_g_demo_step_args) + (0), piu_t_g_song_select_frame_counter_00ed542c),
  PIU_BSS_g_song_select_last_beep = PIU_BSS_PLACE(PIU_BSS_g_song_select_frame_counter_00ed542c + (int)sizeof(piu_t_g_song_select_frame_counter_00ed542c) + (0), piu_t_g_song_select_last_beep),
  PIU_BSS_g_song_list = PIU_BSS_PLACE(PIU_BSS_g_song_select_last_beep + (int)sizeof(piu_t_g_song_select_last_beep) + (4), piu_t_g_song_list),
  PIU_BSS_g_song_select_list_frame = PIU_BSS_PLACE(PIU_BSS_g_song_list + (int)sizeof(piu_t_g_song_list) + (0), piu_t_g_song_select_list_frame),
  PIU_BSS_g_step_code_buffer9 = PIU_BSS_PLACE(PIU_BSS_g_song_select_list_frame + (int)sizeof(piu_t_g_song_select_list_frame) + (0), piu_t_g_step_code_buffer9),
  PIU_BSS_g_song_select_run_command = PIU_BSS_PLACE(PIU_BSS_g_step_code_buffer9 + (int)sizeof(piu_t_g_step_code_buffer9) + (2), piu_t_g_song_select_run_command),
  PIU_BSS_g_png_mem_data = PIU_BSS_PLACE(PIU_BSS_g_song_select_run_command + (int)sizeof(piu_t_g_song_select_run_command) + (0), piu_t_g_png_mem_data),
  PIU_BSS_g_stage_cfg_token = PIU_BSS_PLACE(PIU_BSS_g_png_mem_data + (int)sizeof(piu_t_g_png_mem_data) + (4), piu_t_g_stage_cfg_token),
  PIU_BSS_g_song_list_cursor = PIU_BSS_PLACE(PIU_BSS_g_stage_cfg_token + (int)sizeof(piu_t_g_stage_cfg_token) + (0), piu_t_g_song_list_cursor),
  PIU_BSS_g_song_select_bg_frame = PIU_BSS_PLACE(PIU_BSS_g_song_list_cursor + (int)sizeof(piu_t_g_song_list_cursor) + (0), piu_t_g_song_select_bg_frame),
  PIU_BSS_g_song_select_digit_textures = PIU_BSS_PLACE(PIU_BSS_g_song_select_bg_frame + (int)sizeof(piu_t_g_song_select_bg_frame) + (0), piu_t_g_song_select_digit_textures),
  PIU_BSS_g_title_card_path = PIU_BSS_PLACE(PIU_BSS_g_song_select_digit_textures + (int)sizeof(piu_t_g_song_select_digit_textures) + (0), piu_t_g_title_card_path),
  PIU_BSS_g_song_select_move_frame = PIU_BSS_PLACE(PIU_BSS_g_title_card_path + (int)sizeof(piu_t_g_title_card_path) + (0), piu_t_g_song_select_move_frame),
  PIU_BSS_g_step_code_buffer5 = PIU_BSS_PLACE(PIU_BSS_g_song_select_move_frame + (int)sizeof(piu_t_g_song_select_move_frame) + (0), piu_t_g_step_code_buffer5),
  PIU_BSS_g_song_mode_lists = PIU_BSS_PLACE(PIU_BSS_g_step_code_buffer5 + (int)sizeof(piu_t_g_step_code_buffer5) + (2), piu_t_g_song_mode_lists),
  PIU_BSS_g_step_code_buffer6 = PIU_BSS_PLACE(PIU_BSS_g_song_mode_lists + (int)sizeof(piu_t_g_song_mode_lists) + (0), piu_t_g_step_code_buffer6),
  PIU_BSS_g_difficulty_icon_sprite = PIU_BSS_PLACE(PIU_BSS_g_step_code_buffer6 + (int)sizeof(piu_t_g_step_code_buffer6) + (4), piu_t_g_difficulty_icon_sprite),
  PIU_BSS_g_stage_cfg_line = PIU_BSS_PLACE(PIU_BSS_g_difficulty_icon_sprite + (int)sizeof(piu_t_g_difficulty_icon_sprite) + (4), piu_t_g_stage_cfg_line),
  PIU_BSS_g_stage_slots = PIU_BSS_PLACE(PIU_BSS_g_stage_cfg_line + (int)sizeof(piu_t_g_stage_cfg_line) + (0), piu_t_g_stage_slots),
  PIU_BSS_g_song_preview_playing = PIU_BSS_PLACE(PIU_BSS_g_stage_slots + (int)sizeof(piu_t_g_stage_slots) + (0), piu_t_g_song_preview_playing),
  PIU_BSS_g_png_mem_pos = PIU_BSS_PLACE(PIU_BSS_g_song_preview_playing + (int)sizeof(piu_t_g_song_preview_playing) + (0), piu_t_g_png_mem_pos),
  PIU_BSS_g_song_table = PIU_BSS_PLACE(PIU_BSS_g_png_mem_pos + (int)sizeof(piu_t_g_png_mem_pos) + (0), piu_t_g_song_table),
  PIU_BSS_g_demo_run_command = PIU_BSS_PLACE(PIU_BSS_g_song_table + (int)sizeof(piu_t_g_song_table) + (8), piu_t_g_demo_run_command),
  PIU_BSS_g_difficulty_icon_nightmare_sprite = PIU_BSS_PLACE(PIU_BSS_g_demo_run_command + (int)sizeof(piu_t_g_demo_run_command) + (0), piu_t_g_difficulty_icon_nightmare_sprite),
  PIU_BSS_g_song_select_seconds_left = PIU_BSS_PLACE(PIU_BSS_g_difficulty_icon_nightmare_sprite + (int)sizeof(piu_t_g_difficulty_icon_nightmare_sprite) + (0), piu_t_g_song_select_seconds_left),
  PIU_BSS_g_song_count = PIU_BSS_PLACE(PIU_BSS_g_song_select_seconds_left + (int)sizeof(piu_t_g_song_select_seconds_left) + (0), piu_t_g_song_count),
  PIU_BSS_g_stage_slot_count = PIU_BSS_PLACE(PIU_BSS_g_song_count + (int)sizeof(piu_t_g_song_count) + (0), piu_t_g_stage_slot_count),
  PIU_BSS_g_song_mode_list_count = PIU_BSS_PLACE(PIU_BSS_g_stage_slot_count + (int)sizeof(piu_t_g_stage_slot_count) + (0), piu_t_g_song_mode_list_count),
  PIU_BSS_g_select_channel = PIU_BSS_PLACE(PIU_BSS_g_song_mode_list_count + (int)sizeof(piu_t_g_song_mode_list_count) + (0), piu_t_g_select_channel),
  PIU_BSS_g_song_select_highlight_panel = PIU_BSS_PLACE(PIU_BSS_g_select_channel + (int)sizeof(piu_t_g_select_channel) + (0), piu_t_g_song_select_highlight_panel),
  PIU_BSS_g_wheel_scroll_direction = PIU_BSS_PLACE(PIU_BSS_g_song_select_highlight_panel + (int)sizeof(piu_t_g_song_select_highlight_panel) + (0), piu_t_g_wheel_scroll_direction),
  PIU_BSS_g_demo_use_hard_list = PIU_BSS_PLACE(PIU_BSS_g_wheel_scroll_direction + (int)sizeof(piu_t_g_wheel_scroll_direction) + (0), piu_t_g_demo_use_hard_list),
  PIU_BSS_g_setup_main_cursor = PIU_BSS_PLACE(PIU_BSS_g_demo_use_hard_list + (int)sizeof(piu_t_g_demo_use_hard_list) + (8), piu_t_g_setup_main_cursor),
  PIU_BSS_g_setup_clear_cursor = PIU_BSS_PLACE(PIU_BSS_g_setup_main_cursor + (int)sizeof(piu_t_g_setup_main_cursor) + (0), piu_t_g_setup_clear_cursor),
  PIU_BSS_g_setup_cursor = PIU_BSS_PLACE(PIU_BSS_g_setup_clear_cursor + (int)sizeof(piu_t_g_setup_clear_cursor) + (0), piu_t_g_setup_cursor),
  PIU_BSS_g_statistics_order = PIU_BSS_PLACE(PIU_BSS_g_setup_cursor + (int)sizeof(piu_t_g_setup_cursor) + (0), piu_t_g_statistics_order),
  PIU_BSS_g_setup_page = PIU_BSS_PLACE(PIU_BSS_g_statistics_order + (int)sizeof(piu_t_g_statistics_order) + (0), piu_t_g_setup_page),
  PIU_BSS_g_setup_text_english = PIU_BSS_PLACE(PIU_BSS_g_setup_page + (int)sizeof(piu_t_g_setup_page) + (0), piu_t_g_setup_text_english),
  PIU_BSS_g_eeprom_test_readback = PIU_BSS_PLACE(PIU_BSS_g_setup_text_english + (int)sizeof(piu_t_g_setup_text_english) + (0), piu_t_g_eeprom_test_readback),
  PIU_BSS_g_eeprom_image = PIU_BSS_PLACE(PIU_BSS_g_eeprom_test_readback + (int)sizeof(piu_t_g_eeprom_test_readback) + (0), piu_t_g_eeprom_image),
  PIU_BSS_g_setup_lock_ok_count = PIU_BSS_PLACE(PIU_BSS_g_eeprom_image + (int)sizeof(piu_t_g_eeprom_image) + (4), piu_t_g_setup_lock_ok_count),
  PIU_BSS_g_setup_lock_err_count = PIU_BSS_PLACE(PIU_BSS_g_setup_lock_ok_count + (int)sizeof(piu_t_g_setup_lock_ok_count) + (0), piu_t_g_setup_lock_err_count),
  PIU_BSS_g_setup_eeprom_test_done = PIU_BSS_PLACE(PIU_BSS_g_setup_lock_err_count + (int)sizeof(piu_t_g_setup_lock_err_count) + (0), piu_t_g_setup_eeprom_test_done),
  PIU_BSS_g_setup_io_test_frame = PIU_BSS_PLACE(PIU_BSS_g_setup_eeprom_test_done + (int)sizeof(piu_t_g_setup_eeprom_test_done) + (0), piu_t_g_setup_io_test_frame),
  PIU_BSS_g_stx_light_blocks = PIU_BSS_PLACE(PIU_BSS_g_setup_io_test_frame + (int)sizeof(piu_t_g_setup_io_test_frame) + (4), piu_t_g_stx_light_blocks),
  PIU_BSS_g_stx_light_block_counts = PIU_BSS_PLACE(PIU_BSS_g_stx_light_blocks + (int)sizeof(piu_t_g_stx_light_blocks) + (0), piu_t_g_stx_light_block_counts),
  PIU_BSS_g_stx_header = PIU_BSS_PLACE(PIU_BSS_g_stx_light_block_counts + (int)sizeof(piu_t_g_stx_light_block_counts) + (0), piu_t_g_stx_header),
  PIU_BSS_g_stx_chart_first4 = PIU_BSS_PLACE(PIU_BSS_g_stx_header + (int)sizeof(piu_t_g_stx_header) + (0), piu_t_g_stx_chart_first4),
  PIU_BSS_g_stx_blocks = PIU_BSS_PLACE(PIU_BSS_g_stx_chart_first4 + (int)sizeof(piu_t_g_stx_chart_first4) + (4), piu_t_g_stx_blocks),
  PIU_BSS_g_stx_block_counts = PIU_BSS_PLACE(PIU_BSS_g_stx_blocks + (int)sizeof(piu_t_g_stx_blocks) + (0), piu_t_g_stx_block_counts),
  PIU_BSS_g_stx_packed_size = PIU_BSS_PLACE(PIU_BSS_g_stx_block_counts + (int)sizeof(piu_t_g_stx_block_counts) + (0), piu_t_g_stx_packed_size),
  PIU_BSS_g_stx_unpacked_size = PIU_BSS_PLACE(PIU_BSS_g_stx_packed_size + (int)sizeof(piu_t_g_stx_packed_size) + (0), piu_t_g_stx_unpacked_size),
  PIU_BSS_g_tm_palette = PIU_BSS_PLACE(PIU_BSS_g_stx_unpacked_size + (int)sizeof(piu_t_g_stx_unpacked_size) + (0), piu_t_g_tm_palette),
  PIU_BSS_g_tm_png_res_handle = PIU_BSS_PLACE(PIU_BSS_g_tm_palette + (int)sizeof(piu_t_g_tm_palette) + (0), piu_t_g_tm_png_res_handle),
  PIU_BSS_g_spr_token = PIU_BSS_PLACE(PIU_BSS_g_tm_png_res_handle + (int)sizeof(piu_t_g_tm_png_res_handle) + (0), piu_t_g_spr_token),
  PIU_BSS_g_tm_slots = PIU_BSS_PLACE(PIU_BSS_g_spr_token + (int)sizeof(piu_t_g_spr_token) + (1024), piu_t_g_tm_slots),
  PIU_BSS_g_sp2_line = PIU_BSS_PLACE(PIU_BSS_g_tm_slots + (int)sizeof(piu_t_g_tm_slots) + (0), piu_t_g_sp2_line),
  PIU_BSS_g_tm_paletted_supported = PIU_BSS_PLACE(PIU_BSS_g_sp2_line + (int)sizeof(piu_t_g_sp2_line) + (0), piu_t_g_tm_paletted_supported),
  PIU_BSS_g_tm_full_count = PIU_BSS_PLACE(PIU_BSS_g_tm_paletted_supported + (int)sizeof(piu_t_g_tm_paletted_supported) + (0), piu_t_g_tm_full_count),
  PIU_BSS_g_tm_load_count = PIU_BSS_PLACE(PIU_BSS_g_tm_full_count + (int)sizeof(piu_t_g_tm_full_count) + (0), piu_t_g_tm_load_count),
  PIU_BSS_g_tm_pixel_buffer = PIU_BSS_PLACE(PIU_BSS_g_tm_load_count + (int)sizeof(piu_t_g_tm_load_count) + (4), piu_t_g_tm_pixel_buffer),
  PIU_BSS_g_tm_init_write_only_0 = PIU_BSS_PLACE(PIU_BSS_g_tm_pixel_buffer + (int)sizeof(piu_t_g_tm_pixel_buffer) + (0), piu_t_g_tm_init_write_only_0),
  PIU_BSS_g_spr_texture_name = PIU_BSS_PLACE(PIU_BSS_g_tm_init_write_only_0 + (int)sizeof(piu_t_g_tm_init_write_only_0) + (4), piu_t_g_spr_texture_name),
  PIU_BSS_g_spr_line = PIU_BSS_PLACE(PIU_BSS_g_spr_texture_name + (int)sizeof(piu_t_g_spr_texture_name) + (0), piu_t_g_spr_line),
  PIU_BSS_g_tm_load_tag = PIU_BSS_PLACE(PIU_BSS_g_spr_line + (int)sizeof(piu_t_g_spr_line) + (0), piu_t_g_tm_load_tag),
  PIU_BSS_g_tm_png_path = PIU_BSS_PLACE(PIU_BSS_g_tm_load_tag + (int)sizeof(piu_t_g_tm_load_tag) + (4), piu_t_g_tm_png_path),
  PIU_BSS_g_tm_wrap_mode = PIU_BSS_PLACE(PIU_BSS_g_tm_png_path + (int)sizeof(piu_t_g_tm_png_path) + (0), piu_t_g_tm_wrap_mode),
  PIU_BSS_g_glColorTable = PIU_BSS_PLACE(PIU_BSS_g_tm_wrap_mode + (int)sizeof(piu_t_g_tm_wrap_mode) + (0), piu_t_g_glColorTable),
  PIU_BSS_g_input_released = PIU_BSS_PLACE(PIU_BSS_g_glColorTable + (int)sizeof(piu_t_g_glColorTable) + (28), piu_t_g_input_released),
  PIU_BSS_g_ccfl_cmd = PIU_BSS_PLACE(PIU_BSS_g_input_released + (int)sizeof(piu_t_g_input_released) + (0), piu_t_g_ccfl_cmd),
  PIU_BSS_g_p1_sensor = PIU_BSS_PLACE(PIU_BSS_g_ccfl_cmd + (int)sizeof(piu_t_g_ccfl_cmd) + (0), piu_t_g_p1_sensor),
  PIU_BSS_g_input_held = PIU_BSS_PLACE(PIU_BSS_g_p1_sensor + (int)sizeof(piu_t_g_p1_sensor) + (0), piu_t_g_input_held),
  PIU_BSS_g_p2_sensor = PIU_BSS_PLACE(PIU_BSS_g_input_held + (int)sizeof(piu_t_g_input_held) + (0), piu_t_g_p2_sensor),
  PIU_BSS_g_input_held_prev = PIU_BSS_PLACE(PIU_BSS_g_p2_sensor + (int)sizeof(piu_t_g_p2_sensor) + (0), piu_t_g_input_held_prev),
  PIU_BSS_g_input_pressed = PIU_BSS_PLACE(PIU_BSS_g_input_held_prev + (int)sizeof(piu_t_g_input_held_prev) + (0), piu_t_g_input_pressed),
  PIU_BSS_g_sensor_scan_phase = PIU_BSS_PLACE(PIU_BSS_g_input_pressed + (int)sizeof(piu_t_g_input_pressed) + (0), piu_t_g_sensor_scan_phase),
  PIU_BSS_g_coin1_switch_prev = PIU_BSS_PLACE(PIU_BSS_g_sensor_scan_phase + (int)sizeof(piu_t_g_sensor_scan_phase) + (0), piu_t_g_coin1_switch_prev),
  PIU_BSS_g_coin2_switch_prev = PIU_BSS_PLACE(PIU_BSS_g_coin1_switch_prev + (int)sizeof(piu_t_g_coin1_switch_prev) + (0), piu_t_g_coin2_switch_prev),
  PIU_BSS_g_wave_sound_buffers = PIU_BSS_PLACE(PIU_BSS_g_coin2_switch_prev + (int)sizeof(piu_t_g_coin2_switch_prev) + (0), piu_t_g_wave_sound_buffers),
  PIU_BSS_g_direct_sound = PIU_BSS_PLACE(PIU_BSS_g_wave_sound_buffers + (int)sizeof(piu_t_g_wave_sound_buffers) + (0), piu_t_g_direct_sound),
  PIU_BSS_g_window_width = PIU_BSS_PLACE(PIU_BSS_g_direct_sound + (int)sizeof(piu_t_g_direct_sound) + (0), piu_t_g_window_width),
  PIU_BSS_g_window_height = PIU_BSS_PLACE(PIU_BSS_g_window_width + (int)sizeof(piu_t_g_window_width) + (0), piu_t_g_window_height),
  PIU_BSS_g_main_hdc = PIU_BSS_PLACE(PIU_BSS_g_window_height + (int)sizeof(piu_t_g_window_height) + (0), piu_t_g_main_hdc),
  PIU_BSS_g_gl_render_context = PIU_BSS_PLACE(PIU_BSS_g_main_hdc + (int)sizeof(piu_t_g_main_hdc) + (0), piu_t_g_gl_render_context),
  PIU_BSS_g_pixel_format_template_init_guard = PIU_BSS_PLACE(PIU_BSS_g_gl_render_context + (int)sizeof(piu_t_g_gl_render_context) + (0), piu_t_g_pixel_format_template_init_guard),
  PIU_BSS_g_giveio_handle = PIU_BSS_PLACE(PIU_BSS_g_pixel_format_template_init_guard + (int)sizeof(piu_t_g_pixel_format_template_init_guard) + (3), piu_t_g_giveio_handle),
  PIU_BSS_g_lockchip_test_challenge = PIU_BSS_PLACE(PIU_BSS_g_giveio_handle + (int)sizeof(piu_t_g_giveio_handle) + (32), piu_t_g_lockchip_test_challenge),
  PIU_BSS_g_lockchip_test_response = PIU_BSS_PLACE(PIU_BSS_g_lockchip_test_challenge + (int)sizeof(piu_t_g_lockchip_test_challenge) + (0), piu_t_g_lockchip_test_response),
  PIU_BSS_g_lockchip_test_fail_count = PIU_BSS_PLACE(PIU_BSS_g_lockchip_test_response + (int)sizeof(piu_t_g_lockchip_test_response) + (32), piu_t_g_lockchip_test_fail_count),
  PIU_BSS_g_lockchip_test_pass_count = PIU_BSS_PLACE(PIU_BSS_g_lockchip_test_fail_count + (int)sizeof(piu_t_g_lockchip_test_fail_count) + (0), piu_t_g_lockchip_test_pass_count),
  PIU_BSS_g_lockchip_test_count = PIU_BSS_PLACE(PIU_BSS_g_lockchip_test_pass_count + (int)sizeof(piu_t_g_lockchip_test_pass_count) + (0), piu_t_g_lockchip_test_count),
  PIU_BSS_g_decode_key_stream = PIU_BSS_PLACE(PIU_BSS_g_lockchip_test_count + (int)sizeof(piu_t_g_lockchip_test_count) + (4), piu_t_g_decode_key_stream),
  PIU_BSS_g_music_sync_tick = PIU_BSS_PLACE(PIU_BSS_g_decode_key_stream + (int)sizeof(piu_t_g_decode_key_stream) + (0), piu_t_g_music_sync_tick),
  PIU_BSS_g_decode_key_block = PIU_BSS_PLACE(PIU_BSS_g_music_sync_tick + (int)sizeof(piu_t_g_music_sync_tick) + (4), piu_t_g_decode_key_block),
  PIU_BSS_g_scratch_buffer = PIU_BSS_PLACE(PIU_BSS_g_decode_key_block + (int)sizeof(piu_t_g_decode_key_block) + (0), piu_t_g_scratch_buffer),
  PIU_BSS_g_unpack_buffer = PIU_BSS_PLACE(PIU_BSS_g_scratch_buffer + (int)sizeof(piu_t_g_scratch_buffer) + (0), piu_t_g_unpack_buffer),
  PIU_BSS_g_audio_aud_path = PIU_BSS_PLACE(PIU_BSS_g_unpack_buffer + (int)sizeof(piu_t_g_unpack_buffer) + (786464), piu_t_g_audio_aud_path),
  PIU_BSS_g_media_player = PIU_BSS_PLACE(PIU_BSS_g_audio_aud_path + (int)sizeof(piu_t_g_audio_aud_path) + (0), piu_t_g_media_player),
  PIU_BSS_g_audio_d_aud_path = PIU_BSS_PLACE(PIU_BSS_g_media_player + (int)sizeof(piu_t_g_media_player) + (0), piu_t_g_audio_d_aud_path),
  PIU_BSS_g_ex_file_header = PIU_BSS_PLACE(PIU_BSS_g_audio_d_aud_path + (int)sizeof(piu_t_g_audio_d_aud_path) + (0), piu_t_g_ex_file_header),
  PIU_BSS_g_ovr_overlapped = PIU_BSS_PLACE(PIU_BSS_g_ex_file_header + (int)sizeof(piu_t_g_ex_file_header) + (0), piu_t_g_ovr_overlapped),
  PIU_BSS_g_ex_file_handles = PIU_BSS_PLACE(PIU_BSS_g_ovr_overlapped + (int)sizeof(piu_t_g_ovr_overlapped) + (0), piu_t_g_ex_file_handles),
  PIU_BSS_g_ex_file_entries = PIU_BSS_PLACE(PIU_BSS_g_ex_file_handles + (int)sizeof(piu_t_g_ex_file_handles) + (0), piu_t_g_ex_file_entries),
  PIU_BSS_g_res_handles = PIU_BSS_PLACE(PIU_BSS_g_ex_file_entries + (int)sizeof(piu_t_g_ex_file_entries) + (0), piu_t_g_res_handles),
  PIU_BSS_g_res_pack = PIU_BSS_PLACE(PIU_BSS_g_res_handles + (int)sizeof(piu_t_g_res_handles) + (0), piu_t_g_res_pack),
  PIU_BSS_g_ex_file_handle = PIU_BSS_PLACE(PIU_BSS_g_res_pack + (int)sizeof(piu_t_g_res_pack) + (0), piu_t_g_ex_file_handle),
  PIU_BSS_g_main_hinstance = PIU_BSS_PLACE(PIU_BSS_g_ex_file_handle + (int)sizeof(piu_t_g_ex_file_handle) + (4), piu_t_g_main_hinstance),
  PIU_BSS_g_window_title = PIU_BSS_PLACE(PIU_BSS_g_main_hinstance + (int)sizeof(piu_t_g_main_hinstance) + (4), piu_t_g_window_title),
  PIU_BSS_g_main_hwnd = PIU_BSS_PLACE(PIU_BSS_g_window_title + (int)sizeof(piu_t_g_window_title) + (0), piu_t_g_main_hwnd),
  PIU_BSS_g_mm_timer_last_tick240 = PIU_BSS_PLACE(PIU_BSS_g_main_hwnd + (int)sizeof(piu_t_g_main_hwnd) + (0), piu_t_g_mm_timer_last_tick240),
  PIU_BSS_lpPathName_013146a8 = PIU_BSS_PLACE(PIU_BSS_g_mm_timer_last_tick240 + (int)sizeof(piu_t_g_mm_timer_last_tick240) + (4), piu_t_lpPathName_013146a8),
  PIU_BSS_g_kb_p1_step_pressed = PIU_BSS_PLACE(PIU_BSS_lpPathName_013146a8 + (int)sizeof(piu_t_lpPathName_013146a8) + (0), piu_t_g_kb_p1_step_pressed),
  PIU_BSS_g_kb_p2_step_pressed = PIU_BSS_PLACE(PIU_BSS_g_kb_p1_step_pressed + (int)sizeof(piu_t_g_kb_p1_step_pressed) + (0), piu_t_g_kb_p2_step_pressed),
  PIU_BSS_g_mm_timer_id = PIU_BSS_PLACE(PIU_BSS_g_kb_p2_step_pressed + (int)sizeof(piu_t_g_kb_p2_step_pressed) + (0), piu_t_g_mm_timer_id),
  PIU_BSS_g_kb_p1_step_held = PIU_BSS_PLACE(PIU_BSS_g_mm_timer_id + (int)sizeof(piu_t_g_mm_timer_id) + (0), piu_t_g_kb_p1_step_held),
  PIU_BSS_g_kb_p2_step_held = PIU_BSS_PLACE(PIU_BSS_g_kb_p1_step_held + (int)sizeof(piu_t_g_kb_p1_step_held) + (2), piu_t_g_kb_p2_step_held),
  PIU_BSS_g_window_active = PIU_BSS_PLACE(PIU_BSS_g_kb_p2_step_held + (int)sizeof(piu_t_g_kb_p2_step_held) + (2), piu_t_g_window_active),
  PIU_BSS_g_mm_timer_ms_count = PIU_BSS_PLACE(PIU_BSS_g_window_active + (int)sizeof(piu_t_g_window_active) + (0), piu_t_g_mm_timer_ms_count),
  PIU_BSS_SIZE = PIU_BSS_g_mm_timer_ms_count + (int)sizeof(piu_t_g_mm_timer_ms_count) + (5800),
  PIU_BSS_ORIGINAL_SIZE = 0xeccec8
};
_Static_assert(!PIU_32BIT || PIU_BSS_g_vsl_material_used == 0x7f1d0, "g_vsl_material_used BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_vsl_material_slots == 0x7f9a0, "g_vsl_material_slots BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_material_names == 0x83830, "g_sgl_material_names BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_materials == 0x876b0, "g_sgl_materials BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_material_used == 0x8fb80, "g_sgl_material_used BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_material_count == 0x90350, "g_sgl_material_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_registry_color_count == 0x90364, "g_sgl_registry_color_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_internalformat_override == 0x90368, "g_sgl_internalformat_override BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_internalformat_override_enable == 0x9036c, "g_sgl_internalformat_override_enable BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_registry_alpha_files == 0x90370, "g_sgl_registry_alpha_files BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_texture_alpha_names == 0x941f0, "g_sgl_texture_alpha_names BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_texture_count == 0x98070, "g_sgl_texture_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_png_ex_file == 0x98074, "g_sgl_png_ex_file BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_texture_color_names == 0x98078, "g_sgl_texture_color_names BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_registry_color_files == 0x9bef8, "g_sgl_registry_color_files BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_registry_alpha_count == 0x9fd78, "g_sgl_registry_alpha_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_texture_gl_ids == 0x9fd80, "g_sgl_texture_gl_ids BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_images == 0xa0558, "g_sgl_images BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sgl_texture_refcount == 0x120580, "g_sgl_texture_refcount BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_split_path_field_lengths == 0x124d58, "g_split_path_field_lengths BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_split_path_fields == 0x12cd68, "g_split_path_fields BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_vsl_models == 0x12d4b0, "g_vsl_models BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_vsl_scene_frame_count == 0x12de10, "g_vsl_scene_frame_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_vsl_scene_frames == 0x12de18, "g_vsl_scene_frames BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_vsl_model_count == 0x197598, "g_vsl_model_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_bga_file_name == 0x1975a0, "g_bga_file_name BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_bga_file_magic == 0x1975e0, "g_bga_file_magic BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_attract_cycle_index == 0x1975e8, "g_attract_cycle_index BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_bga_result == 0x2b20d8, "g_bga_result BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_bga_scene == 0x3ccbc0, "g_bga_scene BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_credit_display_frame_counter == 0x4e76a4, "g_credit_display_frame_counter BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrow545 == 0x4e76a8, "g_sprite_arrow545 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrow542 == 0x4e85d8, "g_sprite_arrow542 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrow544 == 0x4e9508, "g_sprite_arrow544 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrow541 == 0x4ea438, "g_sprite_arrow541 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrow543 == 0x4eb368, "g_sprite_arrow543 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_start_directory == 0x4ec298, "g_start_directory BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_last_frame_tick240 == 0x4ec31c, "g_last_frame_tick240 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_01 == 0x4ec320, "g_sprite_01 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_02 == 0x4ed24c, "g_sprite_02 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_w03 == 0x4ee178, "g_sprite_w03 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_w04 == 0x4ef0a4, "g_sprite_w04 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_03 == 0x4effd0, "g_sprite_03 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_04 == 0x4f0efc, "g_sprite_04 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_05 == 0x4f1e28, "g_sprite_05 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_w05 == 0x4f2d54, "g_sprite_w05 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_frame_count == 0x4f3c80, "g_frame_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_piukey_scancodes == 0x4f3c84, "g_piukey_scancodes BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_file_read_timeout_count == 0x4f3c98, "g_file_read_timeout_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_key_char == 0x4f3c9c, "g_key_char BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_dir_change_path == 0x4f3ca0, "g_dir_change_path BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_hd01 == 0x60e808, "g_sprite_hd01 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_hd02 == 0x60f734, "g_sprite_hd02 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_hd03 == 0x610660, "g_sprite_hd03 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_hd05 == 0x61158c, "g_sprite_hd05 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_bga_stage_transition == 0x6124b8, "g_bga_stage_transition BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_bga_song_select == 0x72cfa0, "g_bga_song_select BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_demo_song_counter == 0x96256c, "g_demo_song_counter BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_w01 == 0x962570, "g_sprite_w01 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_w02 == 0x96349c, "g_sprite_w02 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_post_display_value == 0x9643c8, "g_post_display_value BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrowetc == 0x9643d0, "g_sprite_arrowetc BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_bt_mc01 == 0x965300, "g_sprite_bt_mc01 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_bt_mc02 == 0x96622c, "g_sprite_bt_mc02 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_coin2_poll_result == 0x967158, "g_coin2_poll_result BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_uptime_seconds == 0x96715c, "g_uptime_seconds BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_coin1_poll_result == 0x967160, "g_coin1_poll_result BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_coin_units == 0x967164, "g_coin_units BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_game_input_up == 0x967168, "g_game_input_up BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_game_input == 0xa81c54, "g_game_input BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_dec00_texture == 0xa81c58, "g_dec00_texture BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_log_object == 0xa81c5c, "g_log_object BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_m01 == 0xa81c68, "g_sprite_m01 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_m02 == 0xa82b94, "g_sprite_m02 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_m03 == 0xa83ac0, "g_sprite_m03 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_m04 == 0xa849ec, "g_sprite_m04 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_m05 == 0xa85918, "g_sprite_m05 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_debug_status_line_text == 0xa86848, "g_debug_status_line_text BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_init_subsystems_write_only_1 == 0xa86898, "g_init_subsystems_write_only_1 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_file_load_error_count == 0xa8689c, "g_file_load_error_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sprite_arrowf == 0xa868a0, "g_sprite_arrowf BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_key_scancode == 0xa877d0, "g_key_scancode BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_game_input_stat == 0xa877d4, "g_game_input_stat BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_file_load_count == 0xa877d8, "g_file_load_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_media_tick == 0xa877dc, "g_media_tick BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_uptime_ticks == 0xa877e0, "g_uptime_ticks BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_scene_timer_ticks == 0xa877e4, "g_scene_timer_ticks BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_number == 0xa877e8, "g_stage_number BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_draw_fps == 0xa877f0, "g_draw_fps BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_han == 0xa877f4, "g_han BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_dir_suffix_index == 0xa877f8, "g_dir_suffix_index BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_screenshot_index == 0xa877fc, "g_screenshot_index BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_fps_value == 0xa87800, "g_fps_value BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_fps_frame_count == 0xa87804, "g_fps_frame_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_fps_last_tick == 0xa87808, "g_fps_last_tick BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_empty_string == 0xa8780c, "g_empty_string BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_history_count == 0xa87810, "g_console_history_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_token == 0xa87814, "g_console_token BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_blink_frame == 0xa87818, "g_console_blink_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_lines == 0xa87820, "g_console_lines BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_input == 0xa87b30, "g_console_input BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_history == 0xa87b80, "g_console_history BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_cursor == 0xa87e00, "g_console_cursor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_argc == 0xa87e04, "g_console_argc BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_argv == 0xa87e08, "g_console_argv BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_history_pos == 0xa88088, "g_console_history_pos BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_insert_mode == 0xa8808c, "g_console_insert_mode BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_console_open == 0xa8808d, "g_console_open BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_font_printf_buffer == 0xa88090, "g_font_printf_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_font_texture == 0xa89090, "g_font_texture BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_hangul_glyph_buffer == 0xa89094, "g_hangul_glyph_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_han_char_bytes == 0xa890b4, "g_han_char_bytes BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_write_only_0 == 0xa890b8, "g_name_entry_write_only_0 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_big_font_textures == 0xa890bc, "g_big_font_textures BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_write_only_11 == 0xa890cc, "g_name_entry_write_only_11 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_big_font_20px_buffer == 0xa890d0, "g_big_font_20px_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_p2_pending == 0xa8a0d0, "g_name_entry_p2_pending BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_p1_pending == 0xa8a0d4, "g_name_entry_p1_pending BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_wheel_repeat == 0xa8a0d8, "g_name_wheel_repeat BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ranking_frame == 0xa8a0dc, "g_ranking_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_highscore_view_scores == 0xa8a0e0, "g_highscore_view_scores BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_cursor == 0xa8a0e4, "g_name_entry_cursor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ranking_sub_frame == 0xa8a0e8, "g_ranking_sub_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_p2_name == 0xa8a0ec, "g_name_entry_p2_name BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_p1_name == 0xa8a0f0, "g_name_entry_p1_name BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_entry_frame_sprite == 0xa8a0f8, "g_name_entry_frame_sprite BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_name_wheel_index == 0xa8b024, "g_name_wheel_index BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_big_font_24px_buffer == 0xa8b028, "g_big_font_24px_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_highscore_view_names == 0xa8c028, "g_highscore_view_names BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_start_music_started == 0xa8c07c, "g_start_music_started BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_attract_frame == 0xa8c080, "g_attract_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_start_fade_frame == 0xa8c084, "g_start_fade_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_start_join_frame == 0xa8c088, "g_start_join_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_autoplay == 0xa8c094, "g_autoplay BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_block == 0xa8c098, "g_lightmap_block BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_draw_row == 0xa8c09c, "g_draw_row BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_players == 0xa8c0a0, "g_players BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_media_tick == 0xa8c1d0, "g_stage_media_tick BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_audio_name_override == 0xa8c1d8, "g_stage_audio_name_override BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_path_buffer == 0xa8c218, "g_stage_path_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_cleared == 0xa8c298, "g_stage_cleared BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_testmode_loop_count == 0xa8c29c, "g_testmode_loop_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_media_tick_prev == 0xa8c2a0, "g_media_tick_prev BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_scene_frame == 0xa8c2a4, "g_stage_scene_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_testmode == 0xa8c2a8, "g_testmode BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_from_play_command == 0xa8c2a9, "g_stage_from_play_command BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_score_judge == 0xa8c2ac, "g_stage_score_judge BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_beat_phase == 0xa8c2cc, "g_beat_phase BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_testmode_song_index == 0xa8c2d0, "g_testmode_song_index BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_flash_frames == 0xa8c2d4, "g_lightmap_flash_frames BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_bg_is_vsl == 0xa8c2e0, "g_stage_bg_is_vsl BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_hit_effect_frame == 0xa8c2e4, "g_hit_effect_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_panel_flash_frame == 0xa8c2f0, "g_panel_flash_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_result_frame == 0xa8c2fc, "g_result_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_prev_block == 0xa8c300, "g_lightmap_prev_block BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_block_elapsed == 0xa8c308, "g_lightmap_block_elapsed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_p1_target_speed == 0xa8c310, "g_p1_target_speed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_p2_target_speed == 0xa8c314, "g_p2_target_speed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_gauge_factor_miss_delta == 0xa8c318, "g_gauge_factor_miss_delta BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_judge_windows == 0xa8c31c, "g_judge_windows BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_row_timer_base_00ed5340 == 0xa8c340, "g_row_timer_base_00ed5340 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_gauge_factor_max == 0xa8c344, "g_gauge_factor_max BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_row == 0xa8c348, "g_lightmap_row BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_row_timers == 0xa8c350, "g_row_timers BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_draw_block == 0xa8c3a0, "g_draw_block BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_block_start_offset == 0xa8c3a8, "g_block_start_offset BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_mode_flags == 0xa8c3b8, "g_mode_flags BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_p2_mode_flags == 0xa8c3bc, "g_p2_mode_flags BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_gauge_factor_min == 0xa8c3c0, "g_gauge_factor_min BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_testmode_mode_index == 0xa8c3c4, "g_testmode_mode_index BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_media_tick_delta == 0xa8c3c8, "g_media_tick_delta BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_hold_active == 0xa8c3cc, "g_hold_active BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_scroll_row == 0xa8c3d8, "g_lightmap_scroll_row BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_row_base == 0xa8c3dc, "g_lightmap_row_base BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_scroll_row_prev == 0xa8c3e0, "g_lightmap_scroll_row_prev BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lightmap_row_position == 0xa8c3e4, "g_lightmap_row_position BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_scroll_row == 0xa8c3e8, "g_scroll_row BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_judge_row_base == 0xa8c3ec, "g_judge_row_base BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_scroll_row_prev == 0xa8c3f0, "g_scroll_row_prev BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_draw_row_position == 0xa8c3f4, "g_draw_row_position BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_arrow_anim_frame == 0xa8c3f8, "g_arrow_anim_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_centre_pressed == 0xa8c404, "g_song_select_centre_pressed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_title_card_name == 0xa8c408, "g_title_card_name BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_list_count == 0xa8c418, "g_song_list_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_demo_step_args == 0xa8c41c, "g_demo_step_args BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_frame_counter_00ed542c == 0xa8c42c, "g_song_select_frame_counter_00ed542c BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_last_beep == 0xa8c430, "g_song_select_last_beep BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_list == 0xa8c438, "g_song_list BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_list_frame == 0xa8c758, "g_song_select_list_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_step_code_buffer9 == 0xa8c75c, "g_step_code_buffer9 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_run_command == 0xa8c770, "g_song_select_run_command BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_png_mem_data == 0xa8c7b0, "g_png_mem_data BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_cfg_token == 0xa8c7b8, "g_stage_cfg_token BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_list_cursor == 0xa8c7bc, "g_song_list_cursor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_bg_frame == 0xa8c7d8, "g_song_select_bg_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_digit_textures == 0xa8c7dc, "g_song_select_digit_textures BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_title_card_path == 0xa8c7e8, "g_title_card_path BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_move_frame == 0xa8c828, "g_song_select_move_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_step_code_buffer5 == 0xa8c82c, "g_step_code_buffer5 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_mode_lists == 0xa8c838, "g_song_mode_lists BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_step_code_buffer6 == 0xa8c860, "g_step_code_buffer6 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_difficulty_icon_sprite == 0xa8c870, "g_difficulty_icon_sprite BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_cfg_line == 0xa8d7a0, "g_stage_cfg_line BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_slots == 0xa8d8a0, "g_stage_slots BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_preview_playing == 0xa8dfa8, "g_song_preview_playing BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_png_mem_pos == 0xa8dfac, "g_png_mem_pos BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_table == 0xa8dfb0, "g_song_table BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_demo_run_command == 0xa90c40, "g_demo_run_command BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_difficulty_icon_nightmare_sprite == 0xa90c80, "g_difficulty_icon_nightmare_sprite BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_seconds_left == 0xa91bac, "g_song_select_seconds_left BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_count == 0xa91bb0, "g_song_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stage_slot_count == 0xa91bb4, "g_stage_slot_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_mode_list_count == 0xa91bb8, "g_song_mode_list_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_select_channel == 0xa91bbc, "g_select_channel BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_song_select_highlight_panel == 0xa91bc0, "g_song_select_highlight_panel BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_wheel_scroll_direction == 0xa91bc4, "g_wheel_scroll_direction BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_demo_use_hard_list == 0xa91bc8, "g_demo_use_hard_list BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_main_cursor == 0xa91bd4, "g_setup_main_cursor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_clear_cursor == 0xa91bd8, "g_setup_clear_cursor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_cursor == 0xa91bdc, "g_setup_cursor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_statistics_order == 0xa91be0, "g_statistics_order BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_page == 0xa91c30, "g_setup_page BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_text_english == 0xa91c34, "g_setup_text_english BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_eeprom_test_readback == 0xa91c38, "g_eeprom_test_readback BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_eeprom_image == 0xa91c78, "g_eeprom_image BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_lock_ok_count == 0xa9247c, "g_setup_lock_ok_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_lock_err_count == 0xa92480, "g_setup_lock_err_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_eeprom_test_done == 0xa92484, "g_setup_eeprom_test_done BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_setup_io_test_frame == 0xa92488, "g_setup_io_test_frame BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_light_blocks == 0xa92490, "g_stx_light_blocks BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_light_block_counts == 0xaa2e30, "g_stx_light_block_counts BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_header == 0xaa2ef8, "g_stx_header BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_chart_first4 == 0xaa3018, "g_stx_chart_first4 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_blocks == 0xaa3020, "g_stx_blocks BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_block_counts == 0xab39c0, "g_stx_block_counts BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_packed_size == 0xab3a88, "g_stx_packed_size BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_stx_unpacked_size == 0xab3a8c, "g_stx_unpacked_size BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_palette == 0xab3a90, "g_tm_palette BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_png_res_handle == 0xab3d90, "g_tm_png_res_handle BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_spr_token == 0xab3d94, "g_spr_token BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_slots == 0xab4198, "g_tm_slots BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sp2_line == 0xab5b98, "g_sp2_line BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_paletted_supported == 0xab5c98, "g_tm_paletted_supported BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_full_count == 0xab5c9c, "g_tm_full_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_load_count == 0xab5ca0, "g_tm_load_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_pixel_buffer == 0xab5ca8, "g_tm_pixel_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_init_write_only_0 == 0xaf5ca8, "g_tm_init_write_only_0 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_spr_texture_name == 0xaf5cb0, "g_spr_texture_name BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_spr_line == 0xaf5cf0, "g_spr_line BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_load_tag == 0xaf5df0, "g_tm_load_tag BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_png_path == 0xaf5df8, "g_tm_png_path BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_tm_wrap_mode == 0xaf5e38, "g_tm_wrap_mode BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_glColorTable == 0xaf5e3c, "g_glColorTable BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_input_released == 0xaf5e5c, "g_input_released BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ccfl_cmd == 0xaf5e60, "g_ccfl_cmd BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_p1_sensor == 0xaf5e64, "g_p1_sensor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_input_held == 0xaf5e68, "g_input_held BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_p2_sensor == 0xaf5e6c, "g_p2_sensor BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_input_held_prev == 0xaf5e70, "g_input_held_prev BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_input_pressed == 0xaf5e74, "g_input_pressed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_sensor_scan_phase == 0xaf5e78, "g_sensor_scan_phase BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_coin1_switch_prev == 0xaf5e7c, "g_coin1_switch_prev BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_coin2_switch_prev == 0xaf5e7e, "g_coin2_switch_prev BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_wave_sound_buffers == 0xaf5e80, "g_wave_sound_buffers BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_direct_sound == 0xaf5f0c, "g_direct_sound BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_window_width == 0xaf5f10, "g_window_width BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_window_height == 0xaf5f14, "g_window_height BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_main_hdc == 0xaf5f18, "g_main_hdc BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_gl_render_context == 0xaf5f1c, "g_gl_render_context BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_pixel_format_template_init_guard == 0xaf5f20, "g_pixel_format_template_init_guard BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_giveio_handle == 0xaf5f24, "g_giveio_handle BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lockchip_test_challenge == 0xaf5f48, "g_lockchip_test_challenge BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lockchip_test_response == 0xaf5f68, "g_lockchip_test_response BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lockchip_test_fail_count == 0xaf5fa8, "g_lockchip_test_fail_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lockchip_test_pass_count == 0xaf5fac, "g_lockchip_test_pass_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_lockchip_test_count == 0xaf5fb0, "g_lockchip_test_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_decode_key_stream == 0xaf5fb8, "g_decode_key_stream BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_music_sync_tick == 0xaf63b8, "g_music_sync_tick BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_decode_key_block == 0xaf63c0, "g_decode_key_block BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_scratch_buffer == 0xaf67c0, "g_scratch_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_unpack_buffer == 0xbf67c0, "g_unpack_buffer BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_audio_aud_path == 0xeb67e0, "g_audio_aud_path BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_media_player == 0xeb6800, "g_media_player BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_audio_d_aud_path == 0xeb6804, "g_audio_d_aud_path BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ex_file_header == 0xeb6828, "g_ex_file_header BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ovr_overlapped == 0xeb6874, "g_ovr_overlapped BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ex_file_handles == 0xeb6888, "g_ex_file_handles BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ex_file_entries == 0xeb68d8, "g_ex_file_entries BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_res_handles == 0xec0518, "g_res_handles BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_res_pack == 0xec0568, "g_res_pack BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_ex_file_handle == 0xecb588, "g_ex_file_handle BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_main_hinstance == 0xecb590, "g_main_hinstance BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_window_title == 0xecb598, "g_window_title BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_main_hwnd == 0xecb69c, "g_main_hwnd BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_mm_timer_last_tick240 == 0xecb6a0, "g_mm_timer_last_tick240 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_lpPathName_013146a8 == 0xecb6a8, "lpPathName_013146a8 BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_kb_p1_step_pressed == 0xecb7ac, "g_kb_p1_step_pressed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_kb_p2_step_pressed == 0xecb7d4, "g_kb_p2_step_pressed BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_mm_timer_id == 0xecb7fc, "g_mm_timer_id BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_kb_p1_step_held == 0xecb800, "g_kb_p1_step_held BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_kb_p2_step_held == 0xecb80c, "g_kb_p2_step_held BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_window_active == 0xecb818, "g_window_active BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_g_mm_timer_ms_count == 0xecb81c, "g_mm_timer_ms_count BSS offset");
_Static_assert(!PIU_32BIT || PIU_BSS_SIZE == PIU_BSS_ORIGINAL_SIZE, "BSS size");
/* ---- end of BSS layout ---- */

/* ---- Game functions ---- */

void static_init_unused_int30_00401010(void);
void static_init_unused_f4096_00401030(void);
void __cdecl static_init_anim_textures_500(void);
int __cdecl init_vsl_and_sgl_tables(void);
int __cdecl sgl_free_materials_and_textures(void);
int __cdecl vsl_get_blank_material_slot(void);
int __cdecl vsl_load_material(int file);
void static_init_unused_int30_00401300(void);
void static_init_unused_f4096_00401320(void);
int __cdecl vsl_find_material(char *name);
int __cdecl vsl_apply_material(int id,int frame,uint flags,int force_blend_b,int additive_blend);
int __cdecl vsl_get_material_color(int id,int frame,float *out_rgba);
int __cdecl vsl_free_material(int id);
void __cdecl static_init_materials_500(void);
int __cdecl sgl_clear_material_table(void);
int __cdecl sgl_find_material(char *name);
int __cdecl sgl_get_blank_material_slot(void);
int __cdecl sgl_create_material(SglMaterial *src);
void __cdecl sgl_delete_material(int id);
int __cdecl apply_material_gl_state(int id,int key,int force_blend_a,int force_blend_b,int additive_blend);
void static_init_unused_int30_00401930(void);
void static_init_unused_f4096_00401950(void);
int __cdecl sgl_get_material_diffuse(int id,int key,float *out_rgba);
int __cdecl sgl_find_material_lowercase(char *name);









void static_init_unused_int30_00401ec0(void);


void static_init_unused_f4096_00402010(void);
int __cdecl anim_texture_load(AnimTexture *anim,char *color_files,char *alpha_files);
int __cdecl anim_texture_free(AnimTexture *anim);
int __cdecl anim_texture_bind_frame(AnimTexture *anim,int frame);
int __cdecl sgl_registry_file_name(char *color_file,char *alpha_file);
void static_init_unused_int30_00402480(void);
int __cdecl sgl_clear_texture_tables(void);
void __cdecl sgl_delete_all_textures(void);
int __cdecl sgl_mix_image(char *color_file,char *alpha_file);
int __cdecl sgl_delete_one_texture(int id);
int __cdecl sgl_bind_texture(int id);
int __cdecl sgl_find_texture(char *color_file,char *alpha_file);
int __cdecl sgl_load_image(int is_alpha,char *path);
int __cdecl sgl_merge_alpha_image(void);
int __cdecl sgl_get_blank_texture_slot(void);
uint __cdecl sgl_create_gl_texture(void);
int __cdecl sgl_load_bmp(int is_alpha,char *path);
void __cdecl sgl_png_read_callback(png_structp png_ptr,png_bytep data,png_size_t length);  /* a libpng png_rw_ptr: passed to png_set_read_fn at 0x00402d39 */
int __cdecl sgl_load_png(int is_alpha,char *path);



int __cdecl split_whitespace_tokens(char **out_tokens,char *line);
int __cdecl ex_fgets(char *buf,int max_len,int file);
int __cdecl split_path_name_ext(char *path,char **out_name,char **out_ext);
void __cdecl str_to_lower_inplace(char *s);
int __cdecl init_stub_returns_1(void);
void static_init_unused_int30_00403210(void);
void static_init_unused_f4096_00403230(void);
int __cdecl load_vsl_scene(char *path);
void __cdecl draw_vsl_scene(int frame);
void __cdecl unload_vsl_scene(void);
void static_init_unused_int30_004034c0(void);
void static_init_unused_f4096_004034e0(void);
int __cdecl bga_parse_legacy(Bga *bga,char *name,int file);
int __cdecl bga_parse_bga2(Bga *bga,char *name,int file);
int __cdecl bga_load(Bga *bga,char *name);
void __cdecl set_blend_mode(int mode);
int __cdecl bga_layer_draw(BgaLayer *layer,int frame);
void __cdecl bga_draw_frame(Bga *bga,int frame);
void __cdecl bga_draw_layer_frame(Bga *bga,int frame,int layer);
void __cdecl bga_set_color_alpha_scale(float rgb_scale,float alpha_scale);
void __cdecl static_init_log_object(void);
void __cdecl static_init_construct_log_object(void);
void __cdecl static_init_register_log_object_dtor(void);
void __cdecl static_dtor_log_object(void);
void __cdecl load_piukey_config(void);
void __cdecl apply_keyboard_game_input(int key);
void __cdecl load_startup_resources(void);
void __cdecl init_gl_state(void);
void __cdecl save_screenshot_tga(void);
void __cdecl attract_cycle_reset(void);
void __cdecl attract_cycle_next(void);
void __cdecl lockchip_startup_check(void);
void __cdecl pump_set_dir(int advance);
void __cdecl init_subsystems(void);
void __cdecl shutdown_io_and_textures(void);
void __cdecl draw_debug_status_line(char *fmt,...);
void __cdecl draw_fps_overlay(void);
void static_init_unused_int30_00404b40(void);
void static_init_unused_f4096_00404b60(void);
void __cdecl idle_frame_update(void);
void __cdecl draw_credit_display(void);
void __cdecl draw_small_number(int x,int y,int value);
void __cdecl draw_small_digit(int x,int y,int digit);
void __cdecl insert_coin(int source);
int __cdecl get_credit_count(void);
int __cdecl get_coin_units_or_free(void);
void __cdecl consume_credit(void);
void __cdecl timer_tick_240hz(void);
int __cdecl get_uptime_ticks(void);
void __cdecl set_media_tick(int tick);
int __cdecl get_media_tick(void);
int __cdecl get_scene_timer_ticks(void);
void __cdecl reset_scene_timer(void);
void __cdecl insert_highscore(uint score,char *name);
void __cdecl set_highscore_entry(int rank,uint score,char *name);
void __cdecl cmd_highscore(void);
void __cdecl cmd_testmode(void);
void __cdecl cmd_drawfps(void);
void __cdecl cmd_credit(void);
void __cdecl cmd_help(void);
void __cdecl cmd_autoplay(void);
void __cdecl cmd_history(void);
void __cdecl cmd_set(void);
void __cdecl console_add_history(char *line);
void __cdecl console_execute_command(char *line);
void __cdecl console_printf(char *fmt,...);
void __cdecl console_draw_line(int line);
void __cdecl console_draw(void);
void __cdecl console_toggle(void);
byte __cdecl console_is_open(void);
void __cdecl console_history_older(void);
void __cdecl console_history_newer(void);
void __cdecl console_handle_key(int ch,int scancode);
void __cdecl console_init_insert_mode(void);



void __cdecl log_printf_noop(void *first,...);
void __cdecl load_bga00_and_font(void);
void __cdecl font_tga_draw_glyph(int x,int y,int ch);
int __cdecl font_printf_8px(int x,int y,char *fmt,...);
void __cdecl draw_line(float x1,float y1,float x2,float y2);
void __cdecl draw_solid_rect(float x1,float y1,float x2,float y2);
void __cdecl draw_screen_test_grid(void);
int __cdecl gl_has_extension(char *name);







void __cdecl draw_text_printf(Han *han,float x,float y,char *fmt,...);
int __cdecl big_font_char_index(int ch);
int __cdecl big_font_glyph_row_px(int index);
int __cdecl big_font_glyph_col_px(int index);
void __cdecl big_font_draw_glyph(float x,float y,int ch);
void __cdecl big_font_draw_glyph_centered(float x,float y,int ch);
int __cdecl big_font_printf_24px(float x,float y,char *fmt,...);
int __cdecl big_font_printf_20px(float x,float y,char *fmt,...);
int __cdecl find_highscore_rank(uint score);
void __cdecl name_entry_init(void);
int __cdecl wrap_name_charset_index(int index);
void __cdecl name_entry_draw_wheel_char(float x,float y,char ch,float angle,float scale,float alpha);
void __cdecl name_entry_intro_frame(void);
void __cdecl draw_two_digit_number_font4(int x,int y,int value);
void __cdecl draw_digit_font4(int x,int y,int digit);
void __cdecl name_entry_draw_wheel(int direction,int frame);
float __cdecl lerp(float a,float b,float t);
void __cdecl name_entry_input_frame(void);
void __cdecl name_entry_end(void);
void __cdecl highscore_screen_init(void);
void __cdecl highscore_screen_fadein_frame(void);
void __cdecl highscore_screen_scroll_frame(void);
void __cdecl highscore_screen_end(void);
void __cdecl play_attract_light_pattern(uint step);
void __cdecl warning_screen_init(void);
void __cdecl warning_screen_frame(void);
void __cdecl warning_screen_end(void);
void __cdecl attract_bga81_init(void);
void __cdecl attract_bga81_frame(void);
void __cdecl attract_bga81_end(void);
void __cdecl start_screen_init(void);
void __cdecl start_screen_frame(void);
void static_init_unused_int30_00409390(void);
void static_init_unused_f4096_004093b0(void);
void __cdecl start_screen_end(void);
void __cdecl help_screen_init(void);
void __cdecl help_screen_frame(void);
void __cdecl help_screen_end(void);
void __cdecl draw_icon_frame_at(int x,int y,int icon);
void __cdecl draw_mode_and_stage_icons(void);
void __cdecl draw_textured_quad_44x45(int cell);
void __cdecl combo_draw(int combo);
void __cdecl draw_number_digits(int x,int y,int value,int digits);
void __cdecl draw_digit_font_tga(int x,int y,int digit);
void __cdecl draw_number_rolling(int x,int y,int value,int digits,int frame);
void static_init_unused_int30_00409f70(void);
void static_init_unused_f4096_00409f90(void);
void __cdecl draw_hit_effects(int column_base);
void __cdecl draw_panel_press_flash(int column_base);
void __cdecl draw_zone_sprites_with_beat_glow(int column_base,int beat_phase,int is_double);
void __cdecl draw_zone_p1(void);
void __cdecl draw_zone_p2(void);
void __cdecl draw_zone_double(void);
void __cdecl play_lightmap(void);
void __cdecl draw_and_advance_step_rows(int column_base);
void __cdecl draw_step_rows_p1(void);
void __cdecl draw_step_rows_p2(void);
void __cdecl draw_step_rows_double(void);
void __cdecl draw_judgment_and_combo(int player);
void __cdecl draw_judgments_all_players(void);
void __cdecl autoplay_press_due_notes(int player);
void __cdecl judge_player_steps(int player);
void __cdecl cmd_mode(void);
void __cdecl swap_bytes(byte *a,byte *b);
void __cdecl clear_outer_columns_for_half_double(void);
void __cdecl apply_mode_sync(void);
int __cdecl get_long_note_code(int block,int sub_block,int row,int column);
int __cdecl count_long_notes_in_range(int block,int sub_block,int row,int first_column,int last_column);
void __cdecl shuffle_columns_range(int first_column,int last_column);
void __cdecl apply_mode_random(void);
void __cdecl apply_mode_mirror(void);
void __cdecl start_stage(void);
void __cdecl lockchip_stage_check(void);
void __cdecl testmode_run_next_song(void);
void __cdecl end_stage(void);
void __cdecl update_p1_block_speed(void);
void __cdecl update_p2_block_speed(void);
void __cdecl draw_combo_digit_quad(int digit);
void __cdecl draw_combo_compare_quad(int kind);
void __cdecl max_combo_draw(int combo);
void __cdecl play_stage_frame(void);
void __cdecl draw_gauge_bar(int player);
void __cdecl stage_outro_to_result_frame(void);
void __cdecl stage_outro_to_end_frame(void);
void __cdecl stage_break_screen_frame(void);
void __cdecl game_end_screen_frame(void);
void __cdecl result_screen_init(void);
void __cdecl result_screen_frame(void);
void __cdecl draw_number_rolling_p1(int x,int y,int value,int digits,int frame);
void __cdecl result_screen_end(void);
void __cdecl next_stage_transition_frame(void);
void __cdecl stage_cfg_parse_slot(void);
void __cdecl stage_cfg_parse_song(void);
void __cdecl stage_cfg_parse_mode(void);
int __cdecl load_stage_cfg(char *path);
int __cdecl channel6_list_for_stage(void);
void __cdecl song_select_handle_late_join(void);
void __cdecl draw_difficulty_icons(int x,int y,int count);
void __cdecl clear_step_code_buffer9(int player);
void __cdecl clear_step_code_buffer5(int player);
void __cdecl clear_step_code_buffer6(int player);
void __cdecl check_step_codes_p1(void);
void static_init_unused_int30_00413b30(void);
void static_init_unused_f4096_00413b50(void);
void __cdecl check_step_codes_p2(void);
void __cdecl push_step_code_buffer9(int player,byte code);
void __cdecl push_step_code_buffer5(int player,byte code);
void __cdecl push_step_code_buffer6(int player,byte code);
void __cdecl song_select_feed_step_codes(void);
void __cdecl song_select_init(void);
void __cdecl song_select_draw_banner_intro(int frame);
void __cdecl song_select_draw_banner_carousel(int direction,float progress);
void __cdecl song_select_intro_frame(void);
void __cdecl song_select_frame(void);
void __cdecl song_select_confirm(void);
void __cdecl enable_all_song_slots(void);
void __cdecl build_song_list_for_mode(void);
void __cdecl load_song_banner_textures(void);
int __cdecl wrap_song_list_index(int index);
void __cdecl draw_banner_half(int half);
void __cdecl draw_song_banner(int song_id);
void __cdecl start_demo_play(int index);
void __cdecl show_fullscreen_rgb_640x480(byte *rgb);
void __cdecl show_title_card(char *name);
int __cdecl decode_png_from_memory(byte *dest,void *src,int *width,int *height,int *bits_per_pixel);
void __cdecl png_read_from_memory_callback(void *png_ptr,byte *data,uint length);
void __cdecl sort_songs_by_play_count(void);
void __cdecl draw_screen_test_gradient_bars(void);
void __cdecl draw_screen_test_color_hexagon(void);
void __cdecl enter_setup_menu(void);
void __cdecl exit_setup_menu(void);
void __cdecl exit_setup_menu_wrapper(void);  /* 0x00419040: a single jmp to exit_setup_menu */
void __cdecl setup_menu_frame(void);
void __cdecl set_default_game_options(void);
void static_init_unused_int30_00417480(void);
void static_init_unused_f4096_004174a0(void);
void __cdecl set_default_coin_options(void);
void __cdecl set_default_highscores(void);
void __cdecl reset_eeprom_options(void);
int __cdecl load_eeprom_options(void);
void __cdecl save_eeprom_options(void);
void __cdecl draw_setup_button_help(void);
void __cdecl setup_main_menu(void);
void __cdecl draw_io_test_sensors(void);
void __cdecl draw_pad_sensor_groups(int x,int y,uint *sensor_bits);
void __cdecl draw_rect_xywh(int x,int y,int w,int h);
void __cdecl draw_sensor_group_bars(int x,int y,int sensor_bits);
void __cdecl setup_io_test_menu(void);
void __cdecl setup_eeprom_test(void);
void __cdecl setup_screen_test(void);
void __cdecl setup_game_option_menu(void);
void __cdecl setup_coin_option_menu(void);
void __cdecl setup_sound_test(void);
void __cdecl setup_clear_bookkeeping(void);
void __cdecl setup_bookkeeping_menu(void);
void __cdecl setup_statistics_menu(void);
int __cdecl read_stx_header(char *path,void *header);
int __cdecl load_step_by_name(char *name,int chart);
int __cdecl load_stx_step_file(char *path,int chart);
void __cdecl free_step_data(void);
int __cdecl tm_init(void);
int __cdecl tm_shutdown(void);
void __cdecl tm_set_load_tag(int tag);
int __cdecl tm_load_texture(char *name);
int __cdecl tm_find_texture(char *name);
int __cdecl tm_get_blank_slot(void);
int __cdecl tm_free_all_textures(void);
int __cdecl tm_free_textures_by_tag(int tag);
int __cdecl tm_bind_texture(int texture);
int __cdecl tm_set_wrap_mode(int gl_wrap);
int __cdecl tm_get_texture_info(int texture,int *width,int *height,int *bits_per_pixel,char *name);
int __cdecl tm_decode_png_from_res(char *name,TextureSlot *slot);
void __cdecl png_read_from_res_callback(void *png_ptr,byte *data,uint length);
void __cdecl sp_draw_sprite(Sprite *sprite,float progress);
void __cdecl draw_frame_quad_stretched(SpriteFrame *frame,int y_bottom,int y_top);
void __cdecl draw_textured_frame_quad(SpriteFrame *frame);
void __cdecl sp_draw_frame(SpriteFrame *frame);
int __cdecl sp_load_sprite(Sprite *sprite,char *path);
int __cdecl sp_load_targa(Sprite *sprite,char *path);
int __cdecl sp_load_spr(Sprite *sprite,char *path);
void __cdecl spr_parse_frame_line(Sprite *sprite);
void __cdecl spr_parse_type_line(Sprite *sprite);
void __cdecl spr_parse_num_line(Sprite *sprite);
int __cdecl sp_load_sp2(Sprite *sprite,char *path);
void __cdecl sp2_parse_frame_line(Sprite *sprite);
void __cdecl replace_extension(char *path,char *ext);
int __cdecl copy_path_basename(char *dest,char *path);
int __cdecl get_build_number(void);
char * __cdecl get_version_string(void);
void __cdecl scan_step_sensors(void);
void __cdecl light_all(int on);
void __cdecl light_neon(int on);
void __cdecl light_halogen(int on,ushort mask);
void __cdecl light_p1_ccfl(int on,ushort mask);
void __cdecl light_p2_ccfl(int on,ushort mask);
int __cdecl poll_coin1_switch(void);
int __cdecl poll_coin2_switch(void);
void __cdecl set_coin_counter2(int on);
void __cdecl update_game_input(void);
void __cdecl flash_lights_at_startup(void);
void __cdecl io_arcade_uninitialize(void);
void __cdecl release_direct_sound(void);
int __cdecl init_direct_sound(HWND hwnd);
IDirectSoundBuffer * __cdecl create_sound_buffer_from_wave(IDirectSound *direct_sound,char *name);
int __cdecl load_wave_resource_or_file(HMODULE module,char *name,WAVEFORMATEX **format,byte **data,uint *size);
int __cdecl fill_sound_buffer(IDirectSoundBuffer *sound_buffer,byte *data,uint size);
int __cdecl parse_wave_riff(void *riff,WAVEFORMATEX **format,byte **data,uint *size);  /* stores the address of the "fmt " chunk body in *format and of the "data" chunk body in *data; the caller (0x0041bd20) passes &DSBUFFERDESC.lpwfxFormat */
void __cdecl eeprom_write_word(ushort value,int address);
void __cdecl eeprom_select(void);
void __cdecl eeprom_deselect(void);
void __cdecl eeprom_send_opcode(byte opcode);
void __cdecl eeprom_clock_high(void);
void __cdecl eeprom_clock_low(void);
void __cdecl eeprom_data_in_high(void);
void __cdecl eeprom_data_in_low(void);
void __cdecl eeprom_lines_low(void);
void __cdecl eeprom_send_address(int address);
void __cdecl eeprom_shift_out_word(uint value);
void __cdecl eeprom_end_command(void);
ushort __cdecl eeprom_read_word(int address);
ushort __cdecl eeprom_shift_in_word(void);
void __cdecl eeprom_end_read(void);
int __cdecl eeprom_write_block(ushort *data,int size_bytes);
void __cdecl eeprom_write_enable(void);
void __cdecl eeprom_write_disable(void);
int __cdecl eeprom_read_block(ushort *data,int size_bytes);
void __cdecl create_main_window_640x480(void);
void __cdecl resize_gl_viewport(int width,int height);
int __cdecl set_fullscreen_display_mode(DWORD width,DWORD height,DWORD bits_per_pixel);
void __cdecl kill_gl_window(void);
int __cdecl init_gl_window(char *title,int width,int height,DWORD bits_per_pixel,int window_mode);
int __cdecl install_giveio_driver(void);
int __cdecl start_giveio_service(void);
int __cdecl open_giveio_device(void);
void __cdecl port_out_byte(ushort port,byte value);
ushort __cdecl port_in_word(ushort port);
void __cdecl port_out_word(ushort port,ushort value);
void __cdecl lockchip_reset(void);
void __cdecl lockchip_begin(void);
void __cdecl lockchip_end(void);
void __cdecl lockchip_data_high(void);
void __cdecl lockchip_data_low(void);
void __cdecl lockchip_clock_high(void);
void __cdecl lockchip_clock_low(void);
void __cdecl lockchip_dec_chunk(byte len,byte *src,byte *dest);
int __cdecl lockchip_self_test(void);









byte __cdecl inv_bits(byte value);
int __cdecl lockchip_decrypt_buffer(int file_offset,byte *data,int size);
int __cdecl decode_file(char *path,byte *dest);
int __cdecl create_media_player(void);
int __cdecl open_music_via_temp_file(char *path);
int __cdecl music_play(void);
int __cdecl music_stop(void);
int __cdecl sync_media_tick_from_position(void);
int __cdecl open_audio_aud(int number);
int __cdecl open_audio_d_aud(int number);
int __cdecl music_poll_complete(void);
uint __cdecl piu_adler32(uint adler,byte *data,int size);
uint __cdecl adler32_buffer(void *data,int size);
void __cdecl res_descramble_directory(byte *data,int size);
byte __cdecl res_decrypt_entry(byte *data,int size,byte *key16);
void __cdecl ovr_init(void);
void __cdecl res_unload(int pack);
HANDLE __cdecl ovr_fopen(char *path);
DWORD __cdecl ovr_fread(void *buf,DWORD size,HANDLE file);
void __cdecl ovr_fclose(HANDLE file);
int __cdecl res_load(char *path);
int __cdecl res_fopen(char *name,int pack);
int __cdecl res_alloc_handle(void);
void __cdecl res_fclose(int handle);
void __cdecl res_free_handle(int handle);
int __cdecl res_fgets(char *buf,int max,int handle);
int __cdecl res_fread(void *buf,int size,int count,int handle);
void __cdecl init_ex_file(void);
int __cdecl ex_file_open(char *path);
int __cdecl ex_fopen(char *name,char *mode);
DWORD __cdecl ex_fread(void *buf,int size,int count,int handle);
void __cdecl ex_fclose(int handle);
int __cdecl ex_feof(int handle);
void __cdecl ex_file_close(void);
LRESULT __stdcall main_window_proc(HWND hwnd,uint msg,uint wparam,int lparam);
void __stdcall mm_timer_callback_1ms(uint timer_id,uint msg,DWORD user,DWORD reserved1,DWORD reserved2);
int __stdcall WinMain(HINSTANCE instance,HINSTANCE prev_instance,char *cmd_line,int show_cmd);

#ifdef __cplusplus
}
#endif

#endif /* PIU32_H */
