/* Typed bridge for FUNCTIONAL overlay copies in files with legacy three-argument declarations. */
void Stage_pickup_drop_first(void *rec, void *pos);

void Stg_effect_bind_pos(void *rec, void *pos) {
    Stage_pickup_drop_first(rec, pos);
}
