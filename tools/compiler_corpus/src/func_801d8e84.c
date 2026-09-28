extern unsigned char D_801dc20a;
extern short D_801dc29c;
extern int D_801dc208;
extern int D_800a8a58;

extern void func_8005382c(int a, int b, int c);
extern void func_801d8f68(void);
extern void func_801dab58(void);

void func_801d8e84(void) {
    switch (D_801dc20a) {
    case 0:
        func_8005382c(0, 0x801e4000, 15);
        func_8005382c(1, 0x801e4000, 16);
        D_801dc29c = 8;
        D_801dc20a++;
        break;
    case 1:
        if (D_800a8a58 >= 0) {
            D_801dc20a = D_800a8a58 + 2;
        }
        break;
    case 2:
        func_801d8f68();
        break;
    case 3:
        func_801dab58();
        break;
    case 4:
        D_801dc208 = 0x203;
        break;
    }
}
