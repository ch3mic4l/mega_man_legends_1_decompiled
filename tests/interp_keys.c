#include "keys.h"
#include "pc_hooks.h"
#include <assert.h>
#include <string.h>

_Alignas(4) unsigned char D_8009F108[16 * 0x3C0];
unsigned Pool_class20_in_use;
unsigned char *Pool_take_class20_actor(void);
signed char Game_stage[1], D_800C1B61[1];
static unsigned char player[2 * 0x5F4], actor[0x600], mat[32];

static PcInterpKey draw(unsigned mesh) {
    pc_hook_key_draw(PC_KEY_JOINT, actor, 0, mesh, 0, mat);
    assert(pc_interp_key_current());
    PcInterpKey k = *pc_interp_key_current();
    pc_hook_key_end();
    assert(!pc_interp_key_current());
    return k;
}

int main(void) {
    int calls = 0;
    pc_hook_key_take(actor, ++calls);
    pc_hook_key_draw(1, actor, 0, 0, ++calls, mat);
    assert(!calls && !pc_interp_key_counts().draws);
    pc_interp_keys_enable(true);
    pc_hook_key_reset(1, player);
    for (unsigned i = 0; i < 16; ++i) assert(Pool_take_class20_actor() == D_8009F108 + i * 0x3C0);
    pc_hook_key_draw(3, D_8009F108, 0, 0, 0, mat);
    uint64_t first = pc_interp_key_current()->generation;
    assert(!Pool_take_class20_actor());
    pc_hook_key_draw(3, D_8009F108, 0, 0, 0, mat);
    assert(pc_interp_key_current()->generation == first);
    pc_hook_key_take(actor, 0);
    actor[0x180] = 9;
    mat[20] = 23;
    PcInterpKey a = draw(1);
    mat[20] = 7;
    PcInterpKey b = draw(1);
    assert(!a.draw && b.draw == 1);
    pc_hook_key_frame(0);
    PcInterpPoint origin;
    assert(pc_interp_key_previous(&a, &origin)->tr[0] == 23 && origin.x == 9);
    assert(pc_interp_key_previous(&b, NULL)->tr[0] == 7);
    PcInterpKey paused = draw(1);
    assert(pc_interp_key_previous(&paused, NULL));
    PcInterpKey swapped = draw(2);
    assert(!pc_interp_key_previous(&swapped, NULL));
    actor[0x88]++;
    swapped = draw(1);
    assert(!pc_interp_key_previous(&swapped, NULL));
    actor[0x88]--;
    pc_hook_key_free(actor);
    pc_hook_key_draw(3, actor, 0, 1, 0, mat);
    assert(!pc_interp_key_current());
    pc_hook_key_take(actor, 0);
    b = draw(1);
    assert(a.generation != b.generation && !pc_interp_key_previous(&b, NULL));
    pc_hook_key_draw(1, player, 0, 0, 42, mat);
    pc_hook_key_frame(0);
    pc_hook_key_draw(1, player, 0, 0, 43, mat);
    assert(pc_interp_key_current() && !pc_interp_key_previous(pc_interp_key_current(), NULL));
    assert(pc_interp_key_previous(&b, NULL));
    pc_hook_key_frame(0);
    a = draw(1);
    assert(!pc_interp_key_previous(&a, NULL));
    for (int i = 0; i < 5; i++) {
        pc_hook_key_frame(0);
        assert(pc_interp_key_previous(&a, NULL));
        if (i == 0) pc_hook_key_cut();
        if (i == 1) D_800C1B61[0]++;
        if (i == 2) Game_stage[0]++;
        if (i == 3) pc_hook_key_frame(1);
        if (i == 4) {
            pc_hook_key_reset(1, player);
            pc_hook_key_take(actor, 0);
        }
        b = draw(1);
        assert(!pc_interp_key_previous(&a, NULL));
        a = b;
    }
    pc_hook_key_draw(5, actor, 0, 0, 0, mat);
    assert(!pc_interp_key_current());
    pc_hook_key_take(actor, 0x88);
    pc_hook_key_draw(4, actor + 0x88, 0, 2, 0, mat);
    assert(pc_interp_key_current()->object == actor);
    pc_hook_key_frame(0);
    pc_hook_key_take(actor, 0);
    for (unsigned i = 0; i < 2048; ++i) (void)draw(i);
    pc_hook_key_draw(4, actor + 0x88, 0, 2, 0, mat);
    assert(!pc_interp_key_current());
    PcInterpKeyCounts c = pc_interp_key_counts();
    assert(c.full == 1 && c.unknown_owner == 1 && c.unsupported == 1 && c.draws == c.keyed + 3);
}
