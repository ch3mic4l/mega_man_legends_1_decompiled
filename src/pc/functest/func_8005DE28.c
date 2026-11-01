/* DATA-OK: synthetic map inputs. Assembly 8005DE28..8005DF38:
 * two gates, optional cursor reset, signed player/stage delta >>9 minus 5,
 * scale 6, 11-cell window and 54-square frame; draw map then reuse that frame.
 * Only initialized halfwords are observed. The first callee mutates the frame
 * to prove the second receives the same object. Full RAM/scratch is checked. */
#include "fullmem.h"

typedef struct { u16 x, y, w, h; } Rect4;
void func_8005DE28(void);
void __real_func_8005E144(Rect4 *, Rect4 *, Rect4 *, Rect4 *);
void __real_func_8005E9F8(Rect4 *);
static FmImg saved, want, got, control;
static int active, calls;
static s16 px, py, dx, dy;
static Rect4 *frame_ptr;

void func_8005E144(Rect4 *p, Rect4 *s, Rect4 *d, Rect4 *f) {
    if (!active) { __real_func_8005E144(p,s,d,f); return; }
    FT_CHECK(calls++ == 0);
    FT_CHECK((s16)p->x == px && (s16)p->y == py);
    FT_CHECK(s->x == 11 && s->y == 11);
    FT_CHECK((s16)d->x == dx && (s16)d->y == dy);
    FT_CHECK((s16)f->x == (s16)(px+6) && (s16)f->y == (s16)(py-60));
    FT_CHECK(f->w == 54 && f->h == 54);
    fm_save(&got); FT_CHECK(fm_equal(&want,&got));
    frame_ptr=f; f->x=1234;
}
void func_8005E9F8(Rect4 *f) {
    if (!active) { __real_func_8005E9F8(f); return; }
    FT_CHECK(calls++ == 1); FT_CHECK(f == frame_ptr && f->x == 1234);
}
static void put32(u32 a,u32 v) { memcpy(ps1ram+a,&v,4); }
static void put16(u32 a,s16 v) { memcpy(ps1ram+a,&v,2); }
static s16 floor512(s32 v) { return (s16)(v >= 0 ? v/512 : -((-v+511)/512)); }
void functest_func_8005DE28(void) {
    unsigned gate, flags, reset, row, k; unsigned mutant=0;
    fm_save(&saved); fm_pattern();
    for(gate=0;gate<3;++gate) for(flags=0;flags<4;++flags)
    for(reset=0;reset<2;++reset) for(row=0;row<3;++row) for(k=0;k<7;++k) {
        static const s16 values[]={-32768,-513,-1,0,511,512,32767};
        s16 x=values[k], y=values[6-k], ox=(s16)(row*913-900), oy=(s16)(600-row*799);
        s32 cx=32001-(s32)k*7111, cy=-31999+(s32)k*9001;
        ps1ram[0xC1B69]=gate; put32(0x98004,flags); put32(0x9801C,reset);
        put32(0x98014,(u32)cx); put32(0x98018,(u32)cy); put32(0x98794,row);
        put16(0xB51C4,x); put16(0xB51C8,y); put16(0x8D1A4+row*12,ox); put16(0x8D1A6+row*12,oy);
        fm_save(&want); calls=0;
        if(gate==0 && (flags&2)) {
            if(!reset) { cx=8; cy=96; memcpy(want.ram+0x98014,&cx,4); memcpy(want.ram+0x98018,&cy,4); }
            { u32 scale=6; memcpy(want.ram+0x98034,&scale,4); }
            px=(s16)cx; py=(s16)cy; dx=(s16)(floor512((s32)x-ox)-5); dy=(s16)(floor512((s32)y-oy)-5);
            /* A hand mutant using truncation toward zero must disagree. */
            mutant += (((s32)x-ox)<0 && (((s32)x-ox)%512)!=0 && dx != (s16)(((s32)x-ox)/512-5));
        }
        active=1; func_8005DE28(); active=0;
        FT_CHECK(calls == ((gate==0 && (flags&2))?2:0));
        fm_save(&got); FT_CHECK(fm_equal(&want,&got));
    }
    FT_CHECK(mutant>0);
    fm_copy(&control,&got);
    { unsigned runs=0; FT_CHECK(fm_far_controls(&want,&got,&control,&runs)==2 && runs==2); }
    FT_CHECK(fm_cmp("func_8005DE28","C",&want,&got)==0);
    fm_load(&saved);
}
