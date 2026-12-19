/* DATA-OK: invented fixture values; offsets and call order derived from the assembly.
 * Initial branch: state=16, f09++, then y>=-30: sound, atan2(player.x-x,
 * player.z-z), 3 allocations (5 at difficulty>=2). Successful allocations get
 * bytes 00=1,02=0x32,03=3, direction at 44/46/48, and position at 14.
 * Later branch: decrement state, free at zero; finally write the replicated
 * brightness word at B4. Doubles record arguments and the record at each call.
 * The wrong brightness model is a synthetic-only sensitivity control. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st1a__St1a_spawn_heading_effects_and_fade(StgRec *);
extern s16 D_80133160[5], Player_work_pos[4], D_800B51C8[];
extern s8 Game_stage_mode;
#define R 0x160010u
#define E 0x161010u
#define N 0xD0u
#define ES 0x60u
static u8 initial[N], want[N], effects[5][ES];
static struct Event { int kind; long long a,b; u8 record[N]; } got[32], expected[32];
static unsigned ng, ne, allocations, nullmask;
static void put16(u8 *p,s32 x) { u16 v=(u16)x; memcpy(p,&v,2); }
static void put32(u8 *p,u32 x) { memcpy(p,&x,4); }
static void event(int kind,long long a,long long b) {
    struct Event *e=&got[ng++]; memset(e,0,sizeof *e); e->kind=kind;e->a=a;e->b=b;memcpy(e->record,ps1ram+R,N);
}
static void model_event(int kind,long long a,long long b) {
    struct Event *e=&expected[ne++];memset(e,0,sizeof *e);e->kind=kind;e->a=a;e->b=b;memcpy(e->record,want,N);
}
static u8 *allocate(void) {
    unsigned i=allocations++; event(3,i,0); return (nullmask&(1u<<i))?NULL:ps1ram+E+i*ES;
}
static void sound(s16 id,void *p) { event(1,id,(u8 *)p-ps1ram); }
static long long atan_double(int k,long long a,long long b,long long c) { (void)c; FT_CHECK(k==FTG_ATAN2);event(2,a,b);return 0x127; }
static long long trig(int k,long long a,long long b,long long c) { (void)b;(void)c;event(k==FTG_RSIN?4:5,a,0);return k==FTG_RSIN?a+17:29-a; }
static void free_double(int k,long long a) { FT_CHECK(k==FTP_18D8);event(6,(u8 *)(intptr_t)a-ps1ram,0); }
void functest_st1a_St1a_spawn_heading_effects_and_fade(void) {
    u8 saved_record[N+32],saved_effects[5*ES+32],saved_player[8];s8 saved_mode=Game_stage_mode;s16 saved_table[5];
    FtAlloc *old_alloc=ft_hook_Pool_take_class60_actor;FtSound *old_sound=ft_hook_Sound_queue_command_at;
    FtGenHook *old_atan=ft_hook_solsw105,*old_trig=ft_hook_debris;FtPoolHook *old_free=ft_hook_pool;
    unsigned seed,first,mode,mask,i;int ys[]={-31,-30,0,32767};s16 synthetic[]={-17,0,31,67,111};
    memcpy(saved_record,ps1ram+R-16,sizeof saved_record);memcpy(saved_effects,ps1ram+E-16,sizeof saved_effects);
    memcpy(saved_player,Player_work_pos,8);memcpy(saved_table,D_80133160,sizeof saved_table);
    memcpy(D_80133160,synthetic,sizeof synthetic);Player_work_pos[0]=123;D_800B51C8[0]=-321;
    for(seed=0;seed<8;seed++)for(first=0;first<2;first++)for(mode=0;mode<4;mode++)for(mask=0;mask<4;mask++) {
        memset(ps1ram+R-16,0xD3,sizeof saved_record);memset(ps1ram+E-16,0xA7,sizeof saved_effects);
        for(i=0;i<N;i++) initial[i]=(u8)(i*13+seed*7);
        initial[9]=(u8)(first?0:3);initial[10]=(u8)(seed==0?1:seed==1?0:seed*17);
        put16(initial+0x14,-777);put16(initial+0x16,ys[seed%4]);put16(initial+0x18,444);
        memcpy(ps1ram+R,initial,N);memcpy(want,initial,N);memset(effects,0xA7,sizeof effects);
        ng=ne=allocations=0;nullmask=mask==0?0:mask==1?31:mask==2?10:21;Game_stage_mode=(s8)mode;
        if(first) {
            want[10]=16;want[9]++;
            if(ys[seed%4]>=-30) {
                unsigned count=mode>=2?5:3;model_event(1,0x1F6,R+0x14);model_event(2,123-(-777),-321-444);
                for(i=0;i<count;i++) {
                    model_event(3,i,0);
                    if(!(nullmask&(1u<<i))) {
                        effects[i][0]=1;effects[i][2]=0x32;effects[i][3]=3;
                        model_event(4,0x127+synthetic[i],0);put16(effects[i]+0x44,0x127+synthetic[i]+17);put16(effects[i]+0x46,0);
                        model_event(5,0x127+synthetic[i],0);put16(effects[i]+0x48,29-(0x127+synthetic[i]));memcpy(effects[i]+0x14,want+0x14,8);
                    }
                }
            }
        } else { want[10]--;if(want[10]==0)model_event(6,R,0); }
        put32(want+0xB4,0x02000000u|((u32)want[10]<<3)|((u32)want[10]<<11)|((u32)want[10]<<19));
        ft_hook_Pool_take_class60_actor=allocate;ft_hook_Sound_queue_command_at=sound;ft_hook_solsw105=atan_double;ft_hook_debris=trig;ft_hook_pool=free_double;
        st1a__St1a_spawn_heading_effects_and_fade((StgRec *)(ps1ram+R));
        ft_hook_Pool_take_class60_actor=old_alloc;ft_hook_Sound_queue_command_at=old_sound;ft_hook_solsw105=old_atan;ft_hook_debris=old_trig;ft_hook_pool=old_free;
        FT_CHECK(ng==ne);FT_CHECK(memcmp(got,expected,ne*sizeof *got)==0);FT_CHECK(memcmp(ps1ram+R,want,N)==0);
        FT_CHECK(memcmp(ps1ram+E,effects,sizeof effects)==0);
        FT_CHECK(ps1ram[R-1]==0xD3&&ps1ram[R+N]==0xD3&&ps1ram[E-1]==0xA7&&ps1ram[E+5*ES]==0xA7);
        { u8 wrong[N];memcpy(wrong,want,N);wrong[0xB4]^=1;FT_CHECK(memcmp(wrong,want,N)!=0); }
    }
    memcpy(ps1ram+R-16,saved_record,sizeof saved_record);memcpy(ps1ram+E-16,saved_effects,sizeof saved_effects);
    memcpy(Player_work_pos,saved_player,8);memcpy(D_80133160,saved_table,sizeof saved_table);Game_stage_mode=saved_mode;
    FT_CHECK(memcmp(ps1ram+R-16,saved_record,sizeof saved_record)==0);FT_CHECK(memcmp(ps1ram+E-16,saved_effects,sizeof saved_effects)==0);
    FT_CHECK(memcmp(Player_work_pos,saved_player,8)==0&&memcmp(D_80133160,saved_table,sizeof saved_table)==0&&Game_stage_mode==saved_mode);
    FT_CHECK(ft_hook_Pool_take_class60_actor==old_alloc&&ft_hook_Sound_queue_command_at==old_sound&&ft_hook_solsw105==old_atan&&ft_hook_debris==old_trig&&ft_hook_pool==old_free);
}
