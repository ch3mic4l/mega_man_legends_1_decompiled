/* Temporary release-chain observer, appended to start_menu_save.c in the job.
 * A child packs the slot. No mutations reach the release replay. */
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
static unsigned pass_no, generation, first, last_play, opened, returned, moved;
static int initial_x, initial_z, available, later;
static int loading;
extern void sweep_pack(void);
void sweep_spawn(void) {
    ++generation;
    if (!loading) first = available = later = 0;
    fprintf(stderr, "\nSW spawn %u %u %u %u\n", generation, pass_no, entrance.b16, entrance.b17);
}
void sweep_gate(int start_edge) {
    PL_WORK *p = (PL_WORK *)Player_work;
    const char *why = reason();
    if (!first) {
        first = pass_no;
        fprintf(stderr, "\nSW first %u %u %u %u %s\n", generation, first,
                (u8)Game_work[0x50], (u8)Game_work[0x51], why ? why : "yes");
    }
    last_play = pass_no;
    if (loading) {
        if (!available) {
            available = 1;
            initial_x = p->pos.x;
            initial_z = p->pos.z;
            trace_world("loaded");
        }
        if (!returned) { initial_x = p->pos.x; initial_z = p->pos.z; }
        if (opened && !returned)
            returned = pass_no;
        if (returned && pass_no > returned + 30 && (p->pos.x != initial_x || p->pos.z != initial_z))
            moved = 1;
        return;
    }
    if (getenv("SW_MENU") && (!start_edge || available)) return;
    if (why || (available && (later || pass_no < first + 900)))
        return;
    if (available)
        later = 1;
    available = 1;
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) abort();
    if (!pid) {
        origin = MENU_SCREEN;
        trace_world("snapshot");
        sweep_pack();
        _exit(0);
    }
    int status;
    if (waitpid(pid, &status, 0) != pid || status) abort();
    fprintf(stderr, "SW save %u %u %d\n", generation, pass_no, later);
}
unsigned sweep_pad(unsigned pass, unsigned mask) {
    pass_no = pass;
    loading = getenv("SW_LOAD") != NULL;
    if (!loading) return mask;
    if (pass > 5000 && pass % 1000 == 0)
        fprintf(stderr, "\nSW debug %u %u %u %u state=%d/%d scene=%d windows=%x fade=%d kind=%d lock=%u\n",
                pass, first, opened, returned, Game_work[0], Game_work[1], D_800C4C48,
                D_80098A58 & 0x0F000000, Fade_timer[0], ((PL_WORK *)Player_work)->kind,
                ((PL_WORK *)Player_work)->fBD);
    if (pass > 5200 && !opened && pass > last_play + 100 && pass % 40 < 6) return 0x4000;
    if (!first) return mask;
    unsigned delta = pass - first;
    if (Game_work[0] == 4 && Game_work[1] == 2 && !opened)
        opened = pass;
    if (returned && pass >= returned + 650) {
        fprintf(stderr, "\nSW end %u %u %u %u %u %u %u %u\n", pass, opened, returned,
                moved, last_play, Game_work[0], Game_work[1], D_800C4C48);
        _exit(0);
    }
    if ((!opened && delta % 50 >= 2 && delta % 50 < 12) ||
        (opened && !returned && pass >= opened + 100 && (pass-opened) % 100 < 10))
        return 8;
    if (returned && pass >= returned + 30 && pass < returned + 42)
        return atoi(getenv("SW_LOAD"));
    return 0;
}
void sweep_refill(int after) {
    extern s8 D_800B5322[];
    if (!loading) return;
    PL_WORK *p = (PL_WORK *)Player_work;
    unsigned char *slots = (unsigned char *)&p->f4F4;
    unsigned slot = (u8)D_800B5322[0];
    if (slot >= 32) abort();
    fprintf(stderr, "\nSW refill %d %u %u %x\n", after, slot,
            slots[8*slot+6] + 256*slots[8*slot+7], digest(slots, 256));
}
