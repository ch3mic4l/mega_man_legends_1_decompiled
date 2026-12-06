"""The native pose builders must not copy host stack residue to actor RAM."""
from pathlib import Path
import subprocess


ROOT = Path(__file__).resolve().parents[1]


def test_pose_matrix_tail(tmp_path):
    harness = tmp_path / 'pose.c'
    harness.write_text(r'''
#include <string.h>
#include <stdio.h>
#include "psyq/libgte.h"

void Actor_pose_build_yaw(u8 *);
void Actor_pose_build_yxz(u8 *);

static u32 frame[128];
void *ps1_to_host(u32 address) { (void)address; return frame; }
s32 Pool_class_of_id(u32 id) { (void)id; return 0x20; }

/* A rotation writes only nine halfwords. The caller owns the remaining bytes. */
MATRIX *__wrap_RotMatrix(SVECTOR *r, MATRIX *m) {
    memset(m->m, 0, sizeof m->m);
    m->m[0][0] = m->m[1][1] = m->m[2][2] = 0x1000;
    return m;
}
void __wrap_RotMatrixYXZ(SVECTOR *r, MATRIX *m) { __wrap_RotMatrix(r, m); }
MATRIX *__wrap_MulMatrix0(MATRIX *a, MATRIX *b, MATRIX *out) { return out; }
MATRIX *__wrap_ScaleMatrix(MATRIX *m, VECTOR *v) { return m; }
VECTOR *__wrap_ApplyMatrix(MATRIX *m, SVECTOR *s, VECTOR *v) {
    memset(v, 0, sizeof *v);
    return v;
}

int main(void) {
    void (*build[])(u8 *) = { Actor_pose_build_yaw, Actor_pose_build_yxz };
    for (unsigned i = 0; i < 2; ++i) {
        _Alignas(4) u8 rec[960] = {0};
        build[i](rec);
        MATRIX *m = (MATRIX *)(rec + 0x160);
        if (m->m[0][0] != 0x1000) return 1;
        for (unsigned j = sizeof m->m; j < sizeof *m; ++j)
            if (rec[0x160 + j]) {
                fprintf(stderr, "builder %u copied %02x at matrix offset %u\n", i, rec[0x160 + j], j);
                return 1;
            }
    }
    return 0;
}
''')
    exe = tmp_path / 'test'
    symbols = ['RotMatrix', 'RotMatrixYXZ', 'MulMatrix0', 'ScaleMatrix', 'ApplyMatrix']
    subprocess.run(['gcc', '-O1', '-std=gnu17', '-ffunction-sections', '-fdata-sections',
                    '-fno-strict-aliasing', '-ftrivial-auto-var-init=pattern', '-funsigned-char',
                    '-DVERSION_PC', '-DNON_MATCHING', '-Iinclude', '-Isrc/pc/runtime',
                    str(harness), 'src/main/actor_anim.c', 'src/pc/psyq/libgte.c',
                    '-Wl,--gc-sections', *['-Wl,--wrap=' + s for s in symbols],
                    '-o', str(exe)], cwd=ROOT, check=True)
    subprocess.run([exe], check=True)
