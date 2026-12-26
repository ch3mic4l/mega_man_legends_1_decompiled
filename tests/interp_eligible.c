#include "eligible.h"

#include <assert.h>
#include <string.h>

static void follow(void) {
    PcFollowHistory track = {0};
    PcInterpPoint p = {32760, 0, 0};

    assert(!pc_interp_follow_cut(&track, p, true));
    p.x = -32648; /* +128 across the signed boundary */
    assert(!pc_interp_follow_cut(&track, p, true));
    p.x += 132;
    assert(pc_interp_follow_cut(&track, p, true));
    p.x += 129;
    assert(pc_interp_follow_cut(&track, p, true));
    for (int speed = 3; speed <= 180; speed += 3) {
        p.y += speed;
        assert(!pc_interp_follow_cut(&track, p, true));
    }
    p.y -= 180;
    assert(pc_interp_follow_cut(&track, p, true));
    p.z += 500;
    assert(!pc_interp_follow_cut(&track, p, false));
    track = (PcFollowHistory){0};
    assert(!pc_interp_follow_cut(&track, p, true));
    p.x += 128;
    p.y++;
    assert(pc_interp_follow_cut(&track, p, true));
}

int main(void) {
    follow();
    PcInterpPass a = {.stage = 1, .area = 2, .vblanks = 2, .full_clear = true, .has_camera = true};
    PcInterpPass b = a;
    assert(pc_interp_eligible(NULL, &b) == PC_INTERP_FIRST);
    assert(pc_interp_eligible(&a, &b) == PC_INTERP_OK);

    /* Each case changes just one fact. Neither endpoint may be a loading picture. */
#define CHECK_PAIR(field, value, reason) do { \
    b = a; b.field = (value); \
    assert(pc_interp_eligible(&a, &b) == (reason)); \
    assert(pc_interp_eligible(&b, &a) == (reason)); \
} while (0)
    CHECK_PAIR(skip_scene_draw, true, PC_INTERP_SKIP_SCENE);
    CHECK_PAIR(skip_draw_otag, true, PC_INTERP_SKIP_OTAG);
    CHECK_PAIR(skip_put_env, true, PC_INTERP_SKIP_ENV);
    CHECK_PAIR(prim_bank, 2, PC_INTERP_BANK);
    CHECK_PAIR(menu, true, PC_INTERP_MENU);
    CHECK_PAIR(display_24bit, true, PC_INTERP_MOVIE);
    CHECK_PAIR(full_clear, false, PC_INTERP_NO_CLEAR);
    CHECK_PAIR(has_camera, false, PC_INTERP_NO_CAMERA);
    CHECK_PAIR(stage, 2, PC_INTERP_STAGE);
    CHECK_PAIR(area, 3, PC_INTERP_AREA);
    CHECK_PAIR(eye.x, PC_INTERP_EYE_LIMIT, PC_INTERP_OK);
    CHECK_PAIR(eye.y, -PC_INTERP_EYE_LIMIT - 1, PC_INTERP_EYE);
    CHECK_PAIR(eye.z, PC_INTERP_EYE_LIMIT + 1, PC_INTERP_EYE);
    CHECK_PAIR(yaw, PC_INTERP_TURN_LIMIT, PC_INTERP_OK);
    CHECK_PAIR(yaw, PC_INTERP_TURN_LIMIT + 1, PC_INTERP_YAW);
    CHECK_PAIR(yaw, 0xfff, PC_INTERP_OK);
    CHECK_PAIR(pitch, -PC_INTERP_TURN_LIMIT, PC_INTERP_OK);
    CHECK_PAIR(pitch, -PC_INTERP_TURN_LIMIT - 1, PC_INTERP_PITCH);
    a.eye.x = 32767;
    CHECK_PAIR(eye.x, -32768, PC_INTERP_OK);
    CHECK_PAIR(eye.x, -32768 + 1392, PC_INTERP_OK);
    CHECK_PAIR(eye.x, -32768 + 1393, PC_INTERP_EYE);
    assert(pc_interp_object(&a.eye, &b.eye, true) == PC_INTERP_TELEPORT);
    a.eye.x = 0;
    a.eye.y = a.eye.z = -32768;
    CHECK_PAIR(eye.y, 32767, PC_INTERP_OK);
    CHECK_PAIR(eye.z, 32767, PC_INTERP_OK);
    a.eye.y = a.eye.z = 0;
#undef CHECK_PAIR

    b = a;
    b.eye.x = PC_INTERP_EYE_LIMIT;
    b.eye.z = 1;
    assert(pc_interp_eligible(&a, &b) == PC_INTERP_EYE);
    b = a;
    b.camera_reset = true;
    assert(pc_interp_eligible(&a, &b) == PC_INTERP_RESET);
    assert(pc_interp_eligible(&b, &a) == PC_INTERP_OK);
    b = a;
    for (unsigned n = 0; n <= 5; ++n) {
        b.vblanks = n;
        assert(pc_interp_eligible(&a, &b) == (n >= 2 && n <= 4 ? PC_INTERP_OK : PC_INTERP_INTERVAL));
    }

    PcInterpPoint p = {0}, q = {.z = PC_INTERP_OBJECT_LIMIT};
    assert(pc_interp_object(NULL, &q, true) == PC_INTERP_NEW_OBJECT);
    assert(pc_interp_object(&p, &q, false) == PC_INTERP_REUSED_SLOT);
    assert(pc_interp_object(&p, &q, true) == PC_INTERP_OK);
    q.z++;
    assert(pc_interp_object(&p, &q, true) == PC_INTERP_TELEPORT);
    p.x = INT32_MIN;
    q.x = INT32_MAX;
    assert(pc_interp_object(&p, &q, true) == PC_INTERP_TELEPORT);

    char line[100];
    for (int i = PC_INTERP_OK; i <= PC_INTERP_TELEPORT; ++i) {
        const char *name = pc_interp_reason(i);
        assert(*name && !strpbrk(name, " \n") && strcmp(name, "unknown"));
        for (int j = 0; j < i; ++j) assert(strcmp(name, pc_interp_reason(j)));
    }
    assert(pc_interp_log(line, sizeof(line), 42, &a, PC_INTERP_OK) > 0);
    assert(!strcmp(line, "interp pass=42 stage=1 area=2 vblanks=2 reason=ok\n"));
    assert(pc_interp_log(line, sizeof(line), 43, &b, pc_interp_eligible(&a, &b)) > 0);
    assert(!strcmp(line, "interp pass=43 stage=1 area=2 vblanks=5 reason=interval\n"));
    return 0;
}
