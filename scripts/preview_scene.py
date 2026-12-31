"""The scene Hyperstorage's preview pictures are taken in: both models on foundations with belts, items and a pioneer for scale.
The containers wear the game's own textures, from vanilla/ (docs/models.md); what stands round them is imitated."""
from parts import *  # noqa: F403

BELT = Path(__file__).resolve().parents[2] / "hyperbelt/vanilla/SM_ConveyorBelt_Mk6.glb"
PAINT = {"primary": (.60, .145, .018), "secondary": (.035, .043, .055), "steel": (.075, .08, .088), "grey": (.23, .235, .24),
         "chrome": (.55, .56, .57), "rubber": (.012, .012, .013), "amber": (.85, .42, .02), "floor": (.24, .235, .225),
         "suit": (.55, .30, .10), "visor": (.02, .05, .09), "plate": (.40, .42, .45), "game": (.07, .075, .08)}
METAL = {"chrome": 1, "steel": .85, "grey": .8, "plate": 1, "game": .8}
ROUGH = {"chrome": .22, "steel": .42, "grey": .45, "primary": .38, "secondary": .45, "rubber": .8, "floor": .85, "plate": .3, "visor": .08}


EXPORTS = next(p for p in (up / "vanilla/Exports/FactoryGame/Content/FactoryGame" for up in Path(__file__).resolve().parents) if p.exists())  # from a worktree too


def sheet(m, name, kind="Non-Color"):
    node = m.node_tree.nodes.new("ShaderNodeTexImage")
    node.image = bpy.data.images.load(str(EXPORTS / "Buildable/-Shared/Texture" / name), check_existing=True)
    node.image.colorspace_settings.name = kind
    return node


def game_textures(name):
    """The factory material with the game's wear, its printed decals, or its pressed panels, in place of the material of that name."""
    if name == "decal":
        m = decal_material("new", EXPORTS)
        rough = sheet(m, "ColorAtlas_Rough.png")
        m.node_tree.links.new(rough.outputs[0], m.node_tree.nodes["Principled BSDF"].inputs["Roughness"])
    else:
        m = game_material("new", exports=EXPORTS)
    if name == "panel":  # over primary paint everywhere, so that is what shows under the relief
        nodes, link = m.node_tree.nodes, m.node_tree.links.new
        cell, split = nodes.new("ShaderNodeCombineXYZ"), next(n for n in nodes if n.type == "SEPXYZ")
        cell.inputs[0].default_value, cell.inputs[1].default_value = .16, .83
        link(cell.outputs[0], split.inputs[0])
        shader = nodes["Principled BSDF"]
        parts, flat, up, relief = (nodes.new("ShaderNode" + n) for n in ("SeparateColor", "CombineColor", "Math", "NormalMap"))
        up.operation, up.inputs[0].default_value = "SUBTRACT", 1  # Unreal's green points down
        link(sheet(m, "PanelAtlas_Nor.png").outputs[0], parts.inputs[0])
        link(parts.outputs[0], flat.inputs[0]); link(parts.outputs[1], up.inputs[1])
        link(up.outputs[0], flat.inputs[1]); link(parts.outputs[2], flat.inputs[2])
        link(flat.outputs[0], relief.inputs["Color"]); link(relief.outputs[0], shader.inputs["Normal"])
        link(sheet(m, "PanelAtlas_Mask.png").outputs[0], shader.inputs["Alpha"])
    old = bpy.data.materials.get(name)
    if old:
        old.user_remap(m)
        bpy.data.materials.remove(old)
    m.name = name


