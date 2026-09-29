/* Game_work (0x800c1b10, 0x210 bytes); only the member this function reads is named */
typedef struct {
    unsigned char pad0[0x52];
    signed char state;
    unsigned char pad1[0x210 - 0x53];
} GAME_WORK;

extern GAME_WORK Game_work;
short D_800982fa = 0;
short D_800982fc = 0;
short D_800982fe = 0;

void func_8001fde4(void)
{
    signed char state = Game_work.state;
    short value;

    if (state == 4) {
        goto set196;
    }
    if (state >= 5) {
        if (state == 11) {
            goto set196;
        }
        return;
    }
    if (state < 0) {
        return;
    }
    value = 195;
    goto store;

set196:
    value = 196;
store:
    D_800982fe = value;
    D_800982fc = value;
    D_800982fa = value;
}
