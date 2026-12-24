#ifndef PC_FEATURES_SKIP_PROMPT_H
#define PC_FEATURES_SKIP_PROMPT_H

/* The Skip Cutscene prompt over the picture (docs/pc-skip.md, "The prompt on screen"): it draws what pc_skip_state says and changes nothing. */

/* Takes the Skip prompt's layer (overlay.h). Once, with pc_skip_start; from then on it draws nothing while the state is PC_SKIP_HIDDEN. */
void pc_skip_prompt_start(void);

#endif /* PC_FEATURES_SKIP_PROMPT_H */
