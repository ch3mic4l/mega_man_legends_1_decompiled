/* The three bytes (0x800bbd81, 0x800bbd85, 0x800bbd87) are declared as one anonymous object named
   from the lowest of them; its extent is unknown. One object is the hypothesis the target's code
   shape supports (three separate externs do not match); membership in Moji_work is not established. */
extern char D_800BBD81[];

void func_8005d528(void) {
    if (D_800BBD81[6] != 1) {
        if ((unsigned char)(D_800BBD81[4] - 1) < 2) {
            D_800BBD81[4] = 3;
            D_800BBD81[0] = 6;
        }
    }
}
