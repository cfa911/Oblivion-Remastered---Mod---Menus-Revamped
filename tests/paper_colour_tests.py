"""RMI-117 (owner test 2026-11-29: Page paper - highlights 242, 28, 28 baked near-white): the page recipes the menus use
(parchment, paper_invert, page_invert, charcoal_paper, altar_panel_invert) bake all three numbers of parchmentDark /
parchmentLight, not the first number as a grey. A near-neutral pick (channels within 3) keeps the grey bake of before, byte
for byte, so the Dark pack does not change."""
import sys
import tempfile
from pathlib import Path

from PIL import Image

import source_paths

fails = []
count = 0


def check(ok, why):
    global count
    count += 1
    if not ok:
        fails.append(why)


ROOT = source_paths.ROOT
sys.path.insert(0, str(ROOT / "tools"))
from pack_builder import pipeline as pipe  # noqa: E402

GREY = {"parchmentDark": [8.0] * 3, "parchmentLight": [33.0] * 3, "panel": [28.0] * 3, "frame": [12.0] * 3,
        "enchantingFrame": [150.0, 160.0, 180.0]}
RED = dict(GREY, parchmentDark=[40.0, 6.0, 6.0], parchmentLight=[242.0, 28.0, 28.0])
NEAR = dict(GREY, parchmentDark=[8.0, 9.0, 11.0], parchmentLight=[33.0, 34.0, 36.0])   # within 3: the grey bake

RECIPES = ["parchment", "parchment:enchanting", "paper_invert:1.5", "paper_invert:3:0.7", "page_invert:3:0.7",
           "altar_panel_invert:enchantingFrame:1.5", "altar_panel_invert:enchantingFrame:1.5:12:25",
           "charcoal_paper:enchanting", "charcoal_paper:quests"]


def stock_texture(work):
    """A paper-like BC3 stock: neutral greys with grain, a dark frame band on the left (page_invert's relief), opaque."""
    w, h = 128, 64
    image = Image.new("RGBA", (w, h))
    px = []
    for y in range(h):
        for x in range(w):
            v = 30 + x if x < 20 else 150 + (x * 7 + y * 13) % 90
            px.append((v, v, v, 255))
    image.putdata(px)
    path = work / "T_Paper.dds"
    image.save(path, pixel_format="DXT5")
    return path


def mean_rgb(path, work):
    img = pipe.decode_rgba(path)
    px = [p for p in img.get_flattened_data() if p[3] > 128]
    return [sum(p[c] for p in px) / len(px) for c in range(3)]


def bake(name, values, stock, work):
    out = work / f"out-{len(list(work.iterdir()))}.dds"
    out.write_bytes(pipe.recipe(name)[2](stock, values, work, lambda _name: stock))
    return out


work = Path(tempfile.mkdtemp(prefix="mr-paper-colour-"))
stock = stock_texture(work)
for name in RECIPES:
    try:
        red = mean_rgb(bake(name, RED, stock, work), work)
        check(red[0] > 1.5 * max(red[1], red[2]) + 4,
              f"{name}: a red page pick bakes red (mean RGB {[round(c, 1) for c in red]})")
        grey = bake(name, GREY, stock, work).read_bytes()
        near = bake(name, NEAR, stock, work).read_bytes()
        check(grey == near, f"{name}: a near-neutral pick (within 3) bakes the grey bytes of its first number")
    except pipe.SkipAsset as error:
        check(False, f"{name}: skipped ({error})")

print(f"paper_colour_tests: {count} checks, {len(fails)} failures")
for f in fails:
    print("FAIL", f)
sys.exit(1 if fails else 0)
