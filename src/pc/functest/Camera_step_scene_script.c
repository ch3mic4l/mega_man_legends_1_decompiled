/* Equivalence test of the FUNCTIONAL `Camera_step_scene_script` (src/main/game_8001DDE4.c): the camera script player for the object Camera_eye_object. Only the opcodes 0x03, 0x06, 0x16 and
 * 0xFF are run here (no callee: 0x20..0x22 call asm routines). The expectation comes from the original asm (Camera_step_scene_script.s of the matching build's split), by construction:
 *
 *   - the word D_800BC7F0 (= obj+0xC0, the script pointer) points to a word that is not -1; each command word's top byte is the opcode; 3 stores 0 in obj+8, 6 stores 1 in obj+3,
 *     both step the pointer by 4; 0x16 loads sc[1] to obj+0x80, sc[2] to obj+0x84, then **reads sc[3] before the pointer's `+= 0x10` store** and stores it to obj+0x88;
 *     0xFF stops; then obj+0x70/74/78 += obj+0x80/84/88 (the other two vectors' rates are zero here, so their positions stay);
 *   - the layout that shows the order: the script lies at obj+0xB4 (the pointer word obj+0xC0 holds 0x800BC7E4), so sc[3] is the pointer word itself: the asm stores its OLD value
 *     0x800BC7E4 to obj+0x88, the pre-fix C read the stepped one (0x800BC7F4); the next command is then the word at obj+0xC4 (0xFF000000).
 * Data is synthetic, in `ps1ram` (the object's 0x100 bytes zero except the fields set). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Camera_step_scene_script(void);

#define OBJ 0x000BC730u /* Camera_eye_object */
#define OBJ_LEN 0x100u
#define SCR 0x000C8000u /* the script elsewhere */

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void run_case(const char *what, u32 script_off, const u32 *script, u32 nwords, const u8 *want) {
    u8 *obj = ps1ram + OBJ;
    u32 k;
    int ok;

    memset(obj, 0, OBJ_LEN);
    /* PS1-layout: the camera record bytes +0x03/+0x08 (preset by the test) */
    obj[8] = 0x77;
    obj[3] = 0x66;
    for (k = 0; k < nwords; k++)
        put32(ps1ram + script_off + 4 * k, script[k]);
    put32(obj + 0xC0, PS1_KSEG0_BASE + script_off); /* PS1-layout: the script cursor word +0xC0 */
    Camera_step_scene_script();
    ok = memcmp(obj, want, OBJ_LEN) == 0;
    if (!ok)
        for (k = 0; k < OBJ_LEN; k++)
            if (obj[k] != want[k]) {
                fprintf(stderr, "Camera_step_scene_script(%s): obj byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, obj[k], want[k]);
                break;
            }
    FT_CHECK(ok);
}

void functest_Camera_step_scene_script(void) {
    u8 want[OBJ_LEN];
    u32 v1 = 0x00010002u, v2 = 0x00030004u, v3 = 0x00050006u;

    /* ordinary: 0x03, 0x06, 0x16 (v1 v2 v3), 0xFF at SCR; the pointer ends on the 0xFF word */
    {
        u32 sc[] = {0x03000000u, 0x06000000u, 0x16000000u, v1, v2, v3, (0xFFu << 24)};
        memset(want, 0, OBJ_LEN);
        want[8] = 0;
        want[3] = 1;
        put32(want + 0x80, v1);
        put32(want + 0x84, v2);
        put32(want + 0x88, v3);
        put32(want + 0x70, v1);
        put32(want + 0x74, v2);
        put32(want + 0x78, v3);
        put32(want + 0xC0, PS1_KSEG0_BASE + SCR + 4 * 6);
        run_case("ordinary script", SCR, sc, 7, want);
        memset(ps1ram + SCR, 0, 0x20);
    }

    /* the script at obj+0xB4: sc[1] = obj+0xB8, sc[2] = obj+0xBC, sc[3] = obj+0xC0 (the pointer), the next command at obj+0xC4 */
    {
        u32 old = PS1_KSEG0_BASE + OBJ + 0xB4;
        u8 *obj = ps1ram + OBJ;
        u32 k;

        memset(obj, 0, OBJ_LEN);
        /* PS1-layout: the camera record bytes +0x03/+0x08 and the words +0xB4..+0xC4 (the stop command and cursor) */
        obj[8] = 0x77;
        obj[3] = 0x66;
        put32(obj + 0xB4, 0x16000000u);
        put32(obj + 0xB8, 0x11111111u);
        put32(obj + 0xBC, 0x22222222u);
        put32(obj + 0xC0, old);
        put32(obj + 0xC4, (0xFFu << 24));
        memset(want, 0, OBJ_LEN);
        want[8] = 0x77;
        want[3] = 0x66;
        put32(want + 0xB4, 0x16000000u);
        put32(want + 0xB8, 0x11111111u);
        put32(want + 0xBC, 0x22222222u);
        put32(want + 0xC0, old + 0x10);
        put32(want + 0xC4, (0xFFu << 24));
        put32(want + 0x80, 0x11111111u);
        put32(want + 0x84, 0x22222222u);
        put32(want + 0x88, old); /* the pointer word read BEFORE its step */
        put32(want + 0x70, 0x11111111u);
        put32(want + 0x74, 0x22222222u);
        put32(want + 0x78, old);
        Camera_step_scene_script();
        k = memcmp(obj, want, OBJ_LEN);
        if (k) {
            u32 i;
            for (i = 0; i < OBJ_LEN; i++)
                if (obj[i] != want[i]) {
                    fprintf(stderr, "Camera_step_scene_script(script at obj+0xB4): obj byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)i, obj[i], want[i]); /* PS1-layout */
                    break;
                }
        }
        FT_CHECK(k == 0);
    }
    memset(ps1ram + OBJ, 0, OBJ_LEN);
}
