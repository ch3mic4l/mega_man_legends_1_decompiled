/* DATA-OK: synthetic records/camera/animation bytes and instruction model.
 * The ID lookup and ratan2 run for real. Exact trig hooks record call-time
 * snapshots and change the record, proving reloads around both trig calls.
 * All signed animation bytes select final PS1 addresses, including negatives. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "nearobj.h"
#include "psyq/libgte.h"
#include <stdint.h>
#include <string.h>
void st1a__MainGate_place_camera_offset_sprite(void *);
#define REC 0x1e0000u
#define SIZE 0x400u
#define CAMERA 0xa39f0u
#define TABLE 0x138c5cu
static u8 initial[SIZE],expected[SIZE];
static u8 table[514];
typedef struct { int kind; s32 angle; u8 state[SIZE]; } Event;
typedef struct {unsigned n;Event e[2];} Log;
static Log want,got;
static Log *events;
static u8 *image;
static unsigned mode,fixture;
/* PS1-layout: little-endian fields in complete synthetic images. */
static u32 get(const u8 *p,unsigned n) {unsigned i;u32 v=0;for(i=0;i<n;i++)v|=(u32)p[i]<<(8*i);return v;}
static void put(u8 *p,u32 v,unsigned n) {unsigned i;for(i=0;i<n;i++)p[i]=(u8)(v>>(8*i));}
static s32 event(int kind,s32 angle) {
    static const s32 returns[]={0,4096,-4096,1,-1,2147483647,(-2147483647-1),71582789};
    Event *e=&events->e[events->n++];e->kind=kind;e->angle=angle;memcpy(e->state,image,SIZE);
    if(kind==FTG_RSIN && (mode&1)) {
        /* PS1-layout: trig may change position +1c/+1e/+20. */
        put(image+0x1c,fixture*73u,2);put(image+0x1e,fixture*97u,2);put(image+0x20,fixture*131u,2);
    } else if(kind==FTG_RCOS && (mode&2)) {
        /* PS1-layout: second trig changes z +20, shade +b and signed frame +f. */
        put(image+0x20,fixture*211u,2);image[11]=(u8)(fixture*17u);image[15]=(u8)(fixture*31u);
    }
    return returns[(fixture/256+(kind==FTG_RCOS))%8];
}
static long long trig(int kind,long long a,long long b,long long c) {(void)b;(void)c;FT_CHECK(kind==FTG_RSIN||kind==FTG_RCOS);return event(kind,(s32)a);}
static void model(const u8 *owner) {
    unsigned j; s32 angle,r;u32 product,shade; s32 frame;
    for(j=0;j<3;j++)put(image+0x1c+j*2,get(owner+0x38+j*2,2),2); /* PS1-layout: owner position occupies +38..3f. */
    angle=ratan2((s16)get(ps1ram+CAMERA,4)-(s16)get(image+0x1c,2),(s16)get(ps1ram+CAMERA+8,4)-(s16)get(image+0x20,2))&4095;
    r=event(FTG_RSIN,angle);product=(u32)r*60;
    put(image+0x1c,get(image+0x1c,2)+((s32)product>>12),2);put(image+0x1e,get(image+0x1e,2)-230u,2);
    r=event(FTG_RCOS,angle);product=(u32)r*60;put(image+0x20,get(image+0x20,2)+((s32)product>>12),2);
    frame=(s8)image[15];image[0x22]=table[256+frame*2];shade=image[11];
    put(image+0x18,0x2e000000u|(shade<<3)|(shade<<11)|(shade<<19),4);image[0x23]=table[257+frame*2];
}
void functest_st1a_MainGate_place_camera_offset_sprite(void) {
    static const u8 ids[]={0,1,0x20,0x40,0x60,0x80,0xc0,0xe0};
    static const u16 coords[]={0,1,32767,32768,65535,0x1234,0xeeee,0x100};
    u8 saved[SIZE],saved_camera[16],saved_table[514],saved_owner[8];unsigned f,i;
    FtGenHook *old=ft_hook_debris;
    memcpy(saved,ps1ram+REC,SIZE);memcpy(saved_camera,ps1ram+CAMERA,16);memcpy(saved_table,ps1ram+TABLE,514);
    for(f=0;f<8192;f++) {
        u8 *owner;fixture=f;mode=f/2048;
        for(i=0;i<SIZE;i++)initial[i]=(u8)(f*53u+i*71u);
        initial[12]=ids[(f/256)%8];initial[15]=(u8)f;initial[11]=(u8)(f/32);
        owner=Pool_record_of_id((s8)initial[12]);memcpy(saved_owner,owner+0x38,8); /* PS1-layout: owner position occupies +38..3f. */
        for(i=0;i<3;i++) {put(owner+0x38+i*2,coords[(f/256+i)%8],2);put(ps1ram+CAMERA+i*4,(f*31337u&0xffff0000u)|coords[(f/128+i)%8],4);} /* PS1-layout: owner position occupies +38..3f. */
        for(i=0;i<514;i++)table[i]=(u8)(f*31u+i*73u);
        memcpy(ps1ram+TABLE,table,514);
        memset(&want,0,sizeof want);memcpy(expected,initial,SIZE);image=expected;events=&want;model(owner);
        memset(&got,0,sizeof got);memcpy(ps1ram+REC,initial,SIZE);image=ps1ram+REC;events=&got;ft_hook_debris=trig;
        st1a__MainGate_place_camera_offset_sprite(ps1ram+REC);ft_hook_debris=old;
        FT_CHECK(memcmp(expected,ps1ram+REC,SIZE)==0);FT_CHECK(memcmp(&want,&got,sizeof want)==0);
        memcpy(owner+0x38,saved_owner,8); /* PS1-layout: owner position occupies +38..3f. */
    }
    memcpy(ps1ram+REC,saved,SIZE);memcpy(ps1ram+CAMERA,saved_camera,16);memcpy(ps1ram+TABLE,saved_table,514);
}
