
/* Appended to pc_options_live.c. The confirmation holds the game clock,
 * so play the answers between SDL presents instead of on game passes. */
int __real_pc_video_pump(PcVideo *v);
int __wrap_pc_video_pump(PcVideo *v) {
    static int tick, index;
    const char *answers = getenv("ANSWERS");
    if (!strstr(overlay, "Quit the game?")) {
        tick = 0;
        return __real_pc_video_pump(v);
    }
    if (!answers || index >= (int)strlen(answers) || ++tick > 12) exit(21);
    char answer = answers[index];
    SDL_Scancode ok = answer == 'c' ? SDL_SCANCODE_S : SDL_SCANCODE_Z;
    if (answer == 'e') ok = SDL_SCANCODE_ESCAPE;
    if (tick == 1) {
        say("question", "open");
        if (!strstr(overlay, "> No|Yes|") || !strstr(overlay, "Progress since the last save|will be lost.")) exit(22);
        release();
        snprintf(shot, sizeof(shot), "question%d", index);
    }
    SDL_Scancode right = answer == 'm' ? SDL_SCANCODE_D : SDL_SCANCODE_RIGHT;
    if (tick == 3) key(right, true);
    if (tick == 4) {
        if (!strstr(overlay, "> Yes|")) exit(23);
        key(right, false);
    }
    if (answer == 'n') {
        if (tick == 5) key(SDL_SCANCODE_LEFT, true);
        if (tick == 6) key(SDL_SCANCODE_LEFT, false);
    }
    if (tick == 7) {
        say("answer", "send");
        if (answer == 'm') mouse("*down");
        else key(ok, true);
        index++;
    }
    int result = __real_pc_video_pump(v);
    if (tick == 7) {
        if (answer == 'm') mouse("*up");
        else key(ok, false);
    }
    return result;
}

/* Observe the completed draw, including the first one back in on_vblank.
 * The background is held for the entire question, even as the cursor moves. */
/* pc_options_live.c has a wrap of the same function (the picture of the Vulkan presenter's window): with LIVE_OWN_PRESENT it is live_present, called here. */
int __wrap_pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t n) {
    static int held;
    int question = strstr(overlay, "Quit the game?") != NULL;
    u32 before = pc_video_presented(v);
    int result = live_present(v, rgb, w, h, err, n);
    if (!result && (question || held)) {
        u32 width, height;
        const u8 *last = pc_video_last(v, &width, &height);
        if (pc_video_presented(v) != before + 1 || !last || width != w || height != h) exit(24);
        printf("picture %s direct=%u rgb=%08x\n", question ? "held" : "back", pc_video_direct(v),
               (unsigned)SDL_crc32(0, last, (size_t)width * height * 3));
    }
    held = question;
    return result;
}
