#include "resolve.h"

#include <assert.h>
#include <math.h>
#include <string.h>

static void equal(PcInterpScreen a, PcInterpScreen b) {
    assert(!memcmp(&a.x, &b.x, sizeof a.x));
    assert(!memcmp(&a.y, &b.y, sizeof a.y));
    assert(a.screen == b.screen);
}

static void still(PcInterpVertex *v, PcInterpMotion m, PcResolveReason why, PcInterpReason reason) {
    assert(m.rule == PC_INTERP_NONE && m.why == why && m.verdict == reason);
    assert(!memcmp(m.previous, v->view, sizeof m.previous));
    equal(pc_interp_blend(&m, 0), v->newest);
    equal(pc_interp_blend(&m, .5), v->newest);
}

void edges(void) {
    PcInterpTransform id = {.r = {{4096,0,0},{0,4096,0},{0,0,4096}}};
    PcInterpCamera a = {.view = id, .h = 200}, b = a;
    PcInterpVertex v = {.view = {-3.25, 2, 101}, .newest = {-0.0, 17.5, 123456},
                        .current = id, .previous = &id};
    PcInterpMotion m;
    for (int keyed = 0; keyed <= 1; keyed++) {
        v.keyed = keyed;
        m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
        assert(m.rule == (keyed ? PC_INTERP_KEY : PC_INTERP_WORLD));
        assert(!memcmp(m.previous, v.view, sizeof m.previous));
        equal(pc_interp_blend(&m, 0), v.newest);
        equal(pc_interp_blend(&m, 1), v.newest);
        still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_RESET), PC_REJECTED, PC_INTERP_RESET);
    }
    still(&v, pc_interp_resolve(&v, false, NULL, NULL, PC_INTERP_OK), PC_NO_RECORD, PC_INTERP_OK);
    still(&v, pc_interp_resolve(&v, true, NULL, &b, PC_INTERP_OK), PC_REJECTED, PC_INTERP_NO_CAMERA);
    PcInterpPoint origin = {0}, far = {0,0,1025};
    v.object = pc_interp_object(&origin, &origin, false);
    still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK), PC_REJECTED, PC_INTERP_REUSED_SLOT);
    v.object = pc_interp_object(&origin, &far, true);
    still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK), PC_REJECTED, PC_INTERP_TELEPORT);
    v.object = PC_INTERP_OK;
    v.previous = NULL;
    still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK), PC_REJECTED, PC_INTERP_NEW_OBJECT);
    v.previous = &id;
    v.current.tr[0] = 1;
    v.model[2] = 100;
    /* At and before H/2 the division stops at 131071/65536: the corner stands as if at depth 100. */
    v.model[0] = 40;
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_KEY && m.previous[2] == 100 && m.from.x == 40*131071/65536.0 && m.depth_from == 100 && m.depth_to == 101);
    v.model[2] = -7;
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_KEY && m.previous[2] == -7 && m.from.x == 40*131071/65536.0 && m.depth_from == 100);
    v.model[2] = 201;
    v.model[0] = 13;
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_KEY && m.previous[0] == 13 && m.previous[2] == 201);
    v.keyed = false;
    a.view.tr[2] = 200;
    v.view[2] = -1;
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_WORLD && m.previous[2] == 199 && m.depth_from == 199 && m.depth_to == 100);
    v.view[2] = 101;
    a.view.tr[2] = -102;
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_WORLD && m.previous[2] == -1 && m.depth_from == 100 && m.depth_to == 101);
    a.view.tr[2] = 0;
    a.shift = 1;
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_WORLD && m.previous[2] == 202 && m.previous[0] == -6.5);
    v.carried[1] = 7;       /* it went 7 up the world with its object: 14 of the old camera's units */
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_WORLD && m.previous[0] == -6.5 && m.previous[1] == 4 - 14 && m.previous[2] == 202);
    a.view = (PcInterpTransform){.r = {{0,4096,0},{-4096,0,0},{0,0,4096}}};     /* the world's up was the old camera's right */
    m = pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK);
    assert(m.rule == PC_INTERP_WORLD && m.previous[0] == 4 - 14 && m.previous[1] == 6.5 && m.previous[2] == 202);
    a.view = id;
    v.carried[1] = 0;
    a.shift = 255;
    still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK), PC_OUT_OF_RANGE, PC_INTERP_OK);
    a.shift = 0;
    b.mode = 1;
    still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK), PC_MODE_CHANGE, PC_INTERP_OK);
    b.mode = 0;
    b.view.r[1][1] = 0;
    still(&v, pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK), PC_SINGULAR, PC_INTERP_OK);
    b.view = id;
    v.view[0] = NAN;
    assert(pc_interp_resolve(&v, true, &a, &b, PC_INTERP_OK).why == PC_OUT_OF_RANGE);
}

static PcInterpTransform unpack(const int *data) {
    PcInterpTransform t;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) t.r[i][j] = data[3*i+j];
        t.tr[i] = data[9+i];
    }
    return t;
}

/* Flat arrays keep the Python twin independent of C struct padding.
 * Slot 59 is -1 for a miss, 0 for scenery and 1 for a part; 60 to 62 how far scenery was carried. */
void scene(const int *data, const double *record, double *result) {
    PcInterpCamera a = {.view = unpack(data), .shift = data[24], .h = data[26],
                        .offset = {data[28], data[29]}};
    PcInterpCamera b = {.view = unpack(data+12), .shift = data[25], .h = data[27],
                        .offset = {data[30], data[31]}};
    PcInterpVertex v = {.current = unpack(data+44), .previous = NULL, .keyed = data[59] == 1,
                        .newest = {record[3], record[4], (uint32_t)record[5]}};
    PcInterpTransform prev = unpack(data+32);
    if (v.keyed) v.previous = &prev;
    for (int i = 0; i < 3; i++) {
        v.model[i] = data[56+i];
        v.carried[i] = data[60+i];
        v.view[i] = record[i];
    }
    PcInterpMotion m = pc_interp_resolve(&v, data[59] >= 0, &a, &b, PC_INTERP_OK);
    equal(pc_interp_blend(&m, 1), v.newest);
    result[0] = m.rule;
    for (int i = 0; i < 3; i++) result[1+i] = m.previous[i];
    PcInterpScreen first = pc_interp_blend(&m, 0), half = pc_interp_blend(&m, .5);
    result[4] = first.x;
    result[5] = first.y;
    result[6] = first.screen;
    result[7] = half.x;
    result[8] = half.y;
}

int main(void) {
    edges();
    return 0;
}
