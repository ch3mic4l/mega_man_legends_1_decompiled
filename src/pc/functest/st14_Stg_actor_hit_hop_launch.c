/* DATA-OK: synthetic record and instruction-derived state values. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdlib.h>
#include <string.h>

void st14__Stg_actor_hit_hop_launch(StgRec *);
void st1a__Stg_actor_hit_hop_launch(StgRec *);
#define REC 0x1d0000u
static int called;
static s32 want_x, want_y, want_z;
static void move(u8 *p, s32 x, s32 y, s32 z) {
    StgRec *r=(StgRec *)p;
    FT_CHECK(p==ps1ram+REC && x==want_x && y==want_y && z==want_z && r->f74==1);
    /* The final velocity update must read the velocity and acceleration after this call. */
    r->vel_y=123; r->accel_y=-17; called++;
}
void functest_st14_Stg_actor_hit_hop_launch(void) {
    StgRec *r=(StgRec *)(ps1ram+REC);
    unsigned member,flag,active,mode,state; u8 saved[sizeof *r];
    memcpy(saved,r,sizeof saved);
    for(member=0;member<2;member++) for(flag=0;flag<2;flag++) for(active=0;active<2;active++)
    for(mode=0;mode<3;mode++) for(state=0;state<2;state++) {
        u32 bits=flag; memset(r,0,sizeof *r); memcpy((u8 *)r+0x35c,&bits,4); /* PS1-layout */
        r->vel_x=-31; r->vel_y=29; r->vel_z=-23; r->accel_y=7;
        r->f74=active?0x80:0; r->f09=mode==0?6:mode==1?5:7; r->state=state?255:4;
        want_x=flag?0:-31; want_y=29; want_z=flag?0:-23;
        if(!active) { want_x=64; want_y=mode==0?-224:-160; }
        called=0; ft_hook_Actor_move_by_heading=move;
        if (member == 0) st14__Stg_actor_hit_hop_launch(r);
        else st1a__Stg_actor_hit_hop_launch(r);
        ft_hook_Actor_move_by_heading=NULL;
        FT_CHECK(called==1 && r->f74==1 && r->vel_x==want_x && r->vel_z==want_z);
        FT_CHECK(r->vel_y==106 && r->accel_y==-17);
        FT_CHECK(r->state==(u8)((state?255:4)+(active?0:1)));
    }
    memcpy(r,saved,sizeof saved);
}
