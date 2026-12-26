/* Diagnostic release-chain observer, appended to start_menu_save.c in the job.
 * A child packs the slot. No mutations reach the release replay. */
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
static unsigned pass_no, generation, first, last_play;
static int available, later;
static int loading;
extern void sweep_pack(void);
void sweep_spawn(void) {
    ++generation;
    if (!loading) first = available = later = 0;
    fprintf(stderr, "\nSW spawn %u %u %u %u\n", generation, pass_no, entrance.b16, entrance.b17);
}
extern u32 Pool_class40_in_use;
static void mission(void) {
    fprintf(stderr, "\nMISSION %u %u %u.%u.%u", generation, pass_no,
            (u8)Game_work[0x50], (u8)Game_work[0x51], (u8)Game_work[0x52]);
    for (int big=0; big<2; big++) {
        u32 bits = big ? Pool_class40_in_use : Pool_class20_in_use;
        for (int i=0; i<(big ? 4 : 16); i++) {
            u8 *r = big ? Pool_class40_records+i*0x5a4 : D_8009F108+i*0x3c0;
            if (((bits << i) >> 31) && (r[0]&r[6]&1) && *(s16 *)(r+0x6e)>0)
                fprintf(stderr," %c%02x", big?'B':'F',r[2]);
        }
    }
    fprintf(stderr," /");
    const unsigned flags[] = {1,2,6,9,0xc,0x10,0x17,0x1b,0x1c,0x1d,0x1f,0x26,0x27,0x2c,0x30,0x34,0x41,0x50,0x52,0x53,0x58,0x59,0x66,0x67,0x68,0x6c,0x604,0x606,0x611,0x620,0x621,0x630,0x640,0x641,0x660};
    for (unsigned i=0; i<sizeof flags/sizeof *flags; ++i)
        if (Sce_flag_test(flags[i])) fprintf(stderr," %x",flags[i]);
    fprintf(stderr," /%s\n", reason() ? reason() : "yes");
}
void sweep_gate(int start_edge) {
    const char *why = reason();
    if (!first) {
        first = pass_no;
        fprintf(stderr, "\nSW first %u %u %u %u %s\n", generation, first,
                (u8)Game_work[0x50], (u8)Game_work[0x51], why ? why : "yes");
    }
    last_play = pass_no;
    if (loading) {
        if (generation == 1 && (pass_no-first)%20 == 0) mission();
        return;
    }
    if (getenv("SW_ROAD") && (u8)Game_work[0x50] == 10 && pass_no > 31000 &&
        (!Sce_flag_test(0x10) || pass_no <= 34453)) return;
    if (getenv("SW_MENU") && (!start_edge || available)) return;
    if (why || (available && (later || pass_no < first + 900)))
        return;
    if (available)
        later = 1;
    available = 1;
    mission();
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
void sweep_scene(int mode) {
    if (loading && (u8)Game_work[0x50] == 6 && mode == 0x1A)
        fprintf(stderr,"\nHALL 1A 10=%d 19=%d\n",!!Sce_flag_test(0x10),!!Sce_flag_test(0x19));
}
/* Follow the outbound road in reverse using only pad input. */
#include <math.h>
static unsigned walk_road(unsigned pass) {
    static int stage[3000], x[3000], z[3000], yaw[3000], n, i, last, stuck;
    PL_WORK *pl = (PL_WORK *)Player_work;
    int s = (u8)Game_work[0x50];
    if (!n) {
        FILE *f = fopen("build/pc/sweep/road", "r");
        if (!f) abort();
        while (n < 3000 && fscanf(f, "%d%d%d%d", stage+n, x+n, z+n, yaw+n) == 4) n++;
        if (!n || !feof(f) || fclose(f)) abort();
    }
    if (pass >= first+10000 || (s == 6 && Sce_flag_test(0x13))) {
        fprintf(stderr,"\nSW end %u\n", pass);
        _exit(0);
    }
    if (pass % 100 == 0 || s != last)
        fprintf(stderr,"\nROAD %u %d %d %d %d %d yaw%d hp%d point%d\n",
                pass,s,Game_work[0x51],pl->pos.x,pl->pos.y,pl->pos.z,pl->rot.y,pl->life,i);
    if (s != last) {
        last = s;
        for (i=0; i<n && stage[i]!=s; ++i) {}
        stuck = 0;
    }
    if (pass > last_play+80 || i==n) return pass%32<5 ? 0x4000 : 0;
    while (yaw[i]<0 && (stuck > 145 || (abs(x[i]-pl->pos.x)<180 && abs(z[i]-pl->pos.z)<180))) {
        if (++i==n) abort();
        stuck = 0;
    }
    int dx = x[i]-pl->pos.x, dz = z[i]-pl->pos.z;
    int target = yaw[i];
    if (target>=0 && abs(dx)<115 && abs(dz)<115) {
        int e = ((target-pl->rot.y+2048)&4095)-2048;
        if (abs(e)>80) return e>0 ? 0x800 : 0x400;
        /* Close the last step if the interaction probe is still short. */
        return (pass%12<5 ? 0x2000 : 0) | (pass%24<3 ? 16 : 0);
    }
    double a = pl->rot.y * (6.283185307179586/4096);
    double forward = -dx*sin(a)-dz*cos(a), left = dx*cos(a)-dz*sin(a);
    double threshold = hypot(dx,dz)*0.38;
    ++stuck;
    return (forward>threshold ? 16 : forward < -threshold ? 64 : 0) |
           (left>threshold ? 128 : left < -threshold ? 32 : 0) |
           (stuck>35 && stuck%56<20 ? 0x4000 : 0);
}

unsigned sweep_pad(unsigned pass, unsigned mask) {
    pass_no = pass;
    static int won;
    if (!won && (u8)Game_work[0x50] == 25 && Sce_flag_test(0x52)) {
        fprintf(stderr,"\nWIN52 %u\n",pass);
        won = 1;
    }
    loading = getenv("SW_LOAD") != NULL;
    if (!loading) {
        if (getenv("SW_TRACK") && pass > 14000 && pass % 8 == 0) {
            PL_WORK *pl = (PL_WORK *)Player_work;
            fprintf(stderr, "\nTRACK %u %d %d %d %d\n", pass, (u8)Game_work[0x50],
                    pl->pos.x, pl->pos.z, pl->rot.y);
        }
        return mask;
    }
    if (*getenv("SW_LOAD") == 'r' && first) return walk_road(pass);
    if (first && pass >= first + 1800) {
        fprintf(stderr,"\nSW end %u\n",pass);
        _exit(0);
    }
    if (pass > 5200 && pass > last_play + 100 && pass % 40 < 6) return 0x4000;
    if (!first) return mask;
    unsigned t = pass-first;
    unsigned seed = atoi(getenv("SW_LOAD"));
    unsigned dir = (seed*1664525u + t/80*1013904223u) >> 30;
    return (t%20 < 7 ? 0x8000 : 0) | (16u<<dir) | (t%120<60 ? 2 : 0);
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
