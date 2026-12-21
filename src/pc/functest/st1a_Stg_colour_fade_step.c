/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, constants and fixture addresses read from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_colour_fade_step(rec)` and its identical twin `Stg_colour_fade_step_alt(rec)` of the st1a overlay (src/ovl/st1a/boss_and_shots.c; the C symbols of the PC build are
 * st1a__Stg_colour_fade_step and st1a__Stg_colour_fade_step_alt), the colour fade of a record. With steps = byte +0x0B and step = byte +0x0A: when steps is 0 the record is freed by the real `Pool_defer_class60_free`;
 * otherwise each of the four halfword channels c is (to[c] * (steps - step) + from[c] * step) / steps (signed, truncating), from at +0x14..+0x1A and to at +0x2C..+0x32, the four values go
 * to the real `Fog_set_far_color_and_near` (which also writes the ps1ram copy of the colour and of the fog), then step = (u8)(step + 1) and the record is freed when steps < step (unsigned bytes). The
 * record is a free-standing fixture or a pool slot (its in-use bit set); the pool bits and contents and the whole of ps1ram and the scratchpad are compared. Model-only controls (each must
 * differ from the asm model on at least three cases): weights swapped, step + 2, steps <= step, floor division, the first two channels swapped, the third and fourth swapped, step not stored,
 * the free skipped, the step compared unwrapped, zero steps not freeing, the to weight steps - step - 1, the from halfword read unsigned. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__Stg_colour_fade_step(StgRec *rec);
void st1a__Stg_colour_fade_step_alt(StgRec *rec);
void Fog_set_far_color_and_near(s32 r, s32 g, s32 b, s32 near);
void Pool_defer_class60_free(u8 *rec);

#define REC 0x001F0000u   /* a free-standing record */
#define POOL 0x0009CF88u  /* Pool_class60_records: 32 slots of 0x10C bytes */
#define POOL_LEN (32u * 0x10Cu)
#define INUSE 0x000987CCu /* Pool_class60_in_use */
#define NFLAW 12
#define NCASE 500

static s16 g16(const u8 *p, u32 off) {
    s16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static void p32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }

static s32 fdiv(s32 a, s32 b) { /* flooring division, b > 0 */
    s32 q = a / b;

    return (a % b != 0 && a < 0) ? q - 1 : q;
}

/* the asm written out around the real callees; flaw 0 = the asm */
static void model(u8 *ram, u32 rec, int flaw) {
    u8 *r = ram + rec;
    u32 steps = r[0x0B] /* PS1-layout */, step = r[0x0A] /* PS1-layout */;

    if (steps != 0 || flaw == 10) {
        s32 left, v[4], c;

        if (steps == 0) { /* flaw 10: zero steps not freed and no blend */
            return;
        }
        left = (s32)(steps - step);
        if (flaw == 11) {
            left -= 1;
        }
        for (c = 0; c < 4; c++) {
            s32 to = g16(r, 0x2C + 2u * (u32)c), from = flaw == 12 ? (s32)(u16)g16(r, 0x14 + 2u * (u32)c) : g16(r, 0x14 + 2u * (u32)c);
            s32 num = flaw == 1 ? to * (s32)step + from * left : to * left + from * (s32)step;

            v[c] = flaw == 4 ? fdiv(num, (s32)steps) : num / (s32)steps;
        }
        if (flaw == 5) {
            s32 t = v[0];

            v[0] = v[1];
            v[1] = t;
        }
        if (flaw == 6) {
            s32 t = v[2];

            v[2] = v[3];
            v[3] = t;
        }
        Fog_set_far_color_and_near(v[0], v[1], v[2], v[3]);
        if (flaw != 7) {
            r[0x0A] = (u8)(step + (flaw == 2 ? 2 : 1)); /* PS1-layout */
        }
        if (flaw == 9) {
            if (steps < step + 1) {
                Pool_defer_class60_free(r);
            }
            return;
        }
        if (flaw == 3 ? steps <= (u32)r[0x0A] : steps < (u32)r[0x0A]) { /* PS1-layout */
            if (flaw != 8) {
                Pool_defer_class60_free(r);
            }
        }
        return;
    }
    Pool_defer_class60_free(r);
}

static void lane_fade_functest_st1a_colour_fades(void);

void functest_st1a_Stg_colour_fade_step(void) {
    static const u8 vals[] = {0, 1, 2, 3, 0x10, 0xFF, 0x80, 7};
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x122DECu;
    int diff[NFLAW + 1] = {0};
    int c, f, k, t;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        u32 rec, inuse;
        u8 steps, step;

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < (int)POOL_LEN; k += 4) { /* noise over the pool, */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, POOL + (u32)k, s);
        }
        for (k = 0; k < 0x100; k += 4) { /* a free-standing record */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, REC + (u32)k, s);
        }
        s = s * 1664525u + 1013904223u;
        inuse = c % 5 == 0 ? 0xFFFFFFFFu : c % 5 == 1 ? 0u : s;
        if (c % 2 == 0) {
            rec = REC;
        } else {
            u32 j = (u32)(c / 2) % 32u;

            rec = POOL + 0x10Cu * j;
            inuse |= (1u << 31) >> j; /* the running record is in use */
        }
        p32(ps1ram, INUSE, inuse);
        steps = vals[(c / 3) % 8];
        switch (c % 6) {
        case 1:
            step = (u8)(steps - 1u);
            break;
        case 2:
            step = steps;
            break;
        case 3:
            step = (u8)(steps - 2u);
            break;
        case 4:
            step = 0xFF;
            break;
        default:
            step = vals[(c / 5) % 8];
            break;
        }
        if (c % 17 == 0) {
            steps = step = 0xFF;
        }
        ps1ram[rec + 0x0A] = step;
        ps1ram[rec + 0x0B] = steps;
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        for (t = 0; t < 2; t++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            if (t == 0) {
                st1a__Stg_colour_fade_step((StgRec *)(ps1ram + rec));
            } else {
                st1a__Stg_colour_fade_step_alt((StgRec *)(ps1ram + rec));
            }
            memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
            memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, rec, 0);
            FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
            FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

            if (t == 0) {
                for (f = 1; f <= NFLAW; f++) {
                    memcpy(ps1ram, base, PS1_RAM_SIZE);
                    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
                    model(ps1ram, rec, f);
                    if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                        diff[f]++;
                    }
                }
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
    lane_fade_functest_st1a_colour_fades();
}

/* Additional lane cases: all counter pairs, signed endpoints and callback mutations. */
/* DATA-OK: synthetic records; the oracle follows signed loads and call/store order. */
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_colour_fade_step),StgFn),"fade handler type");
_Static_assert(__builtin_types_compatible_p(__typeof__(st1a__Stg_colour_fade_step_alt),StgFn),"fade twin type");
#define lane_fade_REC 0x1e0000u
#define lane_fade_SIZE 0x10cu
typedef struct { unsigned kind; s32 channels[4]; u8 lane_fade_record[lane_fade_SIZE]; } lane_fade_Event;
typedef struct { unsigned count; lane_fade_Event events[2]; } lane_fade_Log;
static u8 lane_fade_initial[lane_fade_SIZE],lane_fade_expected[lane_fade_SIZE],*lane_fade_image;
static lane_fade_Log lane_fade_actual,lane_fade_wanted,*lane_fade_logp;
static unsigned lane_fade_mode;
/* PS1-layout: the instructions load signed halfwords from +14 and +2c. */
static s32 lane_fade_half(const u8 *p) { unsigned v=p[0]|(unsigned)p[1]<<8; return v<32768?(s32)v:(s32)v-65536; } /* PS1-layout: little-endian synthetic packet/lane_fade_record bytes. */
static void lane_fade_record(unsigned kind,const s32 *channels) {
    lane_fade_Event *e=&lane_fade_logp->events[lane_fade_logp->count++];
    e->kind=kind; if(channels) memcpy(e->channels,channels,sizeof e->channels);
    memcpy(e->lane_fade_record,lane_fade_image,lane_fade_SIZE);
    if(kind==1) {
        if(lane_fade_mode==1) { lane_fade_image[10]=255; lane_fade_image[11]=0; }
        if(lane_fade_mode==2) { lane_fade_image[10]=0; lane_fade_image[11]=0; }
        if(lane_fade_mode==3) { lane_fade_image[10]=128; lane_fade_image[11]=127; }
        lane_fade_image[5]^=0x91;
    } else lane_fade_image[8]^=0x42;
}
static void lane_fade_blend(s32 a,s32 b,s32 c,s32 d) {
    s32 channels[4]={a,b,c,d}; lane_fade_record(1,channels);
}
static void lane_fade_release(int kind,long long address) {
    FT_CHECK(kind==FTP_18D8);
    FT_CHECK((u8 *)(intptr_t)address==ps1ram+lane_fade_REC);
    lane_fade_record(2,NULL);
}
static void lane_fade_model(void) {
    s32 channels[4]; unsigned i,step=lane_fade_image[10],steps=lane_fade_image[11];
    if(steps) {
        /* Widen each product independently; the instruction operands fit s32. */
        for(i=0;i<4;i++) {
            int64_t to=lane_fade_half(lane_fade_image+0x2c+2*i),from=lane_fade_half(lane_fade_image+0x14+2*i);
            channels[i]=(s32)((to*((s32)steps-(s32)step)+from*step)/steps);
        }
        lane_fade_record(1,channels);
        lane_fade_image[10]=(u8)(lane_fade_image[10]+1);
        if(lane_fade_image[11]>=lane_fade_image[10]) return;
    }
    lane_fade_record(2,NULL);
}
static void lane_fade_functest_st1a_colour_fades(void) {
    StgFn *handlers[]={st1a__Stg_colour_fade_step,st1a__Stg_colour_fade_step_alt};
    u8 saved[lane_fade_SIZE]; FtFadeHook *old_fade=ft_hook_fade; FtPoolHook *old_pool=ft_hook_pool;
    unsigned handler,steps,step,i;
    memcpy(saved,ps1ram+lane_fade_REC,lane_fade_SIZE);
    for(handler=0;handler<2;handler++) for(lane_fade_mode=0;lane_fade_mode<4;lane_fade_mode++)
    for(steps=0;steps<256;steps++) for(step=0;step<256;step++) {
        for(i=0;i<lane_fade_SIZE;i++) lane_fade_initial[i]=(u8)(i*37u+steps*71u+step*11u);
        lane_fade_initial[10]=(u8)step; lane_fade_initial[11]=(u8)steps;
        /* These two channels cover -32768 and 32767, including extrapolation. */
        lane_fade_initial[0x14]=0; lane_fade_initial[0x15]=128;
        lane_fade_initial[0x2c]=255; lane_fade_initial[0x2d]=127;
        memcpy(lane_fade_expected,lane_fade_initial,lane_fade_SIZE); memset(&lane_fade_wanted,0,sizeof lane_fade_wanted);
        lane_fade_image=lane_fade_expected; lane_fade_logp=&lane_fade_wanted; lane_fade_model();
        memcpy(ps1ram+lane_fade_REC,lane_fade_initial,lane_fade_SIZE); memset(&lane_fade_actual,0,sizeof lane_fade_actual);
        lane_fade_image=ps1ram+lane_fade_REC; lane_fade_logp=&lane_fade_actual; ft_hook_fade=lane_fade_blend; ft_hook_pool=lane_fade_release;
        handlers[handler]((StgRec *)(ps1ram+lane_fade_REC));
        ft_hook_fade=old_fade; ft_hook_pool=old_pool;
        FT_CHECK(memcmp(lane_fade_expected,ps1ram+lane_fade_REC,lane_fade_SIZE)==0);
        FT_CHECK(memcmp(&lane_fade_wanted,&lane_fade_actual,sizeof lane_fade_wanted)==0);
    }
    memcpy(ps1ram+lane_fade_REC,saved,lane_fade_SIZE);
}
