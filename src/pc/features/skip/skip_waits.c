/* The text commands that read the pad: the one place that says at which a skip stands still. docs/design-2.0/cutscene-skip.md, "Where running fast
 * stops", has them with the waits outside the text (pc_skip_player_plays, the main states) and every other pad reader of the game;
 * tests/test_pc_skip.py checks both lists against the game's code. */
#include "skip.h"

const PcSkipWait pc_skip_waits[] = {
    {0x97, 1, "Moji_cmd_97_choice_select"},
    {0xE8, 1, "Moji_cmd_97_choice_select"},
    {0xEA, 1, "Moji_cmd_97_choice_select"},
    {0xCE, 1, "Moji_cmd_CE_name_entry"},
    {0xD9, 1, "Moji_cmd_D9_choice_answer"},
    {0xDC, 1, "Moji_cmd_DC_list_choice_answer"},
    {0xE2, 1, "Moji_cmd_E2_answer_branch"},
    {0xE4, 1, "Moji_cmd_E4_answer_swap"},
    {0xE9, 1, "Moji_cmd_E9_number_entry"},
    {0xEC, 1, "Moji_cmd_EC_swap_answers"},
    {0x9F, 0, "Moji_cmd_9F_wait_button"},   /* a held button is enough, and running fast holds two */
};
const int pc_skip_wait_count = sizeof(pc_skip_waits) / sizeof(pc_skip_waits[0]);
