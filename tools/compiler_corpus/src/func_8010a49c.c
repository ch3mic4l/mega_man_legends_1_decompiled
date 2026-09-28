typedef struct {
    char pad0[2];
    char type;
} ACTOR;

extern char D_80116dac[];

int func_8010a49c(ACTOR *p, char mode) {
    if (mode != 1) {
        if (p->type == 42) {
            return 64;
        }
        if (p->type == 5) {
            return 320;
        }
        return 384;
    }
    return D_80116dac[p->type];
}
