/* DATA-OK: synthetic fixtures and assembly-derived offsets, no game data.
 * st08 entry setup, decoded in .team/m7-pcbounds4-r1-st08-Stg_entry_setup-asm.txt: signed entry/scene/place loads, rectangle bytes
 * at 8*entry, scratch stores, entry-specific branches, spawn/block tables, then mode/tail.
 * All call-time RAM and scratch bytes are compared; full exact entry restore.
 * The byte-image model follows the original loads and calls. Recording doubles
 * can change the entry after the first call, flag setter or spawn call, proving
 * the subsequent reloads; each call snapshots the scratch and branch outputs.
 * Full RAM/scratch images, call arguments and order must agree. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "memmap.h"
#include <string.h>

void st08__Stg_entry_setup(void);

#define ENTRY 0x000c1b61u
#define SCENE 0x000c1b62u
#define PLACE 0x000c356du
#define PLAYER_BYTE 0x000b55feu
#define SCENE_BYTE 0x0010c47eu
#define TABLE 0x00112434u
#define SPAWNS 0x0011262cu
#define WORDS 0x001127dcu
#define RECORDS 0x001127f4u
#define BLOCKS 0x001128e4u
#define INDICES 0x0011295cu
#define RECTS 0x00164004u

typedef struct {
    u32 kind, a, b;
    u8 scratch[24], player, scene, entry;
} Call;
typedef struct { unsigned n; Call c[8]; } Log;
static u8 saved[PS1_RAM_SIZE], initial[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_scr[PS1_SCRATCH_SIZE], expected_scr[PS1_SCRATCH_SIZE];
static Log got, want;
static u8 call_ram[8][PS1_RAM_SIZE], call_scr[8][PS1_SCRATCH_SIZE];
static unsigned effects;

static u32 word(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; /* PS1-layout: little-endian word. */
}
static void put(u8 *p, u32 v) {
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; /* PS1-layout: little-endian word. */
}
static int signed_byte(u8 v) { return v < 128 ? v : (int)v - 256; }
static void call(Log *l, u8 *ram, u8 *scratch, u32 kind, u32 a, u32 b) {
    unsigned index=l->n;
    Call *c = &l->c[l->n++];
    FT_CHECK(index<8);
    if(l==&want) {memcpy(call_ram[index],ram,PS1_RAM_SIZE);memcpy(call_scr[index],scratch,PS1_SCRATCH_SIZE);}
    else {FT_CHECK(memcmp(call_ram[index],ram,PS1_RAM_SIZE)==0);FT_CHECK(memcmp(call_scr[index],scratch,PS1_SCRATCH_SIZE)==0);}
    c->kind = kind; c->a = a; c->b = b;
    memcpy(c->scratch, scratch + 0x40, sizeof(c->scratch)); /* PS1-layout: scratch 0x40..0x57. */
    c->player = ram[PLAYER_BYTE]; c->scene = ram[SCENE_BYTE]; c->entry = ram[ENTRY];
    if ((kind == 1 && (effects & 1)) || (kind == 2 && (effects & 2)) || (kind == 3 && (effects & 4)))
        ram[ENTRY] = (ram[ENTRY] + kind) % 5;
}
static void table(u32 *p) { call(&got, ps1ram, g_scratch, 1, PS1_A(p), 0); }
static long long flag(int kind,long long n,long long b,long long c) {
    FT_CHECK(kind==FTG_DA8C && b==0 && c==0);
    call(&got, ps1ram, g_scratch, 2, n, 0);
    return 0;
}
static void spawn(u8 *p, s32 place) { call(&got, ps1ram, g_scratch, 3, PS1_A(p), (u32)place); }
static void block(u8 *a, u8 *b) { call(&got, ps1ram, g_scratch, 4, PS1_A(a), PS1_A(b)); }
static void mode(s32 n) { call(&got, ps1ram, g_scratch, 5, n, 0); }
static s32 cell(s16 *p) {call(&got,ps1ram,g_scratch,7,PS1_A(p),0);return -7;}
static s32 swap(s32 n,s32 key) {call(&got,ps1ram,g_scratch,8,n,key);return 0;}
static void tail(void) { call(&got, ps1ram, g_scratch, 6, 0, 0); }

