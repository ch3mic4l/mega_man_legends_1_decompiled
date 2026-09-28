typedef struct {
    short x, y, w, h;
} RECT;

typedef struct {
    RECT disp;
    RECT screen;
    unsigned char isinter;
    unsigned char isrgb24;
    unsigned char pad0, pad1;
} DISPENV;

typedef struct {
    RECT clip;
    short ofs[2];
    RECT tw;
    unsigned short tpage;
    unsigned char dtd;
    unsigned char dfe;
    unsigned char isbg;
    unsigned char r0, g0, b0;
    unsigned long pad[16];
} DRAWENV;

typedef struct {
    DISPENV disp;
    DRAWENV draw;
    unsigned long ot[8];
} DB;

extern void ClearOTag(unsigned long *ot, int n);

void func_80010ac4(DB *db) {
    ClearOTag(db->ot, 8);
    db->disp.screen.y = 0;
    db->draw.dtd = 0;
    db->draw.dfe = 0;
    db->draw.isbg = 1;
    db->draw.r0 = 0;
    db->draw.g0 = 0;
    db->draw.b0 = 0;
}
