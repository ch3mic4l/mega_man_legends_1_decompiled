extern short func_80030d30(unsigned char *a0, unsigned char *a1, short a2, short a3, short a4);

short func_80030cf0(unsigned char *a0, unsigned char *a1, short a2, short a3, short a4) {
    return func_80030d30(a0 + 0x14, a1 + 0xC4, a2, a3, a4);
}
