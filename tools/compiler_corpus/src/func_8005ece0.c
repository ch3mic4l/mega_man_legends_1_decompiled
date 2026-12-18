extern int func_80061e0c(int *a0);
/* incomplete types: the true extents are unknown, so cc1 emits no size */
extern unsigned int D_80098A58[];
extern unsigned short Pad_state_port1_edge[];

int func_8005ece0(int *a0) {
    unsigned int flags;
    int result;

    func_80061e0c(a0);
    flags = D_80098A58[0];

    if (flags & 0x40000000) {
        switch (flags & 0xFF) {
        case 0: result = 2; break;
        case 1: result = 3; break;
        case 2: result = 4; break;
        case 3: result = 5; break;
        case 4: result = 6; break;
        case 5: result = 8; break;
        default: return 0;
        }
    } else if (Pad_state_port1_edge[0] & 1) {
        result = 7;
    } else if (Pad_state_port1_edge[0] & 8) {
        result = 8;
    } else {
        return 0;
    }

    *a0 = result;
    return 0;
}
