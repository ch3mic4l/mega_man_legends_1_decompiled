/* Exercise the joined renderer against the scale tests' real Vulkan device-loss shim. */
#define main scaleplay_main
#include "pc_scaleplay.c"
#undef main
#include "../src/pc/features/options/option_table.h"
#include "../src/pc/features/steady_models.h"
#include "../src/pc/features/precise/record.h"
#include "framelist.h"

static void remember(void) {
    const u32 triangle[] = {CMD(0x20, 0xFFFFFF), XY(17, 31), XY(67, 28), XY(19, 83)};
    const FrameListEntry *entry;

    gpu_select_gp1(0x05000000);
    gpu_select_gp0(triangle, 4);
    gpu_select_gp1(0x05000000);
    entry = framelist_entry(1, 0);
    CHECK(entry && entry->count == 4, "no triangle");
    CHECK(!memcmp(framelist_words(1, entry), triangle, sizeof(triangle)), "scaled packet retained");
}

static void restarted(const char *why) {
    CHECK(framelist_info(1)->state == FRAMELIST_NONE, "%s kept old list", why);
    CHECK(framelist_info(0)->state == FRAMELIST_PARTIAL && !framelist_info(0)->entries, "%s kept current", why);
}

static void skip_then_see(void) {
    const GpuVkCorner at[] = {{10.25f, 10, 1, 0}, {40.25f, 10, 1, 0}, {10.25f, 40, 1, 0}};
    GpuVkStats before, hidden, visible;
    u16 pixel;

    GP0(CMD(0xE3, 0), CMD(0xE4, 319 | (239 << 10)));
    gpu_select_set_unseen(1);
    gpu_vk_stats(&before);
    gpu_vk_exact(3, at);
    GP0(CMD(0x20, 0xFF), XY(10, 10), XY(40, 10), XY(10, 40));
    gpu_vk_stats(&hidden);
    gpu_select_set_unseen(0);
    GP0(CMD(0x20, 0xFF00), XY(60, 10), XY(90, 10), XY(60, 40));
    gpu_vk_stats(&visible);
    CHECK(hidden.exact == before.exact + 1, "skipped polygon missed corners");
    CHECK(visible.exact == hidden.exact, "visible polygon inherited corners");
    CHECK(gpu_vk_read_vram(15, 15, 1, 1, &pixel) && !pixel, "hidden triangle drawn");
    CHECK(gpu_vk_read_vram(65, 15, 1, 1, &pixel) && pixel == 992, "visible triangle missing");
}

int main(void) {
    unsigned clears;
    static u16 expected[PIXELS];

    pc_steady_models_install();
    pc_option_start();
    fresh();
    vkdev_test_after_load(plant_seen);
    to_mode(GPU_SELECT_VULKAN);
    to_scale(4);
    gpu_select_framelist(1, 0);
    pc_steady_models_force(1);
    pc_steady_models_pass(1, 0);
    CHECK(pc_steady_models_active() && pc_precise_enabled, "not armed");
    for (int i = 0; i < 2; i++) {
        remember();
        clears = pc_precise_clears;
        to_scale(i ? 2 : 4);
        CHECK(pc_option_set(PC_OPT_UPSCALER, i) == 0 && framelist_entry(1, 0) && clears == pc_precise_clears, "no-op lost history");
        CHECK(pc_option_set(PC_OPT_UPSCALER, !i) == 0 && pc_option(PC_OPT_UPSCALER) == !i, "switch refused");
        restarted("FSR");
        CHECK(pc_precise_clears == clears, "FSR lost the corners of the picture in hand");
        remember();
        clears = pc_precise_clears;
        to_scale(i ? 4 : 2);
        restarted("scale");
        CHECK(pc_precise_clears != clears, "scale kept corners");
    }
    remember();
    skip_then_see();
    remember();
    memcpy(expected, gpu_select_vram(), sizeof(expected));
    clears = pc_precise_clears;
    loss = LOSS_DEVICE;
    loss_in = 0;
    GP0(CMD(0x02, 0xFF), 0, XY(16, 1));
    for (int i = 0; i < 16; i++) expected[i] = 31;
    CHECK(!memcmp(expected, gpu_select_vram(), sizeof(expected)), "loss changed VRAM");
    CHECK(n_loss == 1 && gpu_select_mode() == GPU_SELECT_SOFT, "no device loss");
    CHECK(!framelist_info(0)->state && !framelist_info(1)->state && clears != pc_precise_clears, "loss kept history");
    pc_steady_models_pass(2, 0);
    CHECK(!pc_steady_models_active(), "steady after loss");
    GP0(CMD(0x02, 0xFF00), 0, XY(16, 1));
    CHECK(gpu_select_vram()[0] == 992, "software drawing stopped");
    puts("renderall: PASS 4-2-4, FSR both ways, original packet, device loss and software continuation");
    return 0;
}
