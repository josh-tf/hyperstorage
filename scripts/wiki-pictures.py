"""The wiki's pictures of containers: what the port lights look like, and four at work among the game's own belts and items.

    GAME=<asset export, see tools/blender-parts/game_scene.py> \\
        blender -b --factory-startup --python scripts/wiki-pictures.py -- <folder> <width> <samples> [lights|sorter|stock|clean|overflow ...]

Then denoise.sh and magick -flop, as docs/models.md.
"""
import importlib.util
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
spec = importlib.util.spec_from_file_location("tanks", Path(__file__).with_name("tanks.py"))
tk = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tk)
from parts import *  # noqa: E402,F403,I001 - before game_scene, whose ground() is the one used
from game_scene import belts, ground, midday  # noqa: E402

mm = tk.mm
folder, width, samples, *names = sys.argv[sys.argv.index("--") + 1:]
OUT, IN = 1, -1
C, L, A, O = "Chosen", "Leftovers", "Any", "Off"
MIXED = ("plate", "wire", "screw", "concrete", "rod")
# size, the side port's light, each output's light by (x, floor), belts: (end, x, floor, items), side belt's items, view, shape, lens, room.
# x and y are Blender's. The pictures are flopped, so left here is left seen from outside.
SCENES = {
    "lights": ("Splitter", L, {(-200, 400): A, (200, 400): C, (-200, 0): L, (200, 0): O}, [], None, (.0, 1, .12), .8, 42, 1.03),
    "sorter": ("Splitter", L, {(x, z): C for x, z in mm.GRID},
               [(OUT, 200, 400, ("plate",)), (OUT, -200, 400, ("rod",)), (OUT, 200, 0, ("screw",)), (OUT, -200, 0, ("wire",)), (IN, 0, 0, MIXED)],
               ("concrete",), (.95, 1, .5), .62, 42, 1.22),
    "stock": ("Double", L, {(-200, 0): O, (200, 0): O}, [(IN, 200, 0, MIXED)], MIXED, (.95, -.8, .55), .56, 42, 1.4),
    "clean": ("Standard", L, {(0, 0): A}, [(IN, 0, 0, ("screw", "screw", "wire", "screw")), (OUT, 0, 0, ("screw",))], ("wire",), (1, .5, .5), .5, 42, 1.45),
    "overflow": ("Tall", L, {(0, 0): L, (0, 400): L}, [(IN, 0, 0, ("concrete",)), (OUT, 0, 0, ("concrete",))], None, (1, .55, .4), .56, 42, 1.2),
}

for name in names or SCENES:
    size, side, rules, runs, aside, view, shape, lens, room = SCENES[name]
    mm.clear()
    for m in list(bpy.data.materials):
        bpy.data.materials.remove(m)
    made = mm.model(size)
    settle(made)  # faces in one plane render black
    lit = {}
    for o in made:
        if not mm.glows(o) or o.get("gauge"):
            continue
        x, y, z = (sum(f(v.co[i] for v in o.data.vertices) for f in (min, max)) / 2 for i in range(3))
        # the outputs' own, or the inputs' and the side port's
        lit[o] = side if o.get("reject") else rules[min(rules, key=lambda p: (p[0] - x) ** 2 + (p[1] + 200 - z) ** 2)] if y > 0 else "Any"
    tk.finish(5)  # repaints every material there is, so the game's come after it
    glow = {n: tk.glowing("light " + n, rgb, 1.1 if n != "Off" else 0) for n, rgb in mm.LIGHTS.items()}
    for o, which in lit.items():
        o.data.materials[0] = glow[which]
    ground()
    for way, x, floor, items in runs:
        # An input's belts are an output's turned round. Upper ones run on without poles, which would stand in the lower belts.
        belts((way * x,), floor + 100, 400, 2800, items, not floor, 0 if way == OUT else 180)
    if aside:  # the side port's: its mouth is at x 498 on a wide one, 248 on a narrow one, and the belt joins 80 further in
        belts((0,), 100, 410 if mm.SIZES[size][0] > 500 else 170, 2610, aside, True, -90)
    midday(view)
    aimed = [o for o in made if max(v.co.y for v in o.data.vertices) > 400] if name == "lights" else made
    tk.shoot("%s/%s.png" % (folder, name), aimed, view, int(width), int(samples), shape, lens, room)
