typedef union {
    unsigned char b[16];
    long w[4];
} COUNTTBL;

typedef struct {
    unsigned char flag0;
    unsigned char pad1;
    unsigned char subtype;
    unsigned char pad3[265];
} EM_ENTRY;

static COUNTTBL D_8009856c;

extern EM_ENTRY D_800bfb20[];
/* Player_work (0x800b51b0, 0x5f4 bytes); only the members this function reads are named. The
   row count of the 8-byte-stride table is not evidenced; 6 rows just keeps it clear of the byte
   at 0x528 that the function reads separately. */
typedef struct {
    signed char pad0[0x170];
    signed char state;
    signed char pad1[0x4F7 - 0x171];
    signed char tbl[6][8];
    signed char pad2;
    signed char level6;
    signed char pad3[0x5F4 - 0x529];
} PLAYER_WORK;

extern PLAYER_WORK Player_work;
extern unsigned char D_800899e0[][16];

int func_80037440(void) {
    int i;
    int state;
    int v;
    int level;
    unsigned char threshold;
    unsigned char count;

    D_8009856c.w[0] = 0;
    D_8009856c.w[1] = 0;
    D_8009856c.w[2] = 0;
    D_8009856c.w[3] = 0;

    state = Player_work.state;

    for (i = 0; i < 16; i++) {
        if (D_800bfb20[i].flag0 & 1) {
            v = D_800bfb20[i].subtype - 128;
            if (v < 16) {
                D_8009856c.b[v]++;
            }
        }
    }

    level = (state == 6) ? Player_work.level6 : Player_work.tbl[state][0];
    if (level >= 4) {
        level = 3;
    }

    threshold = D_800899e0[level][state];
    count = D_8009856c.b[state];
    return threshold > count;
}
