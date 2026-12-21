union {
    short w;
    struct { char lo, hi; } b;
} Load_halfword_buf_lo = {0};

short func_8001ddc0(unsigned char *a0) {
    Load_halfword_buf_lo.b.lo = a0[0];
    Load_halfword_buf_lo.b.hi = a0[1];
    return Load_halfword_buf_lo.w;
}
