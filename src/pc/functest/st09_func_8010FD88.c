/* DATA-OK: synthetic PS1-layout parent, children and descriptors. The model
 * follows both allocation failures, child stores, descriptor reloads, signed
 * height and both f03 tails. Every call sees a full guarded memory image. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st09__func_8010FD88(StgRec *);
extern u32 D_8009884C;
extern u8 D_8011E1A4[];
#define REC 0x140000u
#define TABLE 0x160000u
#define DESC 0x161000u
#define SIZE 0x1820u
#define ALLOC 72210
#define RELEASE 72211
#define UNLINK 72212
#define FLOOR 72213
#define HUD 72214
static u8 expected[SIZE];
typedef struct { int k;long long a,b,c;u8 image[SIZE]; } Event;
static Event events[14];
static unsigned count,cursor,mask,mode,tail,allocno;
static s32 height;
static u16 g16(const u8 *p,unsigned o) { u16 v;memcpy(&v,p+16+o,2);return v; } /* PS1-layout: 16-byte guard precedes record offset o. */
static u32 g32(const u8 *p,unsigned o) { u32 v;memcpy(&v,p+16+o,4);return v; } /* PS1-layout: 16-byte guard precedes record offset o. */
static void p16(u8 *p,unsigned o,u16 v) { memcpy(p+16+o,&v,2); } /* PS1-layout: 16-byte guard precedes record offset o. */
static void p32(u8 *p,unsigned o,u32 v) { memcpy(p+16+o,&v,4); } /* PS1-layout: 16-byte guard precedes record offset o. */
static void effects(u8 *p,int k) {
    static const unsigned os[]={0,1,3,8,9,10,11,0x54,0x58,0x64,0x6E,0xB0,0xB2,0x10,0x78,0x15E,0x107,0x4E0,0x4E4,0x4E8,0x4F4,0x4F8};
    unsigned i;
    if(mode)for(i=0;i<sizeof(os)/sizeof(*os);i++)p[16+os[i]]^=(u8)(k*7+i*13+1);
    if(k==FTG_F9C4 || k==FTG_6478) { p[16+2]^=0xD5;p[16+3]^=0x81; }
    if(k==FLOOR)p[16+3]=(u8)tail;
}
static void emit(int k,long long a,long long b,long long c) {
    Event *e=&events[count++];e->k=k;e->a=a;e->b=b;e->c=c;memcpy(e->image,expected,SIZE);effects(expected,k);
}
static void observe(int k,long long a,long long b,long long c) {
    Event *e;FT_CHECK(cursor<count);if(cursor>=count)return;e=&events[cursor++];
    FT_CHECK(k==e->k && a==e->a && b==e->b && c==e->c && memcmp(ps1ram+REC-16,e->image,SIZE)==0);
    effects(ps1ram+REC-16,k);
}
static long long generic(int k,long long a,long long b,long long c) { observe(k,a,b,c);return 0; }
static u8 *allocate(void) { unsigned n=allocno++;observe(ALLOC,n,0,0);return(mask&(1u<<n))?ps1ram+REC+0x600*(n+1):NULL; }
static void pool(int k,long long a) {
    FT_CHECK(k==FTP_187C || k==FTP_18D8);observe(k==FTP_187C?RELEASE:UNLINK,a,0,0);
}
static s32 floor_probe(u8 *p) { observe(FLOOR,(intptr_t)p,0,0);return height; }
static void hud(u8 *p,s32 a,s32 b,s32 c,s32 d) { FT_CHECK(a==0 && b==0 && c==0x51 && d==0x203050);observe(HUD,(intptr_t)p,0,0); }
static u8 desc(unsigned off) {
    unsigned kind=expected[16+2],var=expected[16+3];return ps1ram[DESC+(kind&1)*0x1000+var*16+off];
}
static void model(void) {
    unsigned n,ch;u32 ptr;count=cursor=0;
    for(n=0;n<2;n++) {
        emit(ALLOC,n,0,0);ch=0x600*(n+1);ptr=(mask&(1u<<n))?PS1_KSEG0_BASE+REC+ch:0;p32(expected,0x514+n*4,ptr);
        if(ptr) {
            expected[16+ch]=0x25;expected[16+ch+2]=10;expected[16+ch+3]=(u8)n;expected[16+ch+0xC]=expected[16+1];
            expected[16+ch+0xD]=(u8)(n?4:2);expected[16+ch+0xE]=(u8)(n?expected[16+3]!=0:0x40);
            if(n==0)expected[16+ch+0xF]=1;
        } else {
            emit(RELEASE,(intptr_t)(ps1ram+REC),0,0);
            if(n==1) { ptr=g32(expected,0x514);emit(UNLINK,ptr?(intptr_t)PS1_P(u8,ptr):0,0,0); }
        }
    }
    p16(expected,0x54,0);p16(expected,0x58,0);p32(expected,0x64,0);expected[16]|=2;emit(FTG_F9C4,(intptr_t)(ps1ram+REC),0,0);
    p32(expected,0x158,0x02000200);p32(expected,0x15C,0x200);p16(expected,0x4E0,0x1E);
    p32(expected,0x4E4,0);p32(expected,0x4E8,0);p32(expected,0x4F4,0);p32(expected,0x4F8,0);
    emit(FTG_6478,(intptr_t)(ps1ram+REC+0x504),desc(15),(u32)-0x60);
    p32(expected,0x78,PS1_A(D_8011E1A4));p32(expected,0x10,0);p16(expected,0x6E,(u16)(desc(8)<<5));p16(expected,0xB0,g16(expected,0x6E));p16(expected,0xB2,g16(expected,0x6E));
    emit(FLOOR,(intptr_t)(ps1ram+REC),0,0);p16(expected,0x16,(u16)height);p32(expected,0x20,(u32)height<<16);
    if(expected[16+3]) {
        expected[16+0x107]=0xFF;expected[16+8]=1;expected[16+9]=0;p16(expected,10,0);emit(FTG_22A8,(intptr_t)(ps1ram+REC),0,0);emit(HUD,(intptr_t)(ps1ram+REC),0,0);
    } else {
        expected[16+8]=4;expected[16+9]=14;p16(expected,10,0);emit(FTG_22A8,(intptr_t)(ps1ram+REC),1,0);
    }
    p16(expected,0x15E,0x4210);
}
void functest_st09_func_8010FD88(void) {
    static const s32 hs[]={0,1,-1,0x7FFF,-32768,0x12345678};static const unsigned tails[]={0,1,128,255};
    u8 saved[SIZE],initial[SIZE],data_saved[0x3000];u32 saved_global=D_8009884C,ptr;unsigned m,s,t,h,i;
    memcpy(saved,ps1ram+REC-16,SIZE);memcpy(data_saved,ps1ram+TABLE,sizeof(data_saved));D_8009884C=PS1_KSEG0_BASE+TABLE;
    for(i=0;i<256;i++) { ptr=PS1_KSEG0_BASE+DESC+(i&1)*0x1000;memcpy(ps1ram+TABLE+i*4,&ptr,4); }
    for(i=0;i<0x2000;i++)ps1ram[DESC+i]=(u8)(i*37+(i>>4)*19+(i>>12)*29);
    ft_gen_hook=generic;ft_hook_func_80031518=allocate;ft_hook_pool=pool;ft_hook_func_80048E6C=floor_probe;ft_hook_Hud_row_take=hud;
    for(m=0;m<4;m++)for(s=0;s<2;s++)for(t=0;t<4;t++)for(h=0;h<6;h++) {
        for(i=0;i<SIZE;i++)initial[i]=(u8)(i*43+m*17+t*29+h*31);
        mask=m;mode=s;tail=tails[t];height=hs[h];allocno=0;initial[16+3]=(u8)tail;memcpy(expected,initial,SIZE);model();memcpy(ps1ram+REC-16,initial,SIZE);
        st09__func_8010FD88((StgRec *)(ps1ram+REC));FT_CHECK(allocno==2 && cursor==count && memcmp(ps1ram+REC-16,expected,SIZE)==0);
    }
    ft_gen_hook=NULL;ft_hook_func_80031518=NULL;ft_hook_pool=NULL;ft_hook_func_80048E6C=NULL;ft_hook_Hud_row_take=NULL;
    D_8009884C=saved_global;memcpy(ps1ram+REC-16,saved,SIZE);memcpy(ps1ram+TABLE,data_saved,sizeof(data_saved));
}