static void model(void) {
    u8 *ram = expected, *scr = expected_scr;
    unsigned n, o, w, h, x, y;
    int scene;
    (void)scene;
    n = signed_byte(ram[ENTRY]);
    call(&want, ram, scr, 1, word(ram + TABLE + n * 4), 0);
    n=signed_byte(ram[ENTRY]);
    o = n * 8;
    w = ram[RECTS + o + 2]; h = ram[RECTS + o + 3];
    x = ram[RECTS + o]; y = ram[RECTS + o + 1];
    scr[0x44] = w; scr[0x45] = 0; scr[0x46] = h; scr[0x47] = 0; /* PS1-layout: halfword dimensions. */
    scr[0x40] = x; scr[0x41] = y; scr[0x42] = x + w; scr[0x43] = y + h; /* PS1-layout: byte corners. */
    put(scr + 0x48, word(ram + RECTS + o + 4)); /* PS1-layout: rectangle word. */
    put(scr + 0x4c, PS1_KSEG0_BASE | 0x0015c000u); /* PS1-layout: first clear primitive. */
    scene = signed_byte(ram[SCENE]);
    if(n==0) {
        call(&want,ram,scr,2,0x31B,0);ram[PLAYER_BYTE]=0;
        if(signed_byte(ram[SCENE])>=5) {call(&want,ram,scr,7,(PS1_KSEG0_BASE | 0x112974u),0);call(&want,ram,scr,8,(u32)-7,0x93300);}
    } else if(n==4) {ram[0xB5321]=1;ram[0xB5320]=0;ram[PLAYER_BYTE]=255;} /* PS1-layout: assembly entry flag bytes. */
    else ram[PLAYER_BYTE]=0;
    n = signed_byte(ram[ENTRY]);
    put(scr + 0x50, word(ram + WORDS + n * 4)); /* PS1-layout: entry word. */
    call(&want, ram, scr, 3, word(ram + SPAWNS + n * 4), (u32)signed_byte(ram[PLACE]));
    n = signed_byte(ram[ENTRY]);
    call(&want, ram, scr, 4, PS1_KSEG0_BASE | (BLOCKS + word(ram + INDICES + n * 4) * 8),
         PS1_KSEG0_BASE | (RECORDS + n * 40));
    call(&want, ram, scr, 5, 0, 0);
    call(&want, ram, scr, 6, 0, 0);
}

void functest_st08_Stg_entry_setup(void) {
    unsigned i, e, scene, f;
    u32 rng = 0x514f3a29u;
    memcpy(saved, ps1ram, sizeof(saved)); memcpy(saved_scr, g_scratch, sizeof(saved_scr));
    for (i = 0; i < sizeof(initial); i++) {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        initial[i] = rng;
    }
    /* Five distinct rows, pointers and indices, all synthetic. */
    for (i = 0; i < 5; i++) {
        put(initial + TABLE + 4 * i, PS1_KSEG0_BASE | (0x001e0000u + i * 64));
        put(initial + SPAWNS + 4 * i, PS1_KSEG0_BASE | (0x001e1000u + i * 40));
        put(initial + INDICES + 4 * i, (i * 3) % 5);
        put(initial + WORDS + 4 * i, 0x17305127u + i * 0x112233u);
    }
    ft_hook_Backdrop_load_layers = table; ft_gen_hook = flag;
    ft_hook_Map_cell_tile=cell;ft_hook_Stage_idx_swap_node=swap;
    ft_hook_Stage_spawn_entry_list = spawn; ft_hook_Scene_apply_environment = block;
    ft_hook_Map_overlay_select_stage_row = mode; ft_hook_st08_entry_tail = tail;
    for (e = 0; e < 5; e++) for (scene = 0; scene < 256; scene++) for (f = 0; f < 2; f++) {
        effects = f ? 7 : 0;
        memcpy(ps1ram, initial, sizeof(initial));
        memset(g_scratch, 0xa7, PS1_SCRATCH_SIZE);
        ps1ram[ENTRY] = e; ps1ram[SCENE] = scene; ps1ram[PLACE] = scene * 17u;
        memcpy(expected, ps1ram, sizeof(expected));
        memcpy(expected_scr, g_scratch, sizeof(expected_scr));
        memset(&got, 0, sizeof(got)); memset(&want, 0, sizeof(want));
        model(); st08__Stg_entry_setup();
        FT_CHECK(memcmp(&got, &want, sizeof(got)) == 0);
        FT_CHECK(memcmp(ps1ram, expected, sizeof(expected)) == 0);
        FT_CHECK(memcmp(g_scratch, expected_scr, sizeof(expected_scr)) == 0);
    }
    ft_hook_Backdrop_load_layers = NULL; ft_gen_hook = NULL;
    ft_hook_Map_cell_tile=NULL;ft_hook_Stage_idx_swap_node=NULL;
    ft_hook_Stage_spawn_entry_list = NULL; ft_hook_Scene_apply_environment = NULL;
    ft_hook_Map_overlay_select_stage_row = NULL; ft_hook_st08_entry_tail = NULL;
    memcpy(ps1ram, saved, sizeof(saved)); memcpy(g_scratch, saved_scr, sizeof(saved_scr));
    FT_CHECK(memcmp(ps1ram, saved, sizeof(saved)) == 0);
    FT_CHECK(memcmp(g_scratch, saved_scr, sizeof(saved_scr)) == 0);
}
