"""Exercise the worker guard against the recorded full build before replay pytest."""
import os
from pathlib import Path
import random
import sys

from merge_parts import checkpoint, verify_products

digest = sys.argv[1]
expected = checkpoint(Path(os.environ["GAME_WORK"]) / f"merge-{digest}.json", digest)["products"]
verify_products(expected)
print("full build required paths present", len(expected))
cache = Path("build/pc_check_cache.json")
saved = cache.read_bytes() if cache.exists() else None
try:
    cache.unlink(missing_ok=True)
    verify_products(expected)
    cache.write_text("{}")
    verify_products(expected)
    print("extra cache accepted")
finally:
    if saved is None:
        cache.unlink()
    else:
        cache.write_bytes(saved)

for name in ["build/us/MML.cue", *random.Random(731).sample(expected, 3)]:
    path = Path(name)
    extra = path.with_name(path.name + ".extra")
    path.rename(extra)
    try:
        try:
            verify_products(expected)
        except ValueError as error:
            if str(error) != "missing 1 merge products: " + name:
                raise
            print("extra sibling present, refused:", error)
        else:
            raise RuntimeError("accepted missing " + name)
    finally:
        extra.rename(path)
