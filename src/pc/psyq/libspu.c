/* Psy-Q LIBSPU at the API boundary, no audio (docs/pc-port.md, "libsnd/libspu stubs"; M7 task m7-sound, Decision 3 option (a)): the
 * four calls the game makes straight to the SPU library. Sources as in libsnd.c: [M] what the original returned in PCSX-Redux
 * (tools/pc/redux_libsnd.py), [R] the game's own code at the call site, [A] an assumption. Calls are recorded (src/pc/runtime/snd.h). */
#include "psyq/libspu.h"
#include "psyq/libsnd.h"

#include "snd.h"

/* [R] void and ignored: func_80019DE0 builds a two-word record on its stack (mask 1, value 0) and hands it over; [A] the record is
 * not read: no SPU environment exists to change. */
void SpuSetEnv(void *env) {
    (void)env;
    pc_snd_note(PC_SND_SpuSetEnv, 0, 0, 0);
}

/* [R] the game's one caller is func_8001B314 (still asm, a voice mask turned on or off); [M] it made no call in the recorded runs: the
 * 2,598 SpuSetKey calls of those runs were the library's own, which the PC build does not have. [A] void and ignored, no effect: no
 * voice runs, so nothing is keyed. Retired by the SPU model, or by a run that reaches func_8001B314. */
void SpuSetKey(s32 on_off, u32 voice_bit) {
    pc_snd_note(PC_SND_SpuSetKey, on_off, (s32)voice_bit, 0);
}

/* [R] void and ignored (func_8001A744 fills a stack record and calls this to start a sound). The record's first word is the voice
 * mask, recorded; nothing starts. */
void SpuSetKeyOnWithAttr(const SpuVoiceAttrHead *attr) {
    pc_snd_note(PC_SND_SpuSetKeyOnWithAttr, (s32)attr->voice, (s32)attr->mask, 0);
}

/* [A] 0, "voice off": func_8001A834 compares the result with 1 (keyed on) and, when it is, lets a command of lower priority than the
 * voice's current one lose. With 0 that branch never runs. [M] against the original it differs in 1 of the 4 recorded calls (the 2nd
 * call of the first stage's opening, for the voice the menu keyed on and nothing keyed off): the game's path is the same in that
 * instance (the sound is positional-free and of equal priority), but the value is not the original's. The proposal (docs/pc-port.md,
 * "libsnd/libspu stubs"): a 24-bit shadow, set by SpuSetKeyOnWithAttr's voice mask and SpuSetKey(1, mask), cleared by SpuSetKey(0,
 * mask) and SsUtKeyOffV, reproduces all four; it is not implemented because the title and menu do not need it. */
s32 SpuGetKeyStatus(s32 voice_bit) {
    pc_snd_note(PC_SND_SpuGetKeyStatus, voice_bit, 0, 0);
    return 0;
}
