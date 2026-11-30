#ifndef PC_PAD_DEFAULTS_H
#define PC_PAD_DEFAULTS_H

/* The default input names of pad_sdl.c's mapping tables, for code that cannot include the game headers
 * (the C++ launcher). pad_sdl.h includes this header, so pad_sdl.c is compiled against it. */

#ifdef __cplusplus
extern "C" {
#endif

/* The name of the input bound to bit (a PC_PAD_ bit) by default, from the keyboard table, or the
 * gamepad table when gamepad != 0. It is spelled as the launcher's capture stores it and
 * pc_pad_sdl_bind reads it: an SDL scancode name, an SDL gamepad button string, or
 * left_trigger/right_trigger. A bit with two defaults (START: Return and Keypad Enter) names the first.
 * "" when the bit has no default, NULL for an unknown bit. Later pc_pad_sdl_bind calls do not change it. */
const char *pc_pad_sdl_default_name(int gamepad, unsigned bit);

#ifdef __cplusplus
}
#endif

#endif /* PC_PAD_DEFAULTS_H */
