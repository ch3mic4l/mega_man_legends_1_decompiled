#ifndef PC_CARD_CARD_LOOK_H
#define PC_CARD_CARD_LOOK_H

/* A look at a memory card path before the game starts (the launcher's "Memory cards" page: a typed path and a picked file go through
 * this one function; docs/pc-card.md, "The launcher's look at a card"). Looking only: nothing is created, locked or written, and the
 * file is opened for reading alone. Plain C and stdio for the files' names, sizes and bytes, the same on Linux and Windows; whether
 * the folders on the way and the files can be opened as the start opens them is asked of the card host itself
 * (pc_cardhost_probe_player, card_host.h: it opens and closes, and makes nothing), not decided by a second copy of its rules here.
 *
 * The rules are the card host's (pc_cardhost_plan_player, card_host.c): the path names the player's card NAME; 2.0 plays on its own
 * copy NAME-2.0 beside it (card20_path), made once from NAME. What the host refuses for the file's own sake is refused here in a
 * player's words; what the host refuses for the moment's sake (a card another copy of the game holds, a folder that takes no file)
 * is still said by the start. pc_cardtest compares the two verdicts (host_test.c, test_card_look). */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PC_CARD_LOOK_NEW,           /* no file of that name and no 2.0 card: 2.0 starts a blank card */
    PC_CARD_LOOK_SAVES,         /* a card image with `saves` saves of the US game */
    PC_CARD_LOOK_EMPTY,         /* a card image without one (a note: an empty card is fine) */
    PC_CARD_LOOK_UNFORMATTED,   /* a file of a card's size that is no formatted card (a note: the game offers to format its copy) */
    PC_CARD_LOOK_KEPT,          /* NAME-2.0 is there already: 2.0 keeps it and does not copy NAME again */
    PC_CARD_LOOK_REFUSED,       /* the first refusal: every kind from here on cannot be used */
    PC_CARD_LOOK_OWN = PC_CARD_LOOK_REFUSED, /* one of 2.0's own files (NAME-2.0) */
    PC_CARD_LOOK_FOREIGN,       /* .gme, .vmp, .psv by name */
    PC_CARD_LOOK_SIZE,          /* not 131,072 bytes */
    PC_CARD_LOOK_NOT_FILE,      /* a folder, a link to nowhere or another thing that is no file; or a file where a folder is needed */
    PC_CARD_LOOK_UNREADABLE,    /* cannot be opened or read */
    PC_CARD_LOOK_PATH,          /* no file name, or too long */
    PC_CARD_LOOK_BAD_20         /* the 2.0 card beside it is no card image, or cannot be read or written (the start would refuse it) */
} PcCardLookKind;

typedef struct {
    PcCardLookKind kind;
    int saves;                  /* PC_CARD_LOOK_SAVES: the US saves on the card; PC_CARD_LOOK_KEPT: those on the 2.0 card (-1: it is not formatted) */
    char text[640];             /* one or two sentences for the player, no path before them */
} PcCardLook;

/* `path`: the card's path as the game would be given it (absolute, or relative to the current folder). */
void pc_card_look(const char *path, PcCardLook *out);

/* Tests only (pc_cardtest): `hook` is called with a file's path right before the look opens it to read it, after its size was looked
 * at: the place where a file can get shorter, vanish or lose its access between the two. NULL: none. */
void pc_card_look_set_read_hook(void (*hook)(const char *path));

/* 1 if the look refuses the card */
static inline int pc_card_look_refused(const PcCardLook *look) { return look->kind >= PC_CARD_LOOK_REFUSED; }

#ifdef __cplusplus
}
#endif

#endif /* PC_CARD_CARD_LOOK_H */
