extern signed char D_800c1b62;
short D_800982fa = 0;
short D_800982fc = 0;
short D_800982fe = 0;

void func_8001fde4(void)
{
    signed char state = D_800c1b62;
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