def material(name):
    if name in ("primary", "secondary", "steel", "grey", "chrome", "rubber", "decal", "panel"):
        return game_textures(name)
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    tree, new = m.node_tree, m.node_tree.nodes.new
    link = tree.links.new
    shader = tree.nodes["Principled BSDF"]
    if name == "glow":
        shader.inputs["Base Color"].default_value = (.01, .05, .06, 1)
        shader.inputs["Emission Color"].default_value = (*linear((40, 215, 255)), 1)
        shader.inputs["Emission Strength"].default_value = 1.7
        return
    colour = PAINT.get(name, (.3, .3, .3))
    place = new("ShaderNodeNewGeometry")
    big, fine = new("ShaderNodeTexNoise"), new("ShaderNodeTexNoise")
    for noise, scale, detail in ((big, .012, 6), (fine, .16, 8)):
        noise.inputs["Scale"].default_value, noise.inputs["Detail"].default_value = scale, detail
        link(place.outputs["Position"], noise.inputs["Vector"])
    # Dirt: the colour sinks a little where the large noise is high.
    dirt = new("ShaderNodeMapRange")
    link(big.outputs["Fac"], dirt.inputs[0])
    for i, v in ((1, .38), (2, .75), (3, 0), (4, .45 if name != "floor" else .3)):
        dirt.inputs[i].default_value = v
    stain = new("ShaderNodeMix"); stain.data_type = "RGBA"
    link(dirt.outputs[0], stain.inputs["Factor"])
    stain.inputs["A"].default_value, stain.inputs["B"].default_value = (*colour, 1), (*(c * .45 for c in colour), 1)
    colour_out, metal, rough = stain.outputs["Result"], METAL.get(name, 0), ROUGH.get(name, .5)
    roughness = new("ShaderNodeMapRange")
    link(fine.outputs["Fac"], roughness.inputs[0])
    for i, v in ((1, .3), (2, .7), (3, rough * .8), (4, min(1, rough * 1.3))):
        roughness.inputs[i].default_value = v
    link(roughness.outputs[0], shader.inputs["Roughness"])
    shader.inputs["Metallic"].default_value = metal
    if name in ("primary", "secondary", "steel", "amber"):  # paint worn off along the edges
        bevel, dot = new("ShaderNodeBevel"), new("ShaderNodeVectorMath")
        bevel.samples, bevel.inputs["Radius"].default_value = 4, 2.2
        dot.operation = "DOT_PRODUCT"
        link(bevel.outputs[0], dot.inputs[0]); link(place.outputs["Normal"], dot.inputs[1])
        chip = new("ShaderNodeMath"); chip.operation = "ADD"
        link(dot.outputs["Value"], chip.inputs[0])
        jitter = new("ShaderNodeMapRange")
        link(fine.outputs["Fac"], jitter.inputs[0])
        for i, v in ((1, .3), (2, .7), (3, -.10), (4, .10)):
            jitter.inputs[i].default_value = v
        link(jitter.outputs[0], chip.inputs[1])
        worn = new("ShaderNodeMapRange")
        link(chip.outputs[0], worn.inputs[0])
        for i, v in ((1, .90), (2, .84), (3, 0), (4, .8)):
            worn.inputs[i].default_value = v
        bare = new("ShaderNodeMix"); bare.data_type = "RGBA"
        link(worn.outputs[0], bare.inputs["Factor"]); link(colour_out, bare.inputs["A"])
        bare.inputs["B"].default_value = (.36, .35, .34, 1)
        colour_out = bare.outputs["Result"]
    link(colour_out, shader.inputs["Base Color"])


def move(objects, by):
    for o in objects:
        o.data.transform(Matrix.Translation(by))


def join(objects, name):
    bpy.ops.object.select_all(action="DESELECT")
    objects = list(objects)
    for o in objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    objects[0].name = name
    return objects[0]


def belts(sample, x, z, y0, y1):
    """The game's belt mesh repeated from y0 to y1, its top at z + 10, on posts, carrying plates."""
    low = [min((sample.matrix_world @ v.co)[i] for v in sample.data.vertices) for i in range(3)]
    high = [max((sample.matrix_world @ v.co)[i] for v in sample.data.vertices) for i in range(3)]
    run = high[0] - low[0]
    n = max(1, round((y1 - y0) / run))
    for i in range(n):
        o = sample.copy()
        bpy.context.collection.objects.link(o)
        o.hide_render = False
        length = (y1 - y0) / n
        o.matrix_world = (Matrix.Translation((x, y0 + (i + .5) * length, z)) @ Matrix.Rotation(math.pi / 2, 4, "Z")
                          @ Matrix.Diagonal((length / run, 1, 1, 1)) @ Matrix.Translation((-(low[0] + high[0]) / 2, 0, 0)) @ sample.matrix_world)
    y = y0 + 60
    while y < y1 - 20:
        for k in range(6):
            box((x + (k % 2) * 2, y + (k % 3), z + 13 + k * 5), (84, 58, 4), "plate", .8)
        y += 120
    for y in (y0 + 90, y1 - 90) if abs(y1 - y0) > 400 else ((y0 + y1) / 2,):
        for s in (-1, 1):
            box((x + s * (78 if z < 200 else 122), y, (z - 14) / 2), (14, 18, z - 14), "steel", 2)
        box((x, y, z - 18), (172 if z < 200 else 258, 18, 12), "steel", 2)


