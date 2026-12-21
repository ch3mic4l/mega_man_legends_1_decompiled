/* src/ovl/st13/objects_and_actors.c func_80109BEC at 1cc0d5ab0 (the promotion its review sent back) */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void func_80109BEC(StgRec *rec) {
    StgSubTail *t;
    u8 *row = D_80118350[0];
    s32 sel = D_80118340[rand() & 0xF];

    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (sel) {
    case 0:
        if (rec->f35E == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if ((u8)rec->f0D & 8) {
            rec->f44 = func_8010B82C(rec, 2);
            rec->fAC = 2;
        } else {
            rec->f44 = func_8010B82C(rec, 1);
            rec->fAC = func_8010B7EC(rec->f02);
        }
        row = D_80118350[0];
        break;
    case 1:
        rec->fAC = Stg_near_stand_anim(rec->f02);
        row = D_80118350[1];
        rec->state += 3;
        break;
    case 2:
        rec->fAC = func_8010B7EC(rec->f02);
        row = D_80118350[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}
