typedef struct {
    int cmd;
    int arg0;
    int arg1;
    int arg2;
} CMDQ;

extern int CdInit(void);
extern void func_80011c84(int op, void *buf, void *res);

unsigned char D_80059bc8;
unsigned char D_80059bc9;
unsigned char D_80059bca;
unsigned char D_80059bcb;
unsigned char D_80059bd4;
unsigned char D_80059c48;
unsigned char D_80059c74;
extern unsigned char D_80059c40[];
int D_80059bb4;
int D_80059bd8;
int D_80059c00;
int D_80059c20;
int D_80059c24;
CMDQ *D_80059c08;
CMDQ *D_80059c38;
extern CMDQ D_8005b348[16];

void func_80011004(void) {
    int i;

    while (CdInit() == 0)
        ;
    D_80059bca = 0;
    D_80059c00 = 0;
    D_80059bc8 = 0;
    D_80059c74 = 7;
    D_80059bcb = 0;
    D_80059c48 = 0;
    D_80059bca = 0;
    func_80011c84(14, &D_80059bcb, D_80059c40);
    D_80059bd4 = 1;
    for (i = 240; i >= 0; i -= 16) {
        *(int *)((char *)D_8005b348 + i) = 0;
    }
    D_80059c38 = D_8005b348;
    D_80059c08 = D_8005b348;
    D_80059bb4 = 0;
    D_80059bd8 = 0;
    D_80059c24 = 0;
    D_80059c20 = 0;
    D_80059bc9 = 0;
}
