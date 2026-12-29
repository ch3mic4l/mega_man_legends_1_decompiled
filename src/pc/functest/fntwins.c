/* The typed twins of Scene_idle_handler (src/pc/runtime/fntwins.c, docs/pc-port/closure.md, "Typed twins"): the dispatchers call the one filler address through
 * void(StgRec *), void(TitleCtl *) and void(s32 *), and PS1_FN gives each call type the definition of that type. Checked here against the real
 * table: a private R4 table with the filler's address (PS1_KSEG0_BASE + 0x1DEDC), the twins installed as pc_game installs them. Each call type gets its own function
 * and the call runs (nothing is read or written: the argument is a bad pointer on purpose), a type that has no twin (ObjCall) and an address that
 * has none (another function) get the table's function, st11's Stg_spawn_clozer_entry_flag_records (an overlay function that returns s32, reached as StgFn) gets its void twin (selection only: it reads game state), and no twins installed gives the table's function for every type. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "fntwins.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "ps1ptr.h"
#include "r4.h"

void Scene_idle_handler(TitleCtl *ctl);
void Scene_idle_handler_stg(StgRec *arg0);
void Scene_idle_handler_s32(s32 *arg0);
s32 st11__Stg_spawn_clozer_entry_flag_records(StgRec *h);
void St11_spawn_clozer_entry_flag_records_void(StgRec *h);

typedef void S32Fn(s32 *);
typedef void OtherFn(u8 *);

#define FILLER (PS1_KSEG0_BASE + 0x1DEDCu)
#define OTHER (PS1_KSEG0_BASE + 0x17618u)
#define ST11_FN (PS1_KSEG0_BASE + 0x100578u)

static void other_fn(void) {}

typedef void (*Fn)(void);

void functest_fntwins(void) {
    static const Ps1FnEntry e[] = {{OTHER, other_fn}, {FILLER, (Fn)Scene_idle_handler}, {ST11_FN, (Fn)st11__Stg_spawn_clozer_entry_flag_records}};
    static const char *const n[] = {"other_fn", "Scene_idle_handler", "st11:Stg_spawn_clozer_entry_flag_records"};
    static const Ps1FnTable t = {e, n, 3, NULL, 0};

    FT_CHECK(FT_SAME_TYPE(Scene_idle_handler, TitleFn));
    FT_CHECK(FT_SAME_TYPE(Scene_idle_handler_stg, StgFn));
    FT_CHECK(FT_SAME_TYPE(Scene_idle_handler_s32, S32Fn));
    FT_CHECK(FT_SAME_TYPE(St11_spawn_clozer_entry_flag_records_void, StgFn));
    FT_CHECK(pc_fn_twins_count == 5); /* the two Stg_actor_update_fade twins (st09, st0e) are checked by stagefam8_340.c */
    pc_r4_install(&t);

    /* no twins installed: the table's function for every type */
    pc_r4_install_twins(NULL, 0);
    FT_CHECK((Fn)PS1_FN(StgFn, ST11_FN) == (Fn)st11__Stg_spawn_clozer_entry_flag_records);
    FT_CHECK((Fn)PS1_FN(StgFn, FILLER) == (Fn)Scene_idle_handler);
    FT_CHECK((Fn)PS1_FN(S32Fn, FILLER) == (Fn)Scene_idle_handler);

    pc_r4_install_twins(pc_fn_twins, pc_fn_twins_count);
    FT_CHECK((Fn)PS1_FN(StgFn, FILLER) == (Fn)Scene_idle_handler_stg);
    FT_CHECK((Fn)PS1_FN(S32Fn, FILLER) == (Fn)Scene_idle_handler_s32);
    FT_CHECK((Fn)PS1_FN(TitleFn, FILLER) == (Fn)Scene_idle_handler);
    FT_CHECK((Fn)PS1_FN(OtherFn, FILLER) == (Fn)Scene_idle_handler);
    FT_CHECK((Fn)PS1_FN(StgFn, ST11_FN) == (Fn)St11_spawn_clozer_entry_flag_records_void);       /* an overlay function (st11, returns s32): the void twin */
    FT_CHECK((Fn)PS1_FN(TitleFn, ST11_FN) == (Fn)st11__Stg_spawn_clozer_entry_flag_records);
    FT_CHECK((Fn)PS1_FN(StgFn, OTHER) == (Fn)other_fn);
    FT_CHECK((Fn)PS1_FN(S32Fn, OTHER) == (Fn)other_fn);
    /* each runs, through the type it is defined as */
    PS1_FN(StgFn, FILLER)((StgRec *)0);
    PS1_FN(S32Fn, FILLER)((s32 *)0);
    PS1_FN(TitleFn, FILLER)((TitleCtl *)0);

    pc_r4_install_twins(NULL, 0);
    pc_r4_install(NULL);
}