def pioneer(x, y, turn=0.0):
    before = {o for o in bpy.data.objects}
    for s in (-1, 1):
        lathe(s * 12, 0, [(0, 0), (10, 0), (11, 12), (9, 45), (11, 82), (0, 88)], "suit", 14)
        lathe(s * 12, -4, [(0, 0), (12, 0), (12, 10), (0, 14)], "rubber", 12)
        lathe(s * 29, 0, [(0, 72), (6, 74), (7, 100), (9, 138), (0, 144)], "suit", 12)
    lathe(0, 0, [(0, 78), (20, 80), (19, 100), (25, 130), (17, 148), (0, 150)], "suit", 18)
    box((0, 20, 118), (34, 20, 46), "secondary", 5)
    lathe(0, 0, [(0, 146), (12, 148), (17, 160), (16, 174), (8, 184), (0, 185)], "suit", 20)
    box((0, -11, 166), (24, 14, 13), "visor", 4)
    objects = {o for o in bpy.data.objects} - before
    for o in objects:
        o.data.transform(Matrix.Translation((x, y, 0)) @ Matrix.Rotation(turn, 4, "Z"))


def build(model, sizes):
    standard = join(model("Standard"), "Standard")
    move([standard], (-560, 0, 0))
    vault = join(model("Vault"), "Vault")
    move([vault], (420, 0, 0))
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(BELT))
    sample = next(o for o in set(bpy.data.objects) - before if o.type == "MESH")
    sample.scale = (100,) * 3
    bpy.context.view_layer.update()
    sample.data.materials.clear()
    sample.data.materials.append(bpy.data.materials.get("game") or bpy.data.materials.new("game"))
    sample.hide_render = True
    print("BELT", [round(d) for d in sample.dimensions])
    for cx, name in ((-560, "Standard"), (420, "Vault")):
        _, _, _, _, ins, outs = sizes[name]
        for x, floor in ins:
            belts(sample, cx + x, floor + 100, -1500 if not floor else -1050, -400)
        for x, floor in outs:
            belts(sample, cx + x, floor + 100, 400, 1500 if not floor else 1050)
    pioneer(-230, -640, .5)
    pioneer(-190, 680, 2.6)
    light(3)


# size: where it stands and how far it is turned, so the Collector shows its output end
FAMILY = {"Half": (-1500, -1400, 0), "Standard": (-650, -1400, 0), "Double": (750, -1400, 0),
          "Silo": (-2500, 900, 0), "Tall": (-1350, 900, 0), "Splitter": (-200, 900, 0), "Vault": (1200, 900, 0), "Collector": (2600, 900, 1)}


def family(model, sizes):
    for name, (x, y, turned) in FAMILY.items():
        whole = join(model(name), name)
        whole.data.transform(Matrix.Translation((x, y, 0)) @ Matrix.Rotation(turned * math.pi, 4, "Z"))
    pioneer(-1070, -1830, .3)
    pioneer(80, -1830, -.2)
    light(6)


def light(tiles):
    for i in range(-tiles, tiles + 1):  # 8 m foundations with a seam between
        for j in range(-tiles, tiles + 1):
            box((i * 800, j * 800, -50), (797, 797, 100), "floor", 3)
    for m in list(bpy.data.materials):
        material(m.name)
    scene = bpy.context.scene
    scene.world = bpy.data.worlds.new("sky")
    scene.world.use_nodes = True
    nodes = scene.world.node_tree
    sky = nodes.nodes.new("ShaderNodeTexSky")
    sky.sky_type, sky.sun_elevation, sky.sun_rotation = "NISHITA", math.radians(32), math.radians(205)
    sky.sun_size, sky.sun_intensity = math.radians(2), .55
    nodes.links.new(sky.outputs[0], nodes.nodes["Background"].inputs[0])
    nodes.nodes["Background"].inputs[1].default_value = .11
