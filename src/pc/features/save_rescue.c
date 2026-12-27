#include "save_rescue.h"
#include "stagedata.h"
#include "startscr.h"
#include "scene.h"

/* The first builds with Save anywhere let the player save in the middle of a
 * mission whose enemies only its opening scene makes. Continue brings back
 * the locked doors but not the enemies. Each row is such a mission: with
 * `begun` set and `won` clear, Continue takes `begun` back, so the mission
 * starts again. Life, money, items and all other story flags stay as saved.
 *
 * No save of the original meets a row. Downtown attack: the original saves in
 * the support car or when a message script asks for it. The car is in the
 * spawn list of area 0 only (St05_entry_spawn_lists), no script of area 1
 * asks, and all doors of area 1 are locked during the attack. */
static const struct {
    unsigned char stage, area;
    unsigned short begun, won;
} missions[] = {
    {5, 1, 9, 0x59}, /* the robot attack on Downtown: Stg_step_uptown_attack */
};

int pc_save_rescue(void) {
    enum { STAGE = 0x50, AREA = 0x51, RESTORING = 0x82 }; /* PS1-layout: Game_work */
    enum { STEPS = 0x600, STEPS_END = 0x800 };

    /* Set by the load screen and cleared by Game_entry_state after the first
     * stage step, so walking in never comes here. */
    if (!(Game_work[RESTORING] & 1))
        return 0;
    for (unsigned i = 0; i < sizeof missions / sizeof *missions; ++i) {
        if ((u8)Game_work[STAGE] != missions[i].stage || (u8)Game_work[AREA] != missions[i].area ||
            !Sce_flag_test(missions[i].begun) || Sce_flag_test(missions[i].won))
            continue;
        Sce_flag_clear(missions[i].begun);
        /* The steps inside a mission. Walking in clears them all
         * (Scene_transition_reset), but Continue keeps the saved ones, and a
         * late save would skip the scenes that wait for them. */
        for (unsigned n = STEPS; n < STEPS_END; ++n)
            Sce_flag_clear(n);
        return missions[i].begun;
    }
    return 0;
}
