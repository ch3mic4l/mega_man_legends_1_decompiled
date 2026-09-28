typedef struct {
    int x;
    int y;
    int z;
} VECTOR;

extern int catan(int x);

int func_800310cc(VECTOR *a0, VECTOR *a1) {
    int dz = a1->z - a0->z;
    int dzi = dz >> 12;
    int dx = a1->x - a0->x;
    int result;

    if (dzi > 0) {
        result = catan(dx / dzi) + 0x800;
    } else if (dzi < 0) {
        result = (0x1000 - catan(-dx / dzi)) & 0xFFF;
    } else {
        result = (dx >= 0) ? 0xC00 : 0x400;
    }
    return result;
}
