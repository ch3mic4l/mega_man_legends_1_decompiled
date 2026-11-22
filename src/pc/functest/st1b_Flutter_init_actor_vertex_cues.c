/* DATA-OK: synthetic fixtures. The two 176 B family copies OR byte 0
 * with 2, call F9C4(rec,NULL), then branch on scene byte C4C49 == 48.
 * They write the corresponding pair of table addresses, scale words
 * 158/15C=02000200/42100200 and increment byte 8. Both branch outcomes,
 * including a scene change inside F9C4, are covered for each copy. */
#include "ftcov1d_fixture.h"
void st1b__Flutter_init_actor_vertex_cues(StgRec *);
void st1b__Flutter_init_scene_animation_tracks(StgRec *);
static int second_copy;
static void model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    unsigned dst = second_copy ? 0x113ebc : 0x113ea4;
    unsigned a, b;
    r[0]|=2;
    fc_event(FTG_F9C4, FC_REC, 0, 0, 0);
    if (im[FC_SCENE] == 0x48) {
        a = second_copy ? PS1_A(ps1ram+0x10e9b0) : PS1_A(ps1ram+0x10e87c);
        b = second_copy ? PS1_A(ps1ram+0x10e9d0) : PS1_A(ps1ram+0x10e89c);
    } else {
        a = second_copy ? PS1_A(ps1ram+0x10ea14) : PS1_A(ps1ram+0x10e8c0);
        b = second_copy ? PS1_A(ps1ram+0x10ea28) : PS1_A(ps1ram+0x10e8cc);
    }
    fc_w32(im+dst,a); fc_w32(im+dst+4,b);
    fc_w32(r+0x158,0x02000200); fc_w32(r+0x15c,0x42100200); r[8]++;
}
static void first(void) { st1b__Flutter_init_actor_vertex_cues((StgRec *)(ps1ram+FC_REC)); }
static void second(void) { st1b__Flutter_init_scene_animation_tracks((StgRec *)(ps1ram+FC_REC)); }
void functest_st1b_Flutter_init_actor_vertex_cues(void) {
    second_copy=0; fc_run(model,first);
    second_copy=1; fc_run(model,second);
}
