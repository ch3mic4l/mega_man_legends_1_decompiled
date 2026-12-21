/* DATA-OK: invented positions, results and callback mutations only.
 * Literal oracle: expected st05 8011822C..801183F8 (.text 12B0..147C).
 * The first distance compare is unsigned SLTIU 80, as is the last one.
 * Camera query is called twice on the continuing path; bearing is read
 * twice for either signed-difference arm, then possibly once to track.
 * LHU wrap at +56/+B4, signed LH comparisons, 0xFFF masks, and threshold
 * 0x83 follow the assembly. Calls check arguments and full RAM/scratch;
 * mutations force fresh reads. Synthetic far controls test the oracle.
 */
#include "fullmem.h"
#include "wraps.h"
#include <stdint.h>
void st05__St05_step_paprika_player_spacing(StgRec *);
enum { PL=0xB51B0, K_BUSY, K_DIST, K_BEAR, K_ANIM, K_CONVERT };
static FmImg saved,base,want,got,at[10];
static unsigned rec,ncall,seen,mutate,variant,nbusy,ndist,nbear;
static unsigned busyvals[2],distvals[2];
static s32 anglevals[4];
static unsigned kinds[10];static long long av[10][3],rv[10];
static u16 g16(const u8*p,unsigned a){u16 v;memcpy(&v,p+a,2);return v;}
static u32 g32(const u8*p,unsigned a){u32 v;memcpy(&v,p+a,4);return v;}
static void p16(u8*p,unsigned a,u16 v){memcpy(p+a,&v,2);}
static void p32(u8*p,unsigned a,u32 v){memcpy(p+a,&v,4);}
static void change(u8*p,unsigned k,unsigned i){
 if(!mutate)return;
 p16(p,rec+0x56,(u16)(g16(p,rec+0x56)+(i&1?0x83:0x7F)));
 p16(p,rec+0xB4,(u16)(g16(p,rec+0xB4)^0x55AA));
 p[PL+0x448]^=0xE5;p16(p,PL+0x442,(u16)(variant*191));
 p32(p,PL+0x428,g32(p,PL+0x428)^0x5A00);
 if(k==K_ANIM)p[rec+9]^=0xFE;
}
static long long plan(unsigned k,long long a,long long b,long long c){
 long long r=0;FT_CHECK(ncall<10);
 if(k==K_BUSY)r=busyvals[nbusy++];
 if(k==K_DIST)r=distvals[ndist++];
 if(k==K_BEAR)r=anglevals[nbear++];
 kinds[ncall]=k;av[ncall][0]=a;av[ncall][1]=b;av[ncall][2]=c;rv[ncall]=r;
 fm_copy(&at[ncall],&want);change(want.ram,k,ncall++);return r;
}
static long long observe(unsigned k,long long a,long long b,long long c){
 unsigned i=seen++;FT_CHECK(i<ncall);if(i>=ncall)return 0;
 FT_CHECK(kinds[i]==k && av[i][0]==a && av[i][1]==b && av[i][2]==c);
 fm_save(&got);FT_CHECK(fm_equal(&got,&at[i]));change(ps1ram,k,i);return rv[i];
}
static u32 busy(void){return (u32)observe(K_BUSY,0,0,0);}
static u32 distance(StgPos*a,StgPos*b){return (u32)observe(K_DIST,(u8*)a-ps1ram,(u8*)b-ps1ram,0);}
static s32 bearing(SVECTOR*a,SVECTOR*b){return (s32)observe(K_BEAR,(u8*)a-ps1ram,(u8*)b-ps1ram,0);}
static long long generic(int k,long long a,long long b,long long c){
 if(k==FTG_22A8)return observe(K_ANIM,(u8*)(uintptr_t)a-ps1ram,b,c);
 FT_CHECK(k==FTG_30150);return observe(K_CONVERT,(u8*)(uintptr_t)a-ps1ram,(u8*)(uintptr_t)b-ps1ram,c);
}
static s32 bear(int fromplayer){return (s32)plan(K_BEAR,fromplayer?PL+0x14:rec+0x14,fromplayer?rec+0x14:PL+0x14,0);}
static void model(void){
 u8*p=want.ram;s32 a,d;int track=0;
 ncall=nbusy=ndist=nbear=0;
 if(plan(K_BUSY,0,0,0)==0 && (u32)plan(K_DIST,PL+0x14,rec+0x14,0)>=0x80){
  p[rec+9]++;p[PL+0x448]=0x82;p[rec+0xF]=0;
  plan(K_ANIM,rec,(s32)g32(p,0x131890),0);a=bear(1);
  p16(p,PL+0x442,(u16)a);p16(p,rec+0x56,(u16)(a-0x800));return;
 }
 if(plan(K_BUSY,0,0,0)){
  a=bear(0);d=(s16)g16(p,rec+0x56)-a;
  if(d<0){a=bear(0);track=((a-(s16)g16(p,rec+0x56))&0xFFF)<0x83;}
  else{a=bear(0);track=(((s16)g16(p,rec+0x56)-a)&0xFFF)<0x83;}
  if(!track)p16(p,rec+0x56,(u16)(g16(p,rec+0x56)+g16(p,rec+0xB4)));
 }else track=1;
 if(track){a=bear(0);p16(p,rec+0x56,(u16)a);}
 if((u32)plan(K_DIST,PL+0x14,rec+0x14,0)<0x80){
  p32(p,PL+0x428,g32(p,PL+0x428)+(g32(p,0x138098)<<8));
  p32(p,PL+0x430,g32(p,PL+0x430)+(g32(p,0x1380AC)<<8));
  plan(K_CONVERT,PL+0x428,PL+0x438,0);p[PL+0x448]=0xD;
  a=bear(1);p16(p,PL+0x442,(u16)a);
 }
}
void functest_st05_St05_step_paprika_player_spacing(void){
 static const u32 distances[]={0,0x7F,0x80,0xFFFFFFFFu};
 static const s16 angles[]={-32768,-1,0,0x7F,0x82,0x83,0x800,32767};
 unsigned b,d,e,q,v,place,count=0,controls=0;
 fm_save(&saved);fm_pattern();fm_save(&base);
 ft_hook_Camera_is_blending=busy;ft_hook_Stg_distance_3s16=distance;ft_hook_Bearing_between_svec=bearing;ft_gen_hook=generic;
 for(mutate=0;mutate<2;mutate++)for(place=0;place<2;place++)for(b=0;b<4;b++)
 for(d=0;d<4;d++)for(e=0;e<4;e++)for(q=0;q<8;q++)for(v=0;v<3;v++){
  fm_load(&base);variant=count;rec=0x140000+place*0x10004;
  busyvals[0]=b&1;busyvals[1]=(b>>1)&1;distvals[0]=distances[d];distvals[1]=distances[e];
  anglevals[0]=angles[q];anglevals[1]=angles[(q+v)%8];anglevals[2]=angles[(q+2*v)%8];anglevals[3]=angles[(q+3*v)%8];
  p16(ps1ram,rec+0x56,(u16)(angles[q]+(v==0?-0x83:v==1?0x82:0x83)));
  p16(ps1ram,rec+0xB4,(u16)(0xFFF0+count));
  p32(ps1ram,PL+0x428,100000u+count);p32(ps1ram,PL+0x430,(u32)(-100000-(s32)count));
  p32(ps1ram,0x138098,count&1?0xFFFFFFFEu:3);p32(ps1ram,0x1380AC,count&1?2u:0xFFFFFFFDu);
  fm_save(&want);model();seen=0;st05__St05_step_paprika_player_spacing((StgRec*)(ps1ram+rec));
  FT_CHECK(seen==ncall);fm_save(&got);FT_CHECK(fm_equal(&want,&got));count++;
 }
 FT_CHECK(count==6144);fm_copy(&at[0],&got);FT_CHECK(fm_far_controls(&want,&got,&at[0],&controls)==2 && controls==2);
 ft_hook_Camera_is_blending=NULL;ft_hook_Stg_distance_3s16=NULL;ft_hook_Bearing_between_svec=NULL;ft_gen_hook=NULL;
 fm_load(&saved);fm_save(&got);FT_CHECK(fm_equal(&saved,&got));(void)fm_cmp;
}
