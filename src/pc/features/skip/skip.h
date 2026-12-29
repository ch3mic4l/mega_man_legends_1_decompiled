#ifndef PC_FEATURES_SKIP_H
#define PC_FEATURES_SKIP_H

#include "common.h"
#include "ps1ptr.h"

/* 2.0's Skip cutscene (docs/pc-port/video.md, "Skip cutscene"; docs/design-2.0/cutscene-skip.md, option C). Start skips the opening directly. In other cutscenes it shows the prompt,
 * holding OK for three seconds skips the scene: by the game's own skip where that is allowed, else by running the scene fast, unseen and
 * muted. Until the option is first turned on nothing is installed; turned off again, the handler only calls the one it stands in front of. */

/* What the skip needs from the program; no SDL type here. */
typedef struct {
    int (*ok_held)(void);       /* OK is held in this pass (pc_input_ok_held); called once a pass */
    u16 (*ok_bits)(void);       /* the PC_PAD_ bits that inputs bound to OK put into the pad mask: none for a key that is OK alone */
    void (*prompt)(int up);     /* the prompt came up or went away: OK is read as in a text box while it is up */
    void (*unseen)(int on);     /* stop pacing and showing the game's picture, and silence the output; 0: both back */
} PcSkipHost;
NATIVE_ONLY(PcSkipHost);

/* The first turn-on: takes the hook at the start of Pads_update, in front of the handler there. Once, before or while the game runs. */
void pc_skip_start(const PcSkipHost *host);
/* Off and on again, at any time after pc_skip_start. Off ends a prompt or a skip at once; a button hidden from the game stays hidden until it
 * is let go, so the game never sees a press the player did not make for it. */
void pc_skip_set(int on);

/* For the prompt, read only. */
typedef enum { PC_SKIP_HIDDEN, PC_SKIP_SHOWN, PC_SKIP_SKIPPING } PcSkipShow;
typedef struct {
    PcSkipShow show;
    float progress;             /* 0 to 1: how much of the hold is done; 1 while skipping */
    int unseen;                 /* the scene runs fast behind a black window; its own skip keeps its picture */
} PcSkipState;
NATIVE_ONLY(PcSkipState);
PcSkipState pc_skip_state(void);

/* What is known of a scene's own skip (skip_scenes.c), by stage and scene mode. */
typedef struct {
    u8 stage, mode;
    u8 seen_only;               /* 1 when the comparison covered only a repeat viewing */
} PcSkipScene;
NATIVE_ONLY(PcSkipScene);
extern const PcSkipScene pc_skip_own_scenes[];
extern const int pc_skip_own_scene_count;

/* Scenes that are a service, no cutscene: the talk with a shop's keeper (skip_scenes.c). No prompt there. */
typedef struct {
    u8 stage, mode;
} PcSkipShop;
NATIVE_ONLY(PcSkipShop);
extern const PcSkipShop pc_skip_shops[];
extern const int pc_skip_shop_count;

/* The text commands that read the pad (skip_waits.c). */
typedef struct {
    u8 op;
    u8 press;                   /* 1: only a new press gets past it, so it is the player's and a skip stands still there */
    const char *handler;
} PcSkipWait;
NATIVE_ONLY(PcSkipWait);
extern const PcSkipWait pc_skip_waits[];
extern const int pc_skip_wait_count;

/* A window stands at a command that needs a new press. */
int pc_skip_asks(void);
/* A scene runs and the pad moves the player: a round of a mini-game. A scene takes the player first (Actor_end_check) and gives them back
 * with Actor_work_clear, at its end or for such a round. */
int pc_skip_player_plays(void);

/* Times in vertical blanks of the game's clock, 60 a second. */
#define PC_SKIP_HOLD 180            /* OK held this long skips */
#define PC_SKIP_IDLE 300            /* the prompt goes away after this long without OK */
#define PC_SKIP_TAP 30              /* a shorter press of OK is meant for the text: it does not keep the prompt up */
#define PC_SKIP_OWN_WAIT 120        /* the scene has not taken its own skip: run it fast */
#define PC_SKIP_OWN_END 300         /* it took it and is still going: run the rest fast */
#define PC_SKIP_STALL 3600          /* running fast and nothing moved on: it waits for something a skip cannot give */
#define PC_SKIP_LIMIT 36000         /* the longest a scene is run fast */

#endif /* PC_FEATURES_SKIP_H */
