unsigned char D_80059c50;
unsigned char D_80059c51;
unsigned char D_80059c54;
unsigned char D_80059c55;

extern void func_80011f88(unsigned char level);

void func_80012094(void) {
    switch (D_80059c51) {
    case 0:
        D_80059c54 += 4;
        if (D_80059c54 >= 128) {
            D_80059c51++;
            D_80059c54 = 128;
        }
        func_80011f88(D_80059c54);
        break;
    case 1:
        D_80059c55++;
        if (D_80059c55 == 100) {
            D_80059c54 = 128;
            D_80059c55 = 0;
            D_80059c51++;
        }
        func_80011f88(128);
        break;
    case 2:
        D_80059c54 -= 4;
        if (D_80059c54 >= 128) {
            D_80059c51 = 0;
            D_80059c54 = 0;
            D_80059c50++;
        }
        func_80011f88(D_80059c54);
        break;
    }
}
