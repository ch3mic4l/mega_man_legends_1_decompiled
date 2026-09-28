union {
    short w;
    struct { char lo, hi; } b;
} D_80098198 = {0};

short func_8001ddc0(unsigned char *a0) {
    D_80098198.b.lo = a0[0];
    D_80098198.b.hi = a0[1];
    return D_80098198.w;
}
