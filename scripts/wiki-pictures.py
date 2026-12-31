"""The wiki's pictures of a Splitter Vault: what its port lights look like, and one at work as a sorter.

    blender -b --factory-startup --python scripts/wiki-pictures.py -- <folder> <width> <samples> [lights|sorter ...]

Then denoise.sh and magick -flop, as docs/models.md.
"""
import importlib.util
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
spec = importlib.util.spec_from_file_location("tanks", Path(__file__).with_name("tanks.py"))
tk = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tk)
from parts import *  # noqa: E402,F403

mm, scene_of = tk.mm, tk.preview_scene
folder, width, samples, *names = sys.argv[sys.argv.index("--") + 1:]
# (left of the middle in Blender, upper floor): the light. The picture is flopped, so left here is left there seen from outside.
RULES = {"lights": {(True, True): "Any", (False, True): "Chosen", (True, False): "Leftovers", (False, False): "Off"},
         "sorter": {(l, u): "Chosen" for l in (True, False) for u in (True, False)}}

for name in names or RULES:
    mm.clear()
    for m in list(bpy.data.materials):
        bpy.data.materials.remove(m)
    vault = mm.model("Splitter")
    lit = {}
    for o in vault:
        if not mm.glows(o) or o.get("gauge"):
            continue
        xs, ys, zs = ([v.co[i] for v in o.data.vertices] for i in range(3))
        middle = [(min(a) + max(a)) / 2 for a in (xs, ys, zs)]
        if o.get("reject"):
            lit[o] = "Leftovers"
        elif middle[1] > 300:
            lit[o] = RULES[name][middle[0] < 0, middle[2] > 400]
        else:
            lit[o] = "Any"  # the input
    if name == "sorter":
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=str(next(up / "hyperbelt/vanilla/SM_ConveyorBelt_Mk6.glb" for up in Path(__file__).resolve().parents if (up / "hyperbelt/vanilla").exists())))
        sample = next(o for o in set(bpy.data.objects) - before if o.type == "MESH")
        sample.scale = (100,) * 3
        bpy.context.view_layer.update()
        sample.data.materials.clear()
        sample.data.materials.append(bpy.data.materials.new("game"))
        sample.hide_render = True
        for x, floor in mm.GRID:
            scene_of.belts(sample, x, floor + 100, 430, 1500 if not floor else 1050)
        aside = mm.meshes()
        scene_of.belts(sample, 0, 100, 430, 1500)
        bpy.context.view_layer.update()
        for o in mm.meshes() - aside:
            o.matrix_world = Matrix.Rotation(-math.pi / 2, 4, "Z") @ o.matrix_world  # round to the side port
        scene_of.pioneer(700, 800, 2.4)
    tk.finish(5)
    next(n for n in bpy.context.scene.world.node_tree.nodes if n.type == "TEX_SKY").sun_rotation += math.pi  # onto the output end
    glow = {n: tk.glowing("light " + n, rgb, 1.6 if n != "Off" else 0) for n, rgb in mm.LIGHTS.items()}
    for o, which in lit.items():
        o.data.materials[0] = glow[which]
    view, shape, aimed = {"lights": ((.0, 1, .12), .8, [o for o in vault if max(v.co.y for v in o.data.vertices) > 400]), "sorter": ((.95, 1, .5), .66, vault)}[name]
    tk.shoot("%s/%s.png" % (folder, name), aimed, view, int(width), int(samples), shape, 42, 1.03 if name == "lights" else 1.22)
