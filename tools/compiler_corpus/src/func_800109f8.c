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

extern DB D_8005b5a8[2];
extern short D_8001d3d8[];

extern DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h);
extern DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);
extern void func_80010ac4(DB *db);

void func_800109f8(int mode) {
    SetDefDrawEnv(&D_8005b5a8[0].draw, 0, 0, D_8001d3d8[mode], 240);
    SetDefDispEnv(&D_8005b5a8[0].disp, 0, 256, D_8001d3d8[mode], 240);
    SetDefDrawEnv(&D_8005b5a8[1].draw, 0, 256, D_8001d3d8[mode], 240);
    SetDefDispEnv(&D_8005b5a8[1].disp, 0, 0, D_8001d3d8[mode], 240);
    func_80010ac4(&D_8005b5a8[0]);
    func_80010ac4(&D_8005b5a8[1]);
}
