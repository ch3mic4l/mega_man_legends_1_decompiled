typedef struct {
    short x, y, w, h;
} RECT;

int D_80059bd8;
int D_80059c3c;
extern RECT D_8005ac30[][20];

extern int LoadImage(RECT *rect, unsigned long *p);

void func_80011680(void) {
    int i;
    RECT *r;

    if (D_80059bd8 != 0) {
        r = D_8005ac30[*(unsigned char *)0x1f800000];
        for (i = 0; i < 20; i++) {
            LoadImage(r++, (unsigned long *)(0x80140000 + (1 - D_80059c3c) * 0x25800 + i * 0x1e00));
        }
    }
}
