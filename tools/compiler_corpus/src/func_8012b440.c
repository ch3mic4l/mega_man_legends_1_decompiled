typedef struct {
    char kind;
    char pad1;
    char flag;
    char mode;
    char pad4[8];
    char color;
    char pad0d[0xf];
    short x;
    short y;
    char pad20[6];
    short zero;
    int a;
    int b;
    int c;
} EFFECT;

extern EFFECT *Pool_take_class80_object(void);

EFFECT *func_8012b440(short x, short y, char color, short a, short b, short c) {
    EFFECT *e = Pool_take_class80_object();

    if (e) {
        e->kind = 1;
        e->flag = 33;
        e->mode = 2;
        e->color = color;
        e->x = x;
        e->y = y;
        e->zero = 0;
        e->a = a;
        e->b = b;
        e->c = c;
    }
    return e;
}
