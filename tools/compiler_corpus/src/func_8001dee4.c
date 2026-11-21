extern int Scene_spawned_actor_mask[]; /* incomplete type: extent unknown */
extern int D_800ACDBC[32];

void func_8001dee4(void) {
    int i;
    Scene_spawned_actor_mask[0] = 0;
    for (i = 31; i >= 0; i--) {
        D_800ACDBC[i] = 0;
    }
}
