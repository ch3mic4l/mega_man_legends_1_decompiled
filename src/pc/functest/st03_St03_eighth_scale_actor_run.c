/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, RAM offsets of the symbols and masks derived by hand from the asm. */
/* Test of the MATCHING `St03_eighth_scale_actor_run` of the st03 overlay (src/ovl/st03/hoverers_tile_cubes.c; the C symbol of the PC build is st03__St03_eighth_scale_actor_run; m7-card-t9zx r2): the spawn setup of a stage
 * object. The expectation is read from the original's asm (St03_eighth_scale_actor_run.s of the matching build's split), not taken from the C:
 *
 *   - the eight bytes at +0x14 are copied to +0x2C, the 16 bytes at +0x1C to +0x34 and the eight at +0x54 to +0x5C; rand() is stored as a halfword at +0xBE; the object's first handler
 *     (the word St03_eighth_scale_actor_handlers[+8 byte], called through the R4 table with the record) runs after those stores and before the matrix is touched; RotMatrixYXZ of the angles at +0x54 into the
 *     matrix at +0x8C, then ScaleMatrix of that matrix by (0x200, 0x200, 0x200) (each rotation element * 0x200 >> 12; the pad halfword after m[2][2] takes that element's sign extension because the routine's last store is a whole word; the translation words are not touched);
 *   - with bit 0 of the flag byte +0 set: Hit_queue_test(record, 1, -1) queues a collision test of kind 1: the 12-byte record {object, kind 1, arg -1 (halfwords), val} at *Hit_test_queue_tail, which advances by 12.
 *     The original sets no fourth argument (a3 is stale: ScaleMatrix touches only t0..t5 and v0, and the handler and rand left it), the PC build passes val = 0 (PC_HOOK(hit_queue), the
 *     native residue policy). The test checks the queued record with val = 0 over a slot pre-filled with 0xA5 (a val that was not stored shows), that nothing else of the queue changes,
 *     and that with bit 0 clear nothing is queued (the pointer and the area stay).
 *
 * The effect of val is checked on the PRODUCTION collision engine: Contact_run_queue runs the queued record against a class-zero target (Contact_test_object with kind 1: val goes to the target's
 * word +0x188 as `(w + (val & 0xFF)) | (val & ~0xFF)`). The contact probe, the position-moving helper and the pre-step are the Contact_test_object test's doubles (own hooks, NULL elsewhere): the
 * probe reports a contact on its first call only, the object's current position runs 0x100000 ahead of its previous one on the X axis and the target's gap is -0x40 (the pass of the
 * literal row E of Contact_test_object.c). With the queued val the word is unchanged (0x10) and the contact branch ran (+0x71 has bit 0x80, +0x7C is the hit); the same fixture with the
 * queued val poked to 0x12345678 gives 0x12345688, which tells the test that a different value would have shown. The check itself is checked against four flawed expectations (a val
 * left as the slot's junk, an argument 0 instead of -1, a queue pointer that did not advance, a matrix scaled by 0x100): each must be rejected.
 * Everything else runs for real (rand, the libgte routines, Hit_queue_test, Contact_run_queue, Contact_test_object, Map_set_probe_vector, Pool_class_of_id); only the handler is a private callback that logs
 * its call and a snapshot of the record. The whole 2 MiB image and the scratchpad must equal the expected ones (the start image with the writes above). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "r4.h"
#include "runtime.h"
#include "kernel.h"
#include "psyq/libgte.h"

#include <stdio.h>
#include <string.h>

void st03__St03_eighth_scale_actor_run(void *rec);
s32 Contact_test_object(u32 obj, u32 target, u32 obj2, s32 part_index, u32 val, s32 flag);
void Contact_run_queue(void);

#define REC 0x00140000u  /* the spawned object's record */
#define TGT 0x00150000u  /* the target record of the collision part */
#define RECLEN 0x100u
#define TGTLEN 0x200u
#define QB 0x000BC058u   /* Hit_test_queue: the first 12-byte record of the test queue */
#define TB 0x000BC360u   /* Hit_target_queue: the first queued target word */
#define QP 0x00098894u   /* Hit_test_queue_tail: the queue's write pointer (a PS1 address) */
#define TP 0x00098898u   /* Hit_target_queue_tail: the target list's write pointer */
#define HT 0x00117414u   /* St03_eighth_scale_actor_handlers: the table of first handlers */
#define CB (PS1_KSEG0_BASE | 0x12340u)
#define JUNK 0xA5
#define A_(off) ((u32)(PS1_KSEG0_BASE | (off)))

