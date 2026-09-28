typedef struct {
    unsigned char id;
    unsigned char mode;
    unsigned short raw;
    unsigned long buf;
    unsigned char pad8[28];
    unsigned char type;
    unsigned char flags;
    unsigned short cur;
    unsigned short prev;
    unsigned short push;
    unsigned short rel;
    unsigned char pad2e[2];
    unsigned long saved;
    unsigned char pad34[2];
    unsigned char turbo;
} PADSLOT;

void func_80010b14(PADSLOT *p) {
    int flags;
    int carry;

    if (p->id == 255) {
        p->type = 255;
        p->flags = 0;
        p->cur = 0;
        p->saved = 0;
        *(unsigned long *)&p->prev = 0;
        return;
    }
    p->type = p->mode >> 4;
    p->prev = p->cur;
    p->saved = p->buf;
    p->cur = ~p->raw;
    p->push = p->cur & ~p->prev;
    p->rel = p->prev & ~p->cur;
    if ((p->flags & 3) == 1) {
        p->turbo = 1;
    }
    if ((p->flags & 3) == 2) {
        p->turbo = 0;
    }
    flags = p->flags;
    carry = (flags & 1) << 1;
    p->flags = (flags & 0xfd) | carry;
}
