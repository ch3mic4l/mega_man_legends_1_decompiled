typedef void (*CdSyncFn)(unsigned char status, unsigned char *result);

extern CdSyncFn CdSyncCallback(CdSyncFn func);

char D_80059bc8;
char D_80059bd4;
char D_80059bdc;

void func_800118cc(char mode) {
    CdSyncCallback(0);
    if (mode == 2) {
        D_80059bd4 = 1;
        D_80059bc8 = 0;
    } else {
        D_80059bc8 = 128;
        D_80059bdc |= 8;
    }
}