static u8 orig_ram[PS1_RAM_SIZE]; /* the image the test found: put back at the end */
static u8 orig_scr[PS1_SCRATCH_SIZE];
static u8 base_ram[PS1_RAM_SIZE]; /* the random base image every case starts from */
static u8 base_scr[PS1_SCRATCH_SIZE];
static u8 after_spawn[PS1_RAM_SIZE];
static u8 want_ram[PS1_RAM_SIZE];
static u8 start_ram[PS1_RAM_SIZE];
static u8 start_scr[PS1_SCRATCH_SIZE];

static u32 rng_state = 0x2545F491u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static void wr16(u32 off, u16 v) { memcpy(ps1ram + off, &v, 2); }
static void fill(u32 off, u32 len) {
    u32 i;

    for (i = 0; i < len; i++) {
        ps1ram[off + i] = (u8)rng();
    }
}

/* the handler: logs the call and a snapshot of the record at the moment it runs */
static u32 ncb, cb_arg;
static u8 cb_snap[RECLEN];
static void cb(void *rec) {
    ncb++;
    cb_arg = (u32)((u8 *)rec - ps1ram);
    memcpy(cb_snap, rec, RECLEN);
}
static const Ps1FnEntry r4_e[] = {{CB, (void (*)(void))cb}};
static const char *const r4_n[] = {"cb"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

/* the collision part's doubles: the probe reports a contact on its first call only, the pre-step does nothing, the move reports 1, Math_round_fixed_to_s16 (the generic hook) does nothing */
static u32 nprobe;
static s32 d_probe(u32 target, u32 obj, s32 *vec, s32 flag, u32 mode) {
    (void)target;
    (void)obj;
    (void)vec;
    (void)flag;
    (void)mode;
    return nprobe++ == 0;
}
static void d_pre(u32 obj, u32 target, s32 *v1, s32 *v2, s32 *cur, s32 *sav) {
    (void)obj;
    (void)target;
    (void)v1;
    (void)v2;
    (void)cur;
    (void)sav;
}
static s32 d_move(u32 obj, s32 *v1, s32 *cur, s32 *sav, s32 flag, u32 mode) {
    (void)obj;
    (void)v1;
    (void)cur;
    (void)sav;
    (void)flag;
    (void)mode;
    return 1;
}
static long long d_gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_30150);
    return 0;
}

/* the queued record the spawn setup must leave: {u32 object, s16 kind, s16 arg, u32 val} (HitRec) at the queue start and the write pointer `advance` bytes on from `ptr_before` */
static u16 rd16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static int queue_ok(u32 obj, u32 kind, u32 arg, u32 val, u32 advance, u32 ptr_before) {
    return rd32(QB) == obj && rd16(QB + 4) == (u16)kind && rd16(QB + 6) == (u16)arg && rd32(QB + 8) == val && rd32(QP) == ptr_before + advance;
}

/* the scaled matrix of the angles at the record's +0x54, element by element: RotMatrixYXZ into a scratch matrix and each rotation element * `scale` >> 12 (arithmetic shift of the 32-bit
 * product, the stored halfword is the low 16 bits; `scale` is 0x200 in the original). out32 holds the start bytes of the 32-byte matrix; its 18 rotation bytes and the pad halfword after them are replaced. */
static void want_matrix(const u8 *rec, u8 *out32, s32 scale) {
    SVECTOR ang;
    MATRIX m;
    int i, j;

    memcpy(&ang, rec + 0x54, 6); /* PS1-layout */
    ang.pad = 0;
    memcpy(&m, out32, sizeof(m));
    RotMatrixYXZ(&ang, &m);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m.m[i][j] = (s16)(((s32)m.m[i][j] * scale) >> 12);
        }
    }
    memcpy(out32, &m, 18);
    /* ScaleMatrix's last store is a whole word at +0x10 (`sw t1, 0x10(a0)`, no mask): the element m[2][2] sign-extended, so the pad halfword that follows it is 0xFFFF for a negative
     * element and 0 otherwise (the other four stores are masked words whose high half is the next element) */
    out32[18] = out32[19] = (m.m[2][2] < 0) ? 0xFF : 0x00; /* PS1-layout */
}

