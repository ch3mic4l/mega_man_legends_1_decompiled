#ifndef PC_SELFTEST_CASES_H
#define PC_SELFTEST_CASES_H

/* The case files pc_selftest runs besides its own (selftest.c): each takes the one check function, so the counts and the
 * single summary line stay selftest.c's. */
typedef void (*SelftestCheckFn)(int ok, const char *what, const char *file, int line);

void selftest_sound_clock(SelftestCheckFn check); /* sound_clock_test.c */
void selftest_xa_resample(SelftestCheckFn check); /* xa_resample_test.c */
void selftest_audio_out(SelftestCheckFn check);   /* audio_out_test.c */
void selftest_audio_sink(SelftestCheckFn check);  /* audio_sink_test.c */
void selftest_jev_foe(SelftestCheckFn check);     /* jev_foe_test.c */
void selftest_jev_wrec(SelftestCheckFn check);    /* jev_wrec_test.c */

#endif
