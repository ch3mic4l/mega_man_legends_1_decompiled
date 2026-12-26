#include "save_rescue.h"
#include "stagedata.h"
#include "startscr.h"
#include "scene.h"

/* The first builds with Save anywhere let the player save where the story
 * then waits for something only an earlier scene makes. Continue brings back
 * the locked doors but not what opens them. With `begun` set and `won` clear,
 * such a save is repaired in one of two ways:
 * - Continue takes `begun` back, so the mission starts again.
 * - WIN: the fight is already won and only its last cue is lost, so Continue
 *   sets `won`.
 * Life, money, items and all other story flags stay as saved.
 *
 * No save of the original meets a row. It saves in the support car or when a
 * message script asks for it. No script of these stages asks.
 * - Downtown: the car is in the spawn list of area 0 only
 *   (St05_entry_spawn_lists), and all doors of area 1 are locked.
 * - City Hall raid, Woods, Uptown: no list of these areas has the car, and
 *   the doors are locked from `begun` to `won`. */
enum { RESTART, WIN };
static const struct {
    unsigned char stage, area, repair;
    unsigned short begun, won;
} missions[] = {
    {5, 1, RESTART, 9, 0x59},        /* the robot attack on Downtown: Stg_step_uptown_attack */
    {6, 2, RESTART, 0x626, 0x640},   /* City Hall raid, the last machine falls: Stg_step_raid_progress_cues */
    {0xA, 0, WIN, 0x604, 0x10},      /* Woods, the boss is dead: Stg_step_woods_boss_exit_cue */
    {0x19, 0, RESTART, 0x34, 0x52},  /* Uptown, scene 41 makes the boss: St19_set_flag_34_transition_41 */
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
        if (missions[i].repair == WIN) {
            Sce_flag_set(missions[i].won);
            return missions[i].won;
        }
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