/* flawed expectations of the queue check: each must be rejected */
static int flawed_rejected(u32 obj) {
    int n = 0;

    n += !queue_ok(obj, 1, 0xFFFFu, 0xA5A5A5A5u, 12, A_(QB)); /* val left as the slot's junk */
    n += !queue_ok(obj, 1, 0, 0, 12, A_(QB));                 /* argument 0 */
    n += !queue_ok(obj, 1, 0xFFFFu, 0, 0, A_(QB));            /* the pointer did not advance */
    n += !queue_ok(obj, 0, 0xFFFFu, 0, 12, A_(QB));           /* kind 0 */
    return n;
}

static int nqueued, nplain, ncoll, nmat_flaw;

/* the collision part: the queued record against a class-zero target through the production engine, the queued val as it is (pass 0) and poked to 0x12345678 (pass 1) */
static void collide(void) {
    int pass;

    memcpy(after_spawn, ps1ram, PS1_RAM_SIZE);
    for (pass = 0; pass < 2; pass++) {
        memcpy(ps1ram, after_spawn, PS1_RAM_SIZE);
        memset(ps1ram + TGT, 0, TGTLEN);
        wr32(TGT + 0x1C, 0xFC0); /* the target's gap on X: current 0xFC0 less saved 0x1000 */
        wr32(TGT + 0x34, 0x1000);
        wr32(TGT + 0x188, 0x10);
        wr16(TGT + 0x56, 0x0300);
        wr16(TGT + 0x116, 0x0010);
        wr32(REC + 0x1C, 0x100100); /* the object ran 0x100000 ahead on X */
        wr32(REC + 0x34, 0x100);
        wr32(REC + 0x20, 0x100);
        wr32(REC + 0x38, 0x100);
        wr32(REC + 0x24, 0x100);
        wr32(REC + 0x3C, 0x100);
        wr16(REC + 0x56, 0x0100);
        wr32(TB, A_(TGT));
        wr32(TP, A_(TB) + 4);
        if (pass == 1) {
            wr32(QB + 8, 0x12345678u);
        } else {
            FT_CHECK(rd32(QB + 8) == 0);
        }
        memset(g_scratch, 0, PS1_SCRATCH_SIZE);
        nprobe = 0;
        ft_hook_Contact_probe_floor = d_probe;
        ft_hook_Contact_carry_position = d_pre;
        ft_hook_Contact_push_out = d_move;
        ft_gen_hook = d_gen;
        Contact_run_queue();
        ft_hook_Contact_probe_floor = NULL;
        ft_hook_Contact_carry_position = NULL;
        ft_hook_Contact_push_out = NULL;
        ft_gen_hook = NULL;
        FT_CHECK(rd32(QP) == A_(QB) && rd32(TP) == A_(TB)); /* both queues emptied */
        FT_CHECK((ps1ram[TGT + 0x71] & 0x80) != 0);         /* the contact branch ran */
        FT_CHECK(ps1ram[TGT + 0x7C] == 1);                   /* the hit */
        if (pass == 0) {
            FT_CHECK(rd32(TGT + 0x188) == 0x10); /* val 0: the word is unchanged */
        } else {
            FT_CHECK(rd32(TGT + 0x188) == 0x12345688u); /* (0x10 + 0x78) | 0x12345600: a different val would have shown */
        }
        ncoll++;
    }
}

