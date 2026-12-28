#include "save_rescue.h"
#include "stagedata.h"
#include "startscr.h"
#include "scene.h"

/* The first builds with Save anywhere let the player save where the story
 * then waits for something only an earlier scene makes. Continue brings back
 * the locked doors but not what opens them. With `begun` set and `won` clear,
 * such a save is repaired in one of two ways:
 * - Continue takes `begun` back, so the mission starts again. In Uptown it
 *   also opens the doors the mission shut behind the player.
 * - WIN: the fight is already won and only its last cue is lost, so Continue
 *   sets `won`. The talk after the fight and the Bonnes' scene on the way out
 *   are not shown: only the visit that starts the fight can start them
 *   (St0a_step_woods_entry_flags). The doors of the Woods are open after
 *   Continue, so the player may have saved again anywhere else since: this
 *   row looks at the two flags only.
 * Life, money, items and all other story flags stay as saved.
 *
 * No save of the original meets a row. It saves in the support car or when a
 * message script asks for it. No script of these stages asks.
 * - Downtown: the car is in the spawn list of area 0 only
 *   (St05_entry_spawn_lists), and all doors of area 1 are locked.
 * - City Hall raid, Woods, Uptown: no list of these areas has the car, and
 *   the doors are locked from `begun` to `won`. So no save of the original,
 *   in any place, has the Woods' `begun` without its `won`. One function sets
 *   both (Stg_step_woods_boss_exit_cue) and nothing clears them. */
enum { RESTART, WIN };
enum { ANYWHERE = 0xFF };
static const struct {
    unsigned char stage, area, repair;
    unsigned short begun, won;
} missions[] = {
    {5, 1, RESTART, 9, 0x59},        /* the robot attack on Downtown: Stg_step_uptown_attack */
    {6, 2, RESTART, 0x626, 0x640},   /* City Hall raid, the last machine falls: Stg_step_raid_progress_cues */
    {ANYWHERE, 0, WIN, 0x26, 0x10},  /* Woods, the boss is dead: Stg_step_woods_boss_exit_cue */
    {0x19, 0, RESTART, 0x34, 0x52},  /* Uptown, scene 41 makes the boss: St19_set_flag_34_transition_41 */
};

/* The doors between Uptown's street and the square with the boss. The end of
 * scene 41 breaks these map cells (St19_finish_cd_scene_and_request_entry),
 * and the save keeps that. Choice 3 is the cell as it is on the disc.
 * Continue loads the map after the repair, so the doors are open at once. */
enum { UPTOWN = 0x19, AS_ON_DISC = 3 };
static const unsigned char uptown_doors[] = {0x1B, 0x1C, 0x1D, 0x25, 0x26, 0x27};
s32 Stage_choice_set(s32 stage, s32 record, s32 state);

int pc_save_rescue(void) {
    enum { STAGE = 0x50, AREA = 0x51, RESTORING = 0x82 }; /* PS1-layout: Game_work */
    enum { STEPS = 0x600, STEPS_END = 0x800 };

    /* Set by the load screen and cleared by Game_entry_state after the first
     * stage step, so walking in never comes here. */
    if (!(Game_work[RESTORING] & 1))
        return 0;
    for (unsigned i = 0; i < sizeof missions / sizeof *missions; ++i) {
        if ((missions[i].stage != ANYWHERE && ((u8)Game_work[STAGE] != missions[i].stage || (u8)Game_work[AREA] != missions[i].area)) ||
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
        if (missions[i].stage == UPTOWN)
            for (unsigned n = 0; n < sizeof uptown_doors; ++n)
                Stage_choice_set(UPTOWN, uptown_doors[n], AS_ON_DISC);
        return missions[i].begun;
    }
    return 0;
}
