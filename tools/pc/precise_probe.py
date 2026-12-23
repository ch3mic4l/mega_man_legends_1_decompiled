"""Instrument a disposable MJS checkout only, after the regular pc_gtetest."""
import os
from pathlib import Path
import re

if not os.environ.get("MJS_JOB_ID") or not Path("build/pc/pc_gtetest").is_file():
    raise SystemExit("requires a disposable MJS pc build")


def patch(path, pattern, replacement, count=1):
    file = Path(path)
    result, found = re.subn(pattern, replacement, file.read_text(), flags=re.M)
    if found != count:
        raise SystemExit(f"{path}: expected {count} sites, got {found}: {pattern}")
    file.write_text(result)


def after(path, line, code, count=1):
    patch(path, re.escape(line), lambda m: m[0] + "\n" + code, count)


main = "src/pc/game/pc_main.c"
gte = "src/pc/gte/gte.c"
record = "src/pc/features/precise/record.c"
world = "src/main/world_draw.c"
actor = "src/main/actor_math.c"
after("tools/pc/configure_pc.py", "def game_cflags(unit_flags, pc_flags=PC_FLAGS):",
      '    pc_flags = pc_flags + ["-g", "-fno-optimize-sibling-calls", "-fsanitize=kernel-address", '
      '"--param=asan-instrumentation-with-call-threshold=0", "--param=asan-stack=0", "--param=asan-instrument-reads=0"]')
after(main, "static void on_frames_reached(void) {", "    extern void p5_report(void); p5_report();")
after(main, "    pc_hooks_set_frame_limit(frame_limit, on_frames_reached);",
      "    extern void p5_install(void); p5_install();")
with open(record, "a") as out:
    out.write("\n" + Path("tools/pc/precise_probe.c").read_text())
after(record, "void pc_precise_clear(void) {",
      "    extern void probe_clear(void); probe_clear();")
after(record[:-1] + "h", "    uint32_t screen;", "    unsigned id;")
after(record, "    v->screen = screen;", "    static unsigned next_id; v->id = ++next_id;")
after(record, "        v.view[0] = x->view[0];", "        extern int p5_fault; if (p5_fault == 3) v.view[2] += 1;")
after(gte, "    RECORD(PC_HOOK(precise_project, t44, n, ir_val(1), ir_val(2), CTRL, DATA[R_SXY2], vec, sf_shift == 12 && !lm_bit));",
      "    extern unsigned probe_project(void); probe_project();")
after(gte, "void pc_gte_mtc2(uint32_t n, uint32_t v)\n{",
      "    extern void probe_reg(unsigned); probe_reg(n & 31);")
after(gte, "    RECORD(PC_HOOK(precise_store, n & 31u, addr, v));",
      "    extern void probe_store(unsigned, void *, unsigned, uintptr_t);\n"
      "    probe_store(n & 31, addr, v, (uintptr_t)__builtin_return_address(0) - 1);")
for file in (world, actor):
    patch(file, r"\A", "extern void probe_copy(const void *, const void *);\n"
          "extern void probe_face(const void *, const unsigned *, unsigned, int);\n")
patch(world, r"^( +)(prim\[\d\]) = (work->sxy\[\w+\]);$",
      r"\g<0>\n\1probe_copy(&\2, &\3);", 21)
after(world, "gte_swc2_sxy3_at(tri, 8, 0x10, 0x18);", "probe_face(tri, sxy, idx, 3);", 2)
after(world, "PS1_SET_HALF_PAIR_WORD(quad->x3, quad->y3, sxy[vd]);",
      "probe_face(quad, sxy, idx, 4);", 2)
after(actor, "gte_swc2(14, prim, 0x18);", "probe_face(prim, sxy, corners, 3);", 2)
after(actor, "prim[8] = sxy[corners >> 24];", "probe_copy(&prim[8], &sxy[corners >> 24]);")
# The synthesized records inherit the Y source or reflected source ID.
after(world, "PS1_SET_HALF_PAIR_WORD(prim->x3, prim->y3, ((u32)(screen[2].y * 2 - screen[0].y) << 16) | (u16)(screen[2].x * 2 - screen[0].x));",
      "probe_copy(&prim->x2, &prim->x1); probe_copy(&prim->x3, &prim->x0);")
model = "src/main/model_tables.c"
patch(model, r"\A", "extern void probe_copy(const void *, const void *);\n")
after(model, "*(u32 *)(rec + 0x18) = ((u32)(s32)sxy1[1] << 16) | (u16)sxy[0];",
      "probe_copy(rec+16, rec+8); probe_copy(rec+24, rec+32);", 2)
after(model, "rec->radius = ((u32)(s32)sxy1.vy << 16) | (u16)sxy0.vx;",
      "probe_copy(&rec->z, &rec->xy); probe_copy(&rec->radius, &rec->flags);")

# The seeded mode exits before startup. Count real calls and completed
# packets separately: a queue may be empty or every entry may be culled.
after(main, "int main(int argc, char **argv) {",
      '    extern int p5_test(const char *); if (getenv("P5_TEST")) return p5_test(getenv("P5_TEST"));')
for file in (model, world):
    patch(file, r"\A", "extern int p5_fault; extern unsigned p5_calls[3], p5_packets[3];\n")
for i, signature in enumerate(("Effect_draw_queued_sprites(void)", "Effect_draw_queued_squares(void)",
                               "Model_draw_billboard(u8 *rec, s32 flags)")):
    after(world if i == 2 else model, f"void {signature} {{", f"    p5_calls[{i}]++;", 2 if i == 0 else 1)
for i, store in enumerate(("probe_copy(rec+16, rec+8); probe_copy(rec+24, rec+32);",
                           "probe_copy(&rec->z, &rec->xy); probe_copy(&rec->radius, &rec->flags);")):
    patch(model, re.escape(store) + r"([^\n]*\n *)PC_HOOK\(precise_splice, rec\);",
          store + rf"\1p5_packets[{i}]++; if (p5_fault != {i}) PC_HOOK(precise_splice, rec);")
patch(world, re.escape("PC_HOOK(precise_reflect, prim, &screen[2]);"),
      "p5_packets[2]++; PC_HOOK(precise_reflect, prim, &screen[p5_fault == 2 ? 1 : 2]);")