static void run_case(u32 flag_byte, u32 idx, int with_collision) {
    u8 expect_pre[RECLEN], expect_m[32], bad_m[32];
    u32 seed = rng(), rv, p;
    u32 i;

    /* start image: random bytes, the record random with the flag byte and the step index set, the queue area filled with the junk byte, the pointers, the handler table entry */
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
    fill(REC, RECLEN);
    ps1ram[REC + 0] = (u8)flag_byte;
    ps1ram[REC + 8] = (u8)idx;
    memset(ps1ram + QB, JUNK, 0x30);
    wr32(QP, A_(QB));
    wr32(TP, A_(TB));
    wr32(HT + 4u * idx, CB);
    memcpy(start_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(start_scr, g_scratch, PS1_SCRATCH_SIZE);

    /* the expected record at the handler's call: the three copies and the halfword from rand, the rest as it was */
    psyq_srand(seed);
    rv = (u32)psyq_rand();
    memcpy(expect_pre, start_ram + REC, RECLEN);
    memcpy(expect_pre + 0x2C, start_ram + REC + 0x14, 8);
    memcpy(expect_pre + 0x34, start_ram + REC + 0x1C, 16);
    memcpy(expect_pre + 0x5C, start_ram + REC + 0x54, 8);
    memcpy(expect_pre + 0xBE, &rv, 2);

    ncb = 0;
    pc_r4_install(&r4_t);
    psyq_srand(seed);
    st03__St03_eighth_scale_actor_run(ps1ram + REC);
    pc_r4_install(NULL);

    /* the handler ran once, with the record, before the matrix */
    FT_CHECK(ncb == 1);
    FT_CHECK(cb_arg == REC);
    FT_CHECK(memcmp(cb_snap, expect_pre, RECLEN) == 0);

    /* the expected final image: the start image with the record's writes (the matrix by hand) and the queue record */
    memcpy(want_ram, start_ram, PS1_RAM_SIZE);
    memcpy(want_ram + REC, expect_pre, RECLEN);
    memcpy(expect_m, start_ram + REC + 0x8C, 32);
    want_matrix(start_ram + REC, expect_m, 0x200);
    memcpy(want_ram + REC + 0x8C, expect_m, 32);
    memcpy(bad_m, start_ram + REC + 0x8C, 32);
    want_matrix(start_ram + REC, bad_m, 0x100);
    if (memcmp(bad_m, expect_m, 20) != 0) {
        nmat_flaw++; /* a matrix scaled by 0x100 is told apart */
    }
    if (flag_byte & 1) {
        u32 w[3] = {A_(REC), 0xFFFF0001u, 0}; /* obj; kind 1 and arg -1 as two halfwords; val 0 */

        memcpy(want_ram + QB, w, 12);
        p = A_(QB) + 12;
        memcpy(want_ram + QP, &p, 4);
        FT_CHECK(queue_ok(A_(REC), 1, 0xFFFFu, 0, 12, A_(QB)));
        FT_CHECK(flawed_rejected(A_(REC)) == 4);
        nqueued++;
    } else {
        FT_CHECK(rd32(QB) == 0xA5A5A5A5u && rd32(QB + 4) == 0xA5A5A5A5u && rd32(QB + 8) == 0xA5A5A5A5u && rd32(QP) == A_(QB));
        nplain++;
    }
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (ps1ram[i] != want_ram[i]) {
            fprintf(stderr, "st03 St03_eighth_scale_actor_run: flag byte 0x%02X idx %u: byte 0x%X is 0x%02X, want 0x%02X\n", flag_byte, idx, i, ps1ram[i], want_ram[i]);
            FT_CHECK(0);
            break;
        }
    }
    FT_CHECK(memcmp(g_scratch, start_scr, PS1_SCRATCH_SIZE) == 0);

    if (with_collision && (flag_byte & 1)) {
        collide();
    }
}

void functest_st03_St03_eighth_scale_actor_run(void) {
    u32 fb, idx, i;
    static const u8 FLAGS[] = {0x00, 0x01, 0x02, 0x03, 0x80, 0x81, 0xFE, 0xFF, 0x10, 0x11};

    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        base_ram[i] = (u8)rng();
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        base_scr[i] = (u8)rng();
    }

    for (fb = 0; fb < sizeof(FLAGS); fb++) {
        for (idx = 0; idx < 6; idx++) {
            run_case(FLAGS[fb], idx, idx < 2);
        }
    }
    for (i = 0; i < 200; i++) {
        run_case((u32)(rng() & 0xFFu), rng() % 8u, 0);
    }
    FT_CHECK(nqueued > 100 && nplain > 100);
    FT_CHECK(ncoll >= 16);
    FT_CHECK(nmat_flaw > 200);

    memcpy(ps1ram, orig_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, orig_scr, PS1_SCRATCH_SIZE);
}
