typedef struct {
    unsigned int flags;
    int data;
} SLOT;

typedef struct {
    char pad0[0xbd];
    unsigned char info;
    char pad1[0xe];
    SLOT slot[1];
} OBJ;

int func_800d91fc(OBJ *p) {
    unsigned char i;
    unsigned char n = p->info >> 3;

    for (i = 0; i < n; i++) {
        if ((p->slot + i)->flags & 0xff000000) {
            return 1;
        }
    }
    return 0;
}
