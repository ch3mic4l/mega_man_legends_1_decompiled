typedef struct {
    char pad0[4];
    unsigned char step;
} SCRIPT;

extern int Sce_flag_test(int no);
extern void func_8001dde4(int no);

void func_80100778(SCRIPT *p) {
    switch (p->step) {
    case 0:
        func_8001dde4(52);
        p->step++;
        break;
    case 1:
        if (Sce_flag_test(1541)) {
            func_8001dde4(53);
            p->step++;
        }
        break;
    case 2:
        if (Sce_flag_test(1542)) {
            func_8001dde4(54);
            p->step++;
        }
        break;
    case 3:
        if (Sce_flag_test(1543)) {
            func_8001dde4(55);
            p->step++;
        }
        break;
    case 4:
        break;
    }
}
