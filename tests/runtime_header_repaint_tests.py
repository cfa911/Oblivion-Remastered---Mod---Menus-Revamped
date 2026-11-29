"""RMI-116: the Inventory/Magic header lines (our own widgets, [Skin] rule and guide) repaint when the colour style changes.

The in-game Pack Builder's Runtime tab changes darkstyle at once (builder/LiveWidgets.cpp darkstyle::Set); the header layout
pass (every 150 ms while the menu is open) must then repaint the lines already on screen, not only lines it creates
(owner test 2026-11-28: the lines stayed grey). Source checks.
"""
import sys
import source_paths

src = source_paths.read("picker")
fails = []
count = 0


def check(ok, why):
    global count
    count += 1
    if not ok:
        fails.append(why)


layout = source_paths.function(src, "bool Picker::LayoutInventoryHeaders(")
check(bool(layout), "LayoutInventoryHeaders found")
check("darkstyle::Generation()" in layout, "the header layout reads the colour style generation")
check("inventoryHeaderSkinGeneration" in src.split("bool Picker::LayoutInventoryHeaders(")[0],
      "each picker remembers the style generation its header lines were painted with")
check(layout.count("ui::RoundedBox(guide") >= 2,
      "an existing header line is repainted (not only a newly created one)")

print(f"runtime_header_repaint_tests: {count} checks, {len(fails)} failures")
for f in fails:
    print("FAIL", f)
sys.exit(1 if fails else 0)
