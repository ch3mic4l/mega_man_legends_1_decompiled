typedef struct {
    char pad0[0x16];
    short y;
    char pad1[0x2c];
    short s44;
    char pad2[0x10];
    unsigned short angle;
    char pad3[0x180];
    unsigned short dangle;
    unsigned short base_y;
    char pad4[4];
    short cnt;
    short period;
    short amp;
    short scale;
} ANIM;

extern void func_8002fea4(ANIM *p, int a, int b, int c);
extern int rsin(int x);
extern void Actor_anim_step_primary_b(ANIM *p);

void func_80106218(ANIM *p) {
    int t;
    short unused[4];

    func_8002fea4(p, p->s44, 0, 0);
    p->angle = (p->angle + p->dangle) & 0xfff;
    t = rsin(p->amp * p->cnt);
    p->cnt++;
    p->cnt = p->cnt % p->period;
    p->y = p->base_y + ((p->scale * t) >> 12);
    Actor_anim_step_primary_b(p);
}
