/* DATA-OK: synthetic camera vectors and library return values.
 * Model: main/game_80037534/Camera_aim_at_target.s. Copy all four eye words,
 * refine a nonzero root with signed division, then yaw, pitch and aim in order.
 * Inputs avoid arithmetic overflow and division traps; library internals are stubbed. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <string.h>
void Camera_aim_at_target(s32 *,s32 *);
#define CAMERA 0xA39A0u
static u8 expected[48];
static s32 eye[4],target[4],root,squared,distance,yaw,pitch;
static unsigned calls;
static void observe(void){FT_CHECK(memcmp(ps1ram+CAMERA-16,expected,sizeof expected)==0);}
static long long library(int k,long long a,long long b,long long c){
    observe();FT_CHECK(c==0);
    if(calls++==0){FT_CHECK(k==FTG_SQROOT0 && a==squared && b==0);return root;}
    FT_CHECK(k==FTG_ATAN2);
    if(calls==2){FT_CHECK(a==target[0]-eye[0] && b==target[2]-eye[2]);return yaw;}
    FT_CHECK(calls==3 && a==target[1]-eye[1] && b==distance);return pitch;
}
static void aim(s32 *v,s32 d,s32 y,s32 p){
    FT_CHECK(calls++==3 && v==eye && d==distance && y==yaw+0x800 && p==-pitch);observe();
}
void functest_Camera_aim_at_target(void){
    static const s32 coords[]={-1000,-1,0,1,1000};
    static const s32 roots[]={0,1,3,31,1000};
    u8 saved[48];s32 before_eye[4],before_target[4];unsigned x,z,r,i;
    memcpy(saved,ps1ram+CAMERA-16,sizeof saved);ft_hook_solsw105=library;ft_hook_Camera_build_orbit_matrix=aim;
    for(x=0;x<5;x++)for(z=0;z<5;z++)for(r=0;r<5;r++){
        s32 dx,dz;
        for(i=0;i<sizeof expected;i++)expected[i]=(u8)(i*37+x+z+r);
        eye[0]=coords[x];eye[1]=-17;eye[2]=coords[z];eye[3]=0x13579BDF;
        target[0]=13;target[1]=(s32)x*9-18;target[2]=-7;target[3]=-12345;
        memcpy(before_eye,eye,sizeof eye);memcpy(before_target,target,sizeof target);
        memcpy(ps1ram+CAMERA-16,expected,sizeof expected);memcpy(expected+16,eye,sizeof eye);
        dx=eye[0]-target[0];dz=eye[2]-target[2];squared=dx*dx+dz*dz;root=roots[r];
        distance=root?(squared/root+root)/2:0;yaw=(s32)x*211-422;pitch=(s32)z*83-166;calls=0;
        Camera_aim_at_target(eye,target);FT_CHECK(calls==4);observe();
        FT_CHECK(memcmp(eye,before_eye,sizeof eye)==0 && memcmp(target,before_target,sizeof target)==0);
    }
    ft_hook_solsw105=NULL;ft_hook_Camera_build_orbit_matrix=NULL;memcpy(ps1ram+CAMERA-16,saved,sizeof saved);
}
