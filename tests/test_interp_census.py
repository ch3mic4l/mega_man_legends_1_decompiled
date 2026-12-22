"""Independent N7 fixtures. Each field below has one deliberate corruption."""
import pytest

from tools.pc.interp_census import insert, pairs, trace

ROW = "N7 1 3 0 1 1 -5 2 3 4095 0 0 0"
NEXT = "N7 2 3 0 1 1 -2 6 3 1 -1 0 -2000"


def test_labels_are_independent_of_speed():
    assert list(pairs(trace(ROW+"\n"+NEXT, 2))) == [(2, "", (25, 2, 1))]
    for mask in (1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192,
                 16384, 32768, 65536, 131072, 262144, 524288, 1048576, 2097152, 3):
        placed = ROW.replace("N7 1", "N7 2")[:-3]+f"{mask} 0"
        assert list(pairs(trace(ROW+"\n"+placed, 2))) == [(2, str(mask), (0, 0, 0))]
    for change in ("2 4 0", "2 3 1"):
        assert list(pairs(trace(ROW+"\n"+NEXT.replace("2 3 0", change), 2))) == [(2, "map", (25, 2, 1))]
    for views in (0, 2):
        bad = NEXT.replace("1 1 -2", f"1 {views} -2")
        assert not list(pairs(trace(ROW+"\n"+bad, 2)))


@pytest.mark.parametrize("index,value", enumerate(
    ["N7x", "2", "256", "-1", "2", "-1", "2147483648", "-2147483649", "1.0", "32768", "-32769", "4194304", "32768"]))
def test_corrupt_field(index, value):
    fields = ROW.split()
    fields[index] = value
    with pytest.raises(ValueError) as error:
        trace(" ".join(fields), 1)
    print(index, error.value)


@pytest.mark.parametrize("text", ["", ROW, NEXT, NEXT+"\n"+ROW, ROW+"\n"+ROW,
                                ROW+"\n"+NEXT[:-6], ROW+"\n"+NEXT+" 0", ROW+"\n"+NEXT+"\n"+NEXT])
def test_incomplete_or_reordered(text):
    with pytest.raises(ValueError) as error:
        trace(text, 2)
    print(error.value)


def test_site_moved():
    lines = ["case 3:\n"]
    insert(lines, 1, "case 3:", "mark();")
    assert lines == ["case 3:\nmark();\n"]
    with pytest.raises(ValueError, match="missing observer site") as error:
        insert(lines, 1, "case 4:", "mark();")
    print(error.value)
