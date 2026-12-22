/* The overlay layer's developer test card: every kind of item, one at each anchor, so a picture test (or an eye) sees them all. */
#include "overlay.h"

void pc_overlay_test_card(PcOverlay *o, const PcOverlayFont *font) {
    static const u8 checker[2 * 2 * 4] = {255, 0, 0, 255, 0, 0, 255, 255, 0, 0, 255, 255, 255, 0, 0, 255};
    static const PcOverlayPicture picture = {checker, 2, 2, 1};
    const PcOverlayColor white = {255, 255, 255, 255}, panel = {0, 32, 96, 192}, gold = {255, 192, 0, 255}, grey = {128, 128, 128, 128};

    pc_overlay_clear(o, font);
    pc_overlay_text(o, (PcOverlayPlace){PC_OVERLAY_TOP_LEFT, 0.05f, 0.05f}, 0.1f, white, "Overlay 0:12:34");
    pc_overlay_picture(o, (PcOverlayPlace){PC_OVERLAY_TOP_RIGHT, 0.05f, 0.05f}, 0.1f, 0.1f, &picture, white);
    pc_overlay_window(o, (PcOverlayPlace){PC_OVERLAY_BOTTOM_LEFT, 0.05f, 0.05f}, 0.55f, 0.2f);
    pc_overlay_text(o, (PcOverlayPlace){PC_OVERLAY_BOTTOM_LEFT, 0.08f, 0.15f}, PC_OVERLAY_GAME_TEXT, gold, "Sphinx, judge");
    /* a hold-to-skip prompt's shape: the whole ring dim, three quarters of it lit */
    pc_overlay_ring(o, (PcOverlayPlace){PC_OVERLAY_BOTTOM_RIGHT, 0.05f, 0.05f}, 0.2f, 0.03f, 0.0f, 1.0f, grey);
    pc_overlay_ring(o, (PcOverlayPlace){PC_OVERLAY_BOTTOM_RIGHT, 0.05f, 0.05f}, 0.2f, 0.03f, 0.0f, 0.75f, gold);
    pc_overlay_box(o, (PcOverlayPlace){PC_OVERLAY_CENTRE, 0.0f, 0.0f}, 0.2f, 0.2f, 0.05f, panel);
    pc_overlay_box(o, (PcOverlayPlace){PC_OVERLAY_CENTRE, 0.0f, 0.0f}, 0.04f, 0.04f, 0.02f, white);
}
