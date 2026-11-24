/* src/ovl/st0c/text.c Stg_entry_setup at 55fa37b63 (the FUNCTIONAL version) */
#ifdef NON_MATCHING
/* FUNCTIONAL: the reused rectangle offset/word is a scheduling device. The PS1
 * build retains assembly. Test: src/pc/functest/st0c_Stg_entry_setup.c. */
void Stg_entry_setup(void) {
    s32 rect_off; /* byte offset 8 * entry into the rectangle table; reused for the entry's word once the corners are read (matching form) */
    s32 x, y, w, h;
    s32 entry, rec;
    PL_WORK *pl;

    Backdrop_load_layers(PS1_P(u32, D_8010C3A4[D_800C1B61[0]]));
    rect_off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(rect_off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(rect_off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    rect_off = STAGE_RECT_WORD(rect_off);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = rect_off;
    pl = (PL_WORK *)D_800B51B0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(0x1A) == 0) {
            D_800B55FE[0] = 0;
        } else {
            D_800B55FE[0] = 1;
        }
    } else {
        if (D_800C1B62[0] < 7) {
            D_8010C47E = 3;
        } else {
            D_8010C47E = 0x1B;
        }
        pl->f44E = 1;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8010C4D8[D_800C1B61[0]];
    func_8002EA50(PS1_P(u8, D_8010C468[D_800C1B61[0]]), D_800C356D[0]);
    rec = D_800C1B61[0];
    Scene_apply_environment(&D_8010C588[D_8010C788[rec] * 8], &D_8010C4E8[rec * 40]);
    Map_overlay_select_stage_row(0);
    func_80100DE8();
}
#else
INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text", Stg_entry_setup);
#endif
