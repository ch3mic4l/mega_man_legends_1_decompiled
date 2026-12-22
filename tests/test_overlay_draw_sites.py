from tools.pc.overlay_draw_sites import census


def test_planted_projection(tmp_path, capsys):
    folder = tmp_path / "shl_01"
    folder.mkdir()
    (folder / "probe.c").write_text("""
void Model_draw_placed(void);
void planted(int x)
{
    /* gte_rtpt(); */ const char *ignored = "gte_rtps()";
    if (x) { gte_ctc2_rt(ptr); gte_rtps(); gte_rtps(); }
    Model_draw_placed();
    Camera_motion_pos_x = x;
    if (Effect_sprite_queue[x] == 0) Effect_sprite_queue[x] = x;
    addPrim(ot, p);
}
""")
    census(tmp_path)
    out = capsys.readouterr().out
    assert "gte shl_01/probe.c planted gte_rtps 2 first 6" in out
    assert "camera-write shl_01/probe.c planted Camera_motion_pos_x" in out
    assert "total shl_01 1 1 3 1" in out
