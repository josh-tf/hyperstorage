"""Hyperstorage's models. Headless Blender 4.3 (authoring only; needs ../tools/blender-parts, and vanilla/ for pictures):

    blender -b --factory-startup --python scripts/make-models.py -- export            OBJs into assets/, with bounds and triangle counts
    blender -b --factory-startup --python scripts/make-models.py -- look <folder> [size[:view 0-3] ...]   quick pictures
    blender -b --factory-startup --python scripts/make-models.py -- icons [name ...]  build menu icons into assets/icons/
    blender -b --factory-startup --python scripts/make-models.py -- renders         the same, large, for make-banner.mjs
    blender -b --factory-startup --python scripts/make-models.py -- scene <x.blend>   a lit scene to render with render-preview.py
    blender -b --factory-startup --python scripts/make-models.py -- family <x.blend>  the same with every size in it (its shot: family)

cm, base at z 0, inputs at -Y, outputs at +Y. The vanilla container for scale: 498 wide, body to y 440, port tunnels to 480,
belts join at y 400 and 1 m up (belt top z 110). A size is a row in SIZES; everything else is worked out from it.

Exports, mirrored in Y because Unreal's OBJ import mirrors it back: SM_Hyperstorage<Size> (paint only), its <Size>Gauge (every fill
bar at full, standing on z 0, which the mod scales) and one PortIn and PortOut (a port's lights, for a port at x 0 on the floor).
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(next(p for p in (up / "tools/blender-parts" for up in ROOT.parents) if p.exists())), str(ROOT / "scripts")]
from parts import *  # noqa: E402,F403

# name: width, height, half depth of the body, bays along the side, input and output (x, floor z)
GRID = [(x, z) for z in (0, 400) for x in (-200, 200)]  # whole metres, 4 m apart, like the game's: or belts can't run straight on its grid
ONE = [(0, 0)]
SIZES = {
    "Half": (490, 386, 190, 1, ONE, ONE),
    "Standard": (490, 386, 440, 3, ONE, ONE),
    "Tall": (490, 786, 440, 3, [(0, 0), (0, 400)], [(0, 0), (0, 400)]),
    "Double": (990, 386, 440, 3, GRID[:2], GRID[:2]),
    "Vault": (990, 786, 440, 3, GRID, GRID),
    "Splitter": (990, 786, 440, 3, ONE, GRID),
    "Collector": (990, 786, 440, 3, GRID, ONE),
    "Silo": (990, 386, 440, 3, GRID[:2], GRID[:2]),  # its base; the tank stands on that
}
LOW, FOOT, SHOULDER = 42, 38, 82  # the shell's underside, and its lower and upper cut corners
RIM = 58  # how long the end frames are
FILL = .64  # the gauges, in pictures
GAUGE = 103  # where every fill bar starts; GaugeBase in HyperstorageContainer.cpp
SILO, TANK, SILO_GAUGE = 1586, 400, 460  # the Silo's top, its tank's radius, and where its bars start (SiloGaugeBase in HyperstorageContainer.cpp)
SIDE = 477  # the side port is an end port whose y 0 is this far inside the shell's face, so its mouth stands 3 proud; SidePort in HyperstorageContainer.cpp
LIGHTS = {"Any": (255, 255, 255), "Chosen": (40, 215, 255), "Leftovers": (255, 170, 30), "Off": (18, 20, 22), "Fluid": (22, 22, 22)}  # what ports and gauges glow


def meshes():
    return {o for o in bpy.data.objects if o.type == "MESH"}


def turned(objects, matrix):
    for obj in objects:
        obj.data.transform(matrix)
    return objects


def prism(points, low, high, cell, axis=1, bevel=1.5, hole=None):
    """An outline pushed from low to high along axis; points are in the other two axes in order. hole makes it a frame."""
    def at(p, d):
        return Vector((d, p[0], p[1]) if axis == 0 else (p[0], d, p[1]) if axis == 1 else (p[0], p[1], d))
    bm, n = bmesh.new(), len(points)
    if hole:
        loops = [[bm.verts.new(at(p, d)) for p in line] for line, d in ((points, low), (points, high), (hole, high), (hole, low))]
        for a, b in zip(loops, loops[1:] + loops[:1]):
            for i in range(n):
                bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    else:
        ends = [[bm.verts.new(at(p, d)) for p in points] for d in (low, high)]
        for end in ends:
            bm.faces.new(end)
        for i in range(n):
            bm.faces.new((ends[0][i], ends[0][(i + 1) % n], ends[1][(i + 1) % n], ends[1][i]))
    return add(bm, cell, bevel=bevel)


def cut(x, z, width, height, corner):
    w, h, c = width / 2, height / 2, corner
    return [(x + a, z + b) for a, b in ((-w, -h + c), (-w + c, -h), (w - c, -h), (w, -h + c), (w, h - c), (w - c, h), (-w + c, h), (-w, h - c))]


def rod(a, b, radius, cell="steel", sides=8):
    a, b = Vector(a), Vector(b)
    turned([lathe(0, 0, [(0, 0), (radius, 0), (radius, (b - a).length), (0, (b - a).length)], cell, sides)],
           Matrix.Translation(a) @ (b - a).to_track_quat("Z", "Y").to_matrix().to_4x4())


# What is used of the game's two sheets of details, which its own buildings wear too: left, top, right, bottom, from the top left.
# decal: printed, cut out by its alpha (ColorAtlas). panel: pressed into the paint under it (PanelAtlas).
SHEETS = {
    "decal": {"hazard": (0, .88, 1, .998), "ficsit": (.813, .447, 1, .497), "ficsit dark": (.813, .5, 1, .55), "arrow": (.255, .444, .373, .544),
              "cover": (.755, .186, .87, .3), "exclaim": (.626, .758, .75, .869), "electric": (.75, .758, .876, .869), "crush": (.626, .627, .75, .744)},
    "panel": {"hatch": (.588, .003, .718, .288), "double": (.72, 0, .998, .113), "slats": (.756, .294, .872, .408), "tread": (.151, .11, .399, .36)}}
CELLS["decal"] = (.666, .3995, .6855, .419)  # a shape made of decal is the white of its red and white tape, where that has no scratches
SIGNS = ("exclaim", "electric", "crush")  # triangles: their neighbours on the sheet come right up to them


def stick(sheet, what, at, facing, size, up=(0, 0, 1), round_z=0.0):
    """One detail, width and height in size, flat on what is at that point. round_z: bent round the Z axis at that radius instead.
    The hazard tape runs on for as long as it is wide. Unreal shows a model as its mirror image, so these are made mirrored."""
    (u0, v0, u1, v1), out = SHEETS[sheet][what], .5
    if what == "hazard":
        u1 = u0 + (v1 - v0) * size[0] / size[1]
    at, n, up = Vector(at), Vector(facing).normalized(), Vector(up).normalized()
    right = n.cross(up)
    bm = bmesh.new()
    layer = bm.loops.layers.uv.new("UVMap")
    steps = 8 if round_z else 1
    if what in SIGNS:
        shapes = [((-1, -1), (1, -1), (0, 1))]
    else:
        shapes = [((a, -1), (b, -1), (b, 1), (a, 1)) for a, b in ((2 * i / steps - 1, 2 * (i + 1) / steps - 1) for i in range(steps))]
    for shape in shapes:
        corners = []
        for a, b in shape:
            if round_z:
                turn = Matrix.Rotation(right.dot(Vector((-n.y, n.x, 0))) * a * size[0] / 2 / round_z, 4, "Z")
                corners.append(turn @ (n * (round_z + out)) + Vector((0, 0, at.z + b * size[1] / 2)))
            else:
                corners.append(at + n * out + right * a * size[0] / 2 + up * b * size[1] / 2)
        face = bm.faces.new([bm.verts.new(c) for c in corners])
        for loop, (a, b) in zip(face.loops, shape):
            loop[layer].uv = (u0 + (u1 - u0) * (a + 1) / 2, 1 - (v1 + (v0 - v1) * (b + 1) / 2))
        face.normal_update()
        if face.normal.dot(n) < 0:
            face.normal_flip()
    mesh = bpy.data.meshes.new(sheet)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(sheet, mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(bpy.data.materials.get(sheet) or bpy.data.materials.new(sheet))


def bolt(at, facing, radius=4):
    turned([lathe(0, 0, [(radius * 1.25, -1), (radius * 1.1, 2.6), (0, 2.6)][::-1], "chrome", 6, False)],
           Matrix.Translation(at) @ Vector(facing).to_track_quat("Z", "Y").to_matrix().to_4x4())


class Shell:
    """The cross-section every size shares: a box with its four long edges cut off."""

    def __init__(self, width, top, depth=440, silo=False):
        self.w, self.top, self.depth, self.silo = width / 2, top, depth, silo
        self.back = 300 if depth > 300 else 334  # how far in a port's tunnel ends: shorter in the Half, where it would meet the side port's

    def outline(self, inset=0):
        w, lo, hi, f, s = self.w - inset, LOW + inset, self.top - inset, FOOT - inset * .4, SHOULDER - inset * .4
        return [(-w + f, lo), (w - f, lo), (w, lo + f), (w, hi - s), (w - s, hi), (-w + s, hi), (-w, hi - s), (-w, lo + f)]

    def skin(self, edge, a, b, y0, y1, cell, out=6, back=24, bevel=2.5):
        """An armour plate on one edge of the outline, from a to b cm along it (negative: from its far end)."""
        P, Q = (Vector(self.outline(0)[i % 8]) for i in (edge, edge + 1))
        along = (Q - P).normalized()
        length, normal = (Q - P).length, Vector((along.y, -along.x))
        a, b = (v if v >= 0 else length + v for v in (a, b))
        return prism([P + along * u - normal * d for u, d in ((a, out), (b, out), (b, back), (a, back))], y0, y1, cell, 1, bevel)


def band(shell, y, half):
    """A steel rib round the shell: a wide flat hoop, a raised one on it, bolts, and a lifting eye on each shoulder."""
    prism(shell.outline(5), y - half, y + half, "steel", 1, 2.5, shell.outline(30))
    prism(shell.outline(0), y - half * .5, y + half * .5, "secondary", 1, 2, shell.outline(12))
    side = shell.top - SHOULDER
    for s in (-1, 1):
        for z in (LOW + FOOT + 16, side - 16, *([(LOW + FOOT + side) / 2] if side > 500 else [])):
            for dy in (-1, 1):
                bolt((s * (shell.w - 5), y + dy * half * .74, z), (s, 0, 0), 3.2)
        x, z = s * (shell.w - SHOULDER * .5), shell.top - SHOULDER * .5
        eye = prism(cut(0, 0, 40, 44, 11), -5, 5, "chrome", 1, 1.5, cut(0, 3, 18, 20, 5))
        turned([eye], Matrix.Translation((x + s * 3, y, z + 3)) @ Matrix.Rotation(s * math.pi / 4, 4, "Y"))


def gauge(shell, s, y, half, low, high, base=GAUGE):
    """The fill gauge: dark glass in a housing with a scale beside it. The lit bar is what the mod will scale in the game."""
    x = shell.w
    mid, tall = (low + high) / 2, high - low
    prism(cut(y, mid, half * 2, tall, 10), *sorted((s * (x - 24), s * (x - 3))), "steel", 0, 2, cut(y, mid, half * 2 - 18, tall - 22, 6))
    box((s * (x - 17), y, mid), (6, half * 2 - 16, tall - 20), "rubber", 0)
    z0, z1 = low + 18, high - 18
    wide = half * 2 - 38
    assert z0 == base
    box((s * (x - 11), y - 5, z0 + (z1 - z0) * FILL / 2), (8, wide, (z1 - z0) * FILL), "glow", 1.5)["gauge"] = True
    steps = 10 if tall < 400 else 20
    for i in range(steps + 1):
        z = z0 + (z1 - z0) * i / steps
        major = i % 5 == 0
        box((s * (x - 12), y + half - 14 - (0 if major else 1.5), z), (4, 9 if major else 5, 2.4 if major else 1.4), "chrome", 0)
    for z in (z0 + (z1 - z0) * f for f in ((.5,) if tall < 400 else (.25, .5, .75))):  # clamps over the glass
        box((s * (x - 6), y - 5, z), (7, wide + 10, 7), "steel", 1.5)


def bay(shell, y0, y1, kind, door=False):
    """The armour between two ribs. kind 0: louvres, 1: ribs, 2: service hatch. door: the side port instead, on the +X side."""
    side0, side1 = LOW + FOOT, shell.top - SHOULDER
    mid, wide = (y0 + y1) / 2, y1 - y0
    half = 33
    long = side1 - side0
    for s, edge in ((1, 2), (-1, 6)):
        if door and s > 0:
            side_port(shell, mid, wide)
            continue
        if shell.silo:  # its gauges are on the tank; pipes here
            z = (side0 + side1) / 2
            box((s * (shell.w - 20), mid, z), (8, half * 2, long - 10), "rubber", 0)
            for i in (-1, 0, 1):
                rod((s * (shell.w - 9), mid + i * 19, side0 + 5), (s * (shell.w - 9), mid + i * 19, side1 - 5), 7, "chrome", 10)
            for h in (-.3, .3):
                box((s * (shell.w - 9), mid, z + h * long), (17, half * 2, 13), "steel", 2)
        else:
            gauge(shell, s, mid, half, side0 + 5, side1 - 5)
        for d in (-1, 1):
            a, b = sorted((mid + d * (half + 4), mid + d * (wide / 2 - 4)))
            c, w = (a + b) / 2, b - a
            cuts = [side0 + 5, side1 - 5] if long < 400 else [side0 + 5, side0 + long * .5, side1 - 5]
            for z0, z1 in zip(cuts, cuts[1:]):
                z1 -= 0 if z1 == cuts[-1] else 6
                z = (z0 + z1) / 2
                box((s * (shell.w - 16), c, z), (20, w, z1 - z0), "primary", 3)
                x = s * (shell.w - 6)
                if kind == 0:  # louvres in a dark recess
                    box((x, c, z1 - 52), (2, w - 18, 70), "rubber", 0)
                    for i in range(6):
                        louvre = box((0, 0, 0), (9, w - 20, 3), "steel", .6)
                        turned([louvre], Matrix.Translation((x, c, z1 - 80 + i * 11)) @ Matrix.Rotation(s * .6, 4, "Y"))
                    box((x, c, z0 + (z1 - z0) * .28), (5, w - 22, (z1 - z0) * .3), "primary", 2)
                    if z0 == cuts[0] and z1 - z0 > 150:
                        stick("decal", "exclaim" if d > 0 else "crush", (x + s * 2.5, c, z0 + (z1 - z0) * .28), (s, 0, 0), (44, 40))
                elif kind == 1:  # a pressed hatch
                    high = min(z1 - z0 - 56, (w - 10) * 2.6)
                    stick("panel", "hatch", (x, c, z1 - 14 - high / 2), (s, 0, 0), (w - 10, high))
                    stick("decal", "ficsit", (x, c, z0 + 24), (s, 0, 0), (40, 10.7))
                else:  # a hatch with hinges and a handle
                    prism(cut(c, z, w - 14, z1 - z0 - 30, 9), *sorted((x - s * 4, x + s * 3)), "primary", 0, 2)
                    for h in (-1, 1):
                        box((x + s * 2, c - d * (w / 2 - 10), z + h * (z1 - z0) * .27), (7, 8, 22), "steel", 1.5)
                    rod((x + s * 4.5, c + d * (w / 2 - 20), z - 18), (x + s * 4.5, c + d * (w / 2 - 20), z + 18), 2.2, "chrome", 8)
                    for h in (-18, 18):
                        box((x + s * 2, c + d * (w / 2 - 20), z + h), (8, 6, 5), "steel", 1)
                    if z1 - z0 > 150:
                        stick("panel", "slats", (x + s * 3, c - d * 3, z1 - 56), (s, 0, 0), (w - 26, w - 26))
                    if z0 == cuts[0] and z1 - z0 > 120:
                        stick("decal", *(("electric", (x + s * 3, c - d * 3, z0 + 50), (s, 0, 0), (40, 37)) if d > 0 else ("cover", (x + s * 3, c - d * 3, z0 + 50), (s, 0, 0), (40, 40))))
                for dz in (z0 + 9, z1 - 9):
                    bolt((x, a + 8, dz), (s, 0, 0), 2.2)
                    bolt((x, b - 8, dz), (s, 0, 0), 2.2)
    for edge in (3, 5):  # shoulders: two plates with a seam
        shell.skin(edge, 5, 56, y0 + 4, y1 - 4, "primary", 6)
        shell.skin(edge, 61, -5, y0 + 4, y1 - 4, "primary", 9)
        shell.skin(edge, 24, 37, y0 + 26, y1 - 26, "secondary", 3, 10, 1.5)
        P, Q = (Vector(p) for p in shell.outline(0)[edge:edge + 2])
        along, s = (Q - P).normalized(), 1 if edge == 3 else -1
        x, z = P + along * ((61 + (Q - P).length - 5) / 2) - Vector((along.y, -along.x)) * 9
        stick("panel", "double", (x, mid, z), (s, 0, 1), (min(wide, 300) - 26, 42), (-s, 0, 1))
        if kind != 1:
            stick("decal", "ficsit", (x + s * .3, mid, z + .3), (s, 0, 1), (86, 23), (-s, 0, 1))
    for edge in (1, 7):
        shell.skin(edge, 3, -3, y0 + 3, y1 - 3, "secondary", 7)
    shell.skin(0, 2, -2, y0, y1, "secondary", 12)
    roof(shell, y0, y1, kind)


def roof(shell, y0, y1, kind):
    top, x0, x1 = shell.top, -shell.w + SHOULDER, shell.w - SHOULDER
    mid, wide = (y0 + y1) / 2, y1 - y0
    if shell.silo:
        box((0, mid, top - 20), (x1 - x0 - 8, wide + 48, 14), "secondary", 1)
        if kind != 1:  # the four corners the tank leaves
            for s in (-1, 1):
                x, y = s * (x1 - 58), mid + (wide / 2 - 58) * (1 if mid > 0 else -1)
                box((x, y, top - 9), (104, 104, 14), "primary", 3)
                stick("panel", "tread", (x, y, top - 2), (0, 0, 1), (68, 68), (0, 1, 0))
                for a in (-1, 1):
                    for b in (-1, 1):
                        bolt((x + a * 41, y + b * 41, top - 2), (0, 0, 1), 3)
        return
    n = 1 if shell.w < 300 else 3
    box((0, mid, top - 20), (x1 - x0 - 8, wide - 4, 14), "secondary", 1)
    step = (x1 - x0) / n
    for i in range(n):
        c = x0 + (i + .5) * step
        for d in (-1, 1):  # painted plates each side of what stands in the middle
            box((c + d * (step / 2 - 38), mid, top - 12), (62, wide - 10, 14), "primary", 3)
            for q in (-1, 1):
                box((c + d * (step / 2 - 38), mid + q * wide * .24, top - 4.5), (40, wide * .3, 4), "primary", 1.5)
                for part in (-1, 1):
                    stick("panel", "tread", (c + d * (step / 2 - 38), mid + q * wide * .24 + part * wide * .07, top - 2.5), (0, 0, 1), (35, wide * .13), (0, 1, 0))
        inner = step - 150
        what = (kind + i) % 3
        if what == 0:  # a fan under a grille
            r = min(inner, wide - 30) / 2
            ring(c, mid, r - 12, r, top - 14, top + 3, "steel", 32, 3)
            lathe(c, mid, [(0, top - 13), (r - 11, top - 13), (r - 11, top - 11), (0, top - 11)], "rubber", 32)
            lathe(c, mid, [(0, top - 12), (16, top - 12), (14, top + 1), (0, top + 1)], "chrome", 20)
            for a in range(7):
                blade = box((r * .5, 0, 0), (r * .62, 24, 2), "grey", .8)
                turned([blade], Matrix.Translation((c, mid, top - 6)) @ Matrix.Rotation(a * math.tau / 7, 4, "Z") @ Matrix.Rotation(.45, 4, "X"))
            for a in range(3):
                bar = box((0, 0, top + 2), (r * 2 - 10, 3, 3), "steel", .6)
                turned([bar], Matrix.Translation((c, mid, 0)) @ Matrix.Rotation(a * math.pi / 3, 4, "Z"))
        elif what == 1:  # the vault hatch and its wheel
            lathe(c, mid, [(0, top - 14), (68, top - 14), (68, top - 4), (60, top + 4), (0, top + 4)], "steel", 40)
            lathe(c, mid, [(0, top + 3), (50, top + 3), (46, top + 9), (0, top + 9)], "primary", 40)
            for a in range(10):
                bolt((c + 59 * math.cos(a * math.tau / 10), mid + 59 * math.sin(a * math.tau / 10), top + 3.6), (0, 0, 1), 2.6)
            lathe(c, mid, [(0, top + 8), (9, top + 8), (7, top + 21), (0, top + 21)], "chrome", 16)
            ring(c, mid, 26, 31, top + 16, top + 21, "chrome", 28, 2)
            for a in range(4):
                spoke = box((15, 0, top + 18.5), (28, 4, 3.4), "chrome", 1)
                turned([spoke], Matrix.Translation((c, mid, 0)) @ Matrix.Rotation(a * math.pi / 2 + .3, 4, "Z"))
        else:  # grating
            box((c, mid, top - 14), (inner, wide - 14, 6), "rubber", 0)
            bars = int((wide - 20) / 11)
            for b in range(bars):
                box((c, mid - (wide - 20) / 2 + (b + .5) * (wide - 20) / bars, top - 9), (inner, 3, 8), "grey", 0)
            for d in (-1, 0, 1):
                box((c + d * inner * .46, mid, top - 7), (4, wide - 14, 9), "steel", 0)


def side_port(shell, mid, wide):
    """The reject port, on the floor in the middle of the +X side: the ribs beside it are its frame."""
    before = meshes()
    port(0, 0, True, True, shell.back)
    for obj in turned(meshes() - before, Matrix.Translation((shell.w - SIDE, mid, 0)) @ Matrix.Rotation(math.pi / 2, 4, "Z")):
        obj["reject"] = True
    box((shell.w - 20, mid, 298), (24, wide, 12), "steel", 2)
    if wide > 240:  # no ribs beside it: jambs
        for d in (-1, 1):
            box((shell.w - 17, mid + d * (wide / 2 - 8), 190), (22, 15, 212), "steel", 2)
    low, high = 345, shell.top - SHOULDER - 5
    if high - low > 60:  # armour over it, where a taller size has a wall left
        for z0, z1 in ((low, (low + high) / 2 - 3), ((low + high) / 2 + 3, high)):
            box((shell.w - 16, mid, (z0 + z1) / 2), (20, wide - 8, z1 - z0), "primary", 3)
            stick("panel", "double", (shell.w - 6, mid, (z0 + z1) / 2), (1, 0, 0), (wide - 34, min(z1 - z0 - 28, (wide - 34) * .55)))
            if z0 > low:
                stick("decal", "ficsit", (shell.w - 5.7, mid, (z0 + z1) / 2), (1, 0, 0), (112, 30))
            for d in (-1, 1):
                for z in (z0 + 9, z1 - 9):
                    bolt((shell.w - 6, mid + d * (wide / 2 - 12), z), (1, 0, 0), 2.6)


def port(x, floor, out, bare=False, back=300):
    """A belt opening in the -Y wall: a tunnel in an armoured collar, a roller bed, and its light with arrows above.
    bare: without what stands round the mouth."""
    z = floor + 182
    if not bare:
        prism(cut(x, z, 262, 246, 44), -424, -396, "primary", 1, 4, cut(x, z, 232, 224, 38))
    prism(cut(x, z, 236, 228, 40), -470, -390, "steel", 1, 4, cut(x, z, 200, 196, 28))
    prism(cut(x, z, 224, 218, 35), -480, -466, "secondary", 1, 3, cut(x, z, 199, 195, 28))
    prism(cut(x, z, 204, 200, 29), -466, -back, "rubber", 1, 0, cut(x, z, 196, 192, 27))
    prism(cut(x, z, 200, 196, 28), -back - 4, -back, "rubber", 1, 0)
    for s in (-1, 1):  # hazard tape down both sides of the mouth
        stick("decal", "hazard", (x + s * 105.8, -480, z), (0, -1, 0), (134, 10), (s, 0, 0))
    # Hoops inside the tunnel, the second lit. The game's black fade hangs at y -430 and hides all behind it.
    prism(cut(x, z, 200, 196, 28), -446, -439, "steel", 1, 0, cut(x, z, 188, 184, 25))
    prism(cut(x, z, 200, 196, 28), -438, -431, "glow", 1, 0, cut(x, z, 181, 177, 23))
    for side in (-1, 1):
        box((x + side * 94, -242 - back / 2, floor + 100), (8, 456 - back, 16), "steel", 1.5)  # the bed's rails
        if bare:
            continue
        for h in (-1, 1):
            bolt((x + side * 118.5, -434, z + h * 62), (side, 0, 0), 4)
            bolt((x + side * 98, -424, z + h * 98), (0, -1, 0), 4.4)
        # A guard bar on two feet at each lower side of the mouth.
        rod((x + side * 122, -474, floor + 92), (x + side * 122, -474, floor + 190), 4.5, "amber")
        for h in (92, 190):
            rod((x + side * 122, -474, floor + h), (x + side * 122, -420, floor + h), 4.5, "amber")
    for i in range(6 if back < 330 else 5):
        rod((x - 90, -466 + i * 26, floor + 100), (x + 90, -466 + i * 26, floor + 100), 6.5, "chrome", 8)
    # The light, in a hooded housing on the collar's top edge.
    prism([(-428, floor + 300), (-472, floor + 300), (-477, floor + 304), (-477, floor + 323), (-460, floor + 334), (-428, floor + 334)],
          x - 96, x + 96, "steel", 0, 2)
    box((x, -478, floor + 313), (120, 4, 8), "glow", 1.2)
    for side in (-1, 1):  # arrows: down into the box for an input, up and out of it for an output
        cx, t = x + side * 78, 1 if out else -1
        prism([(cx - 11, floor + 313 - t * 6), (cx + 11, floor + 313 - t * 6), (cx, floor + 313 + t * 8)], -481, -476, "glow", 1, 0)


def end(shell, ports, out):
    """The -Y end: a heavy frame, a recessed wall, and round each port its panels, piston and conduit."""
    before = meshes()
    prism(shell.outline(5), -440, -440 + RIM, "steel", 1, 5, shell.outline(34))
    for edge in (1, 2, 3, 5, 6, 7):
        shell.skin(edge, 7, -7, -432, -440 + RIM - 6, "primary" if edge in (2, 6) else "secondary", 0, 12, 2)
    for a, b in ((LOW + FOOT + 70, shell.top - SHOULDER - 70),) if shell.top < 500 else ((150, 330), (450, 640)):
        for s in (-1, 1):  # painted wear plates on the frame's face
            box((s * (shell.w - 19.5), -440, (a + b) / 2), (17, 6, b - a), "primary", 2)
    span = shell.w - SHOULDER - 20
    box((0, -440, shell.top - 19.5), (span * 1.5, 6, 17), "primary", 2)
    stick("decal", "ficsit dark", (0, -443, shell.top - 19.5), (0, -1, 0), (52, 13.9))
    box((0, -440, LOW + 19.5), (span * 1.5, 6, 15), "steel", 2)
    stick("decal", "hazard", (0, -443, LOW + 19.5), (0, -1, 0), (span * 1.5 - 5, 12))
    prism(shell.outline(30), -402, -394, "secondary", 1, 0, shell.outline(31)) # closes the seam behind the frame
    w, hi = shell.w - 34, shell.top - 34
    holes = {round(x) for x, _ in ports}
    for i, (px, pz) in enumerate(shell.outline(17)):  # bolts round the frame
        qx, qz = shell.outline(17)[(i + 1) % 8]
        if i % 2 == 0:
            continue  # the straight edges carry plates
        n = 2
        for k in range(n):
            t = (k + .5) / n
            bolt((px + (qx - px) * t, -440, pz + (qz - pz) * t), (0, -1, 0), 4.5)
    for x, floor in ports:
        cell0, cell1 = (max(-w, x - 209), min(w, x + 209)) if x == 0 else (-6 if x > 0 else -w, 6 if x < 0 else w)  # paired: from the post to the frame
        roof_z = min(hi, floor + 386 - 34)
        # The wall behind, in four pieces so the tunnel stays open.
        z = floor + 182
        for a, b, lo, up in ((cell0 - 6, x - 100, LOW + 30 if floor == 0 else floor - 30, roof_z), (x + 100, cell1 + 6, LOW + 30 if floor == 0 else floor - 30, roof_z)):
            corner = [(a, lo), (b, lo), (b, up), (a, up)]
            if up > shell.top - SHOULDER - 20 and abs(a) > w - 8:
                corner = [(a, lo), (b, lo), (b, up), (a + 66, up), (a, up - 66)]
            elif up > shell.top - SHOULDER - 20 and abs(b) > w - 8:
                corner = [(a, lo), (b, lo), (b, up - 66), (b - 66, up), (a, up)]
            prism(corner, -400, -388, "secondary", 1, 0)
        box((x, -394, floor + 316), (210, 12, 74), "secondary", 0)
        box((x, -394, floor + (48 if floor else 66)), (210, 12, 76 if floor else 40), "secondary", 0)
        port(x, floor, out, False, shell.back)
        for s in (-1, 1) if x == 0 else (1 if x > 0 else -1,):  # paired: outside only, the post fills the middle
            a, b = sorted((x + s * 139, x + s * (205 if x == 0 else 252)))
            c = (a + b) / 2
            box((c, -404, floor + 262), (b - a, 14, 74), "primary", 3)
            for i in range(4):
                box((c, -411.5, floor + 240 + i * 14), (b - a - 22, 3, 6), "rubber", 0)
            box((c, -404, floor + 102), (b - a, 14, 34), "primary", 3)
            stick("decal", "arrow", (c, -411, floor + 102), (0, -1, 0), (28, 24), (0, 0, 1) if s * (1 if out else -1) < 0 else (0, 0, -1))  # into the port, or out of it
            # A locking piston between them.
            lathe(c, -412, [(0, floor + 124), (15, floor + 124), (17, floor + 130), (17, floor + 176), (13, floor + 182), (0, floor + 182)], "secondary", 18)
            lathe(c, -412, [(0, floor + 180), (7.5, floor + 180), (7.5, floor + 214), (0, floor + 214)], "chrome", 14)
            box((c, -410, floor + 216), (34, 22, 12), "steel", 2)
            for d in (-1, 1):
                rod((c + d * 24, -408, floor + 118), (c + d * 24, -408, floor + 226), 3, "rubber", 8)
                bolt((c + d * 24, -411, floor + 102), (0, -1, 0), 3)
                bolt((c + d * 25, -411, floor + 292), (0, -1, 0), 2.6)
    if len(holes) > 1:  # a post between columns, a beam between rows
        prism([(-58, -388), (-58, -412), (-46, -426), (46, -426), (58, -412), (58, -388)], LOW + 30, hi, "steel", 2, 3)
        box((0, -426, (LOW + hi) / 2), (62, 6, hi - LOW - 120), "primary", 2)
        for z in range(110, int(hi) - 20, 90):
            for d in (-1, 1):
                bolt((d * 39, -426, z), (0, -1, 0), 3)
    if shell.top > 500 and shell.w > 300 and ports == ONE:
        blank(shell, out)
    if any(f for _, f in ports) or ports == ONE and shell.top > 500:
        prism([(-388, 350), (-414, 350), (-428, 364), (-428, 404), (-414, 418), (-388, 418)], -w, w, "steel", 0, 3)
        for s in (-1, 1):
            box((s * w * .53, -428, 384), (w * .8, 6, 26), "primary", 2)
            for i in range(6):
                bolt((s * (w * .16 + i * w * .148), -431, 384), (0, -1, 0), 3)
    turned(meshes() - before, Matrix.Rotation(math.pi if out else 0, 4, "Z") @ Matrix.Translation((0, 440 - shell.depth, 0)))


def blank(shell, out):
    """The rest of a wide, tall end that has one port: armour beside it, and above it a sign of what the container does.
    Four arrows leaving one line on the Splitter's input, four joining into one on the Collector's output."""
    w, hi, lo = shell.w - 34, shell.top - 34, LOW + 30
    for s in (-1, 1):
        prism([(s * 200, lo), (s * w, lo), (s * w, hi - 66), (s * (w - 66), hi), (s * 200, hi)], -400, -388, "secondary", 1, 0)
        prism([(s * 207, -388), (s * 207, -410), (s * 214, -420), (s * 232, -420), (s * 239, -410), (s * 239, -388)], lo, hi, "steel", 2, 2)
        for z in range(110, int(hi) - 20, 90):
            bolt((s * 223, -420, z), (0, -1, 0), 3)
        c, wide = s * 347, 202
        # Below: a ribbed plate between two louvred ones.
        box((c, -405, 210), (wide, 16, 150), "primary", 3)
        stick("panel", "double", (c, -413, 210), (0, -1, 0), (wide - 16, 126))
        for z in (105, 312):
            box((c, -405, z), (wide, 16, 46), "primary", 3)
            for i in range(3):
                box((c, -413.5, z - 12 + i * 12), (wide - 40, 3, 5), "rubber", 0)
        # Above: a hatch with hinges and a wheel, and a vent over it.
        prism(cut(c, 524, wide, 180, 16), -412, -396, "primary", 1, 3)
        prism(cut(c, 524, wide - 34, 146, 12), -419, -410, "primary", 1, 2.5)
        stick("decal", "crush", (c + s * 52, -419, 484), (0, -1, 0), (46, 43))
        stick("decal", "ficsit", (c - s * 24, -419, 470), (0, -1, 0), (62, 16.6))
        for h in (-1, 1):
            box((c + s * (wide / 2 - 8), -417, 524 + h * 52), (22, 14, 26), "steel", 2)
            for d in (-1, 1):
                bolt((c + d * (wide / 2 - 10) * (1 if d == -s else .78), -412, 524 + h * 80), (0, -1, 0), 3)
        wheel = [lathe(0, 0, [(0, 0), (12, 0), (9, 16), (0, 16)], "chrome", 16), ring(0, 0, 29, 35, 11, 17, "chrome", 28, 2)]
        for a in range(4):
            wheel.append(turned([box((17, 0, 14), (32, 4.5, 4), "chrome", 1)], Matrix.Rotation(a * math.pi / 2 + .4, 4, "Z"))[0])
        turned(wheel, Matrix.Translation((c - s * 18, -418, 524)) @ Matrix.Rotation(math.pi / 2, 4, "X"))
        x0, x1 = s * 250, s * (w - 14)
        prism([(x0, 632), (x1, 632), (x1, hi - 78), (x1 - s * 60, hi - 18), (x0, hi - 18)], -412, -396, "primary", 1, 3)
        for i in range(5):
            box((s * 338, -413.5, 650 + i * 14), (146, 4, 6), "rubber", 0)
    box((0, -394, (350 + hi) / 2), (420, 12, hi - 350), "secondary", 0)
    prism(cut(0, 583, 396, 316, 30), -424, -396, "steel", 1, 4, cut(0, 583, 352, 272, 20))
    for x in (-1, 1):
        for z in (-1, 1):
            bolt((x * 187, -424, 583 + z * 95), (0, -1, 0), 4)
            bolt((x * 120, -424, 583 + z * 147), (0, -1, 0), 4)
    front = -413  # white, so it stands out from both paints
    box((0, front, 584), (276, 16.5, 17), "decal", 2)
    head = lambda x, z, d, k: prism([(x - k, z), (x + k, z), (x, z + d * k * 1.35)], front - 9.5, front + 7, "decal", 1, 2)
    if out:  # joined, and down to the port
        box((0, front, 540), (24, 14, 76), "decal", 2)
        head(0, 506, -1, 32)
    else:
        box((0, front, 520), (24, 14, 116), "decal", 2)
    for x in (-129, -43, 43, 129):
        box((x, front, 622 if not out else 648), (17, 14, 78), "decal", 2)
        head(x, 656 if not out else 626, -1 if out else 1, 25)


def arc(r0, r1, a0, a1, z0, z1, cell, bevel=2.0, lean=0.0, steps=3):
    """A curved plate from radius r0 to r1 and angle a0 to a1 (degrees). lean: how much smaller its radii are at the top."""
    bm = bmesh.new()
    rows = [[bm.verts.new((r * math.cos(a), r * math.sin(a), z)) for r, z in ((r0, z0), (r1, z0), (r1 - lean, z1), (r0 - lean, z1))]
            for a in (math.radians(a0 + (a1 - a0) * i / steps) for i in range(steps + 1))]
    for a, b in zip(rows, rows[1:]):
        for i in range(4):
            bm.faces.new((a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]))
    bm.faces.new(rows[0])
    bm.faces.new(rows[-1])
    return add(bm, cell, bevel=bevel)


def tank(base):
    """The Silo's round tank on its square base: four gauges on the diagonals, an elevator up each end, a ladder, and the overflow's pipe."""
    r, top = TANK, SILO
    floors = (430, 748, 1066, 1384)  # its hoops

    def at(angle, build):
        before = meshes()
        build()
        turned(meshes() - before, Matrix.Rotation(math.radians(angle), 4, "Z"))

    lathe(0, 0, [(0, base - 14), (r - 18, base - 14), (r - 18, floors[-1] + 6), (0, floors[-1] + 6)], "rubber", 48)
    lathe(0, 0, [(r - 40, base - 12), (r + 16, base - 12), (r + 16, base + 12), (r + 4, base + 30), (r - 40, base + 30)], "steel", 48)
    for i in range(32):
        a = (i + .5) * math.tau / 32
        bolt(((r + 9) * math.cos(a), (r + 9) * math.sin(a), base + 21), (math.cos(a), math.sin(a), .8), 4)
    for quarter in range(4):
        a0, a1 = 45 + quarter * 90 + 5.4, 135 + quarter * 90 - 5.4  # between two gauges
        for z in floors:
            arc(r - 30, r + 3, a0, a1, z - 13, z + 13, "steel", 2.5, steps=10)
            arc(r - 10, r + 8, a0, a1, z - 6, z + 6, "secondary", 1.5, steps=10)
            for i in range(6):
                a = math.radians(a0 + (a1 - a0) * (i + .5) / 6)
                for d in (-9.5, 9.5):
                    bolt(((r + 3) * math.cos(a), (r + 3) * math.sin(a), z + d), (math.cos(a), math.sin(a), 0), 2.2)
        for half, (b0, b1) in enumerate(((a0, a0 + 27.6), (a1 - 27.6, a1))):  # plates each side of what stands in the middle
            for tier, (z0, z1) in enumerate(zip(floors, floors[1:])):
                z0, z1 = z0 + 17, z1 - 17
                for k in range(2):
                    c0, c1 = b0 + 13.8 * k + .4, b0 + 13.8 * (k + 1) - .4
                    arc(r - 24, r, c0, c1, z0, z1, "primary", 2.5)
                    look = (tier + k + half + quarter) % 3
                    middle = math.radians((c0 + c1) / 2)
                    face = lambda out, z: (out * math.cos(middle), out * math.sin(middle), z)
                    if look == 0:  # louvres in a dark recess
                        arc(r - 2, r + 1.5, c0 + 2, c1 - 2, z1 - 96, z1 - 20, "rubber", 0)
                        for i in range(5):
                            arc(r - 2, r + 6, c0 + 2.4, c1 - 2.4, z1 - 88 + i * 14, z1 - 82 + i * 14, "steel", 0)
                        arc(r - 2, r + 4, c0 + 2, c1 - 2, z0 + 20, z0 + 140, "primary", 1.5)
                        stick("decal", ("exclaim", "crush", "electric")[tier], face(r + 4, z0 + 80), face(1, 0), (50, 46))
                    elif look == 1:  # a pressed hatch
                        stick("panel", "hatch", face(r, z1 - 112), face(1, 0), (82, 180), round_z=r)
                        stick("decal", "ficsit", face(r, z0 + 40), face(1, 0), (68, 18), round_z=r)
                    else:  # a framed panel
                        arc(r - 2, r + 4, c0 + 1.8, c1 - 1.8, z0 + 18, z1 - 18, "primary", 2)
                        arc(r - 2, r + 6.5, c0 + 3.4, c1 - 3.4, z0 + 120, z1 - 44, "primary", 2)
                        stick("panel", "slats", face(r + 6.5, z1 - 72), face(1, 0), (38, 38))
                        arc(r - 2, r + 7, c0 + 3.4, c1 - 3.4, z0 + 44, z0 + 78, "secondary", 1.5)
                    for a in (c0 + 1.1, c1 - 1.1):
                        for z in (z0 + 9, z1 - 9):
                            bolt((r * math.cos(math.radians(a)), r * math.sin(math.radians(a)), z), (math.cos(math.radians(a)), math.sin(math.radians(a)), 0), 2.2)
    for angle in (0, 180):  # dark ribbed plates behind the pipe and the ladder
        for z0, z1 in zip(floors, floors[1:]):
            arc(r - 24, r - 3, angle - 11.4, angle + 11.4, z0 + 17, z1 - 17, "secondary", 2.5, steps=6)
            for i in (-9.6, -6.2, 4.2, 7.6):
                arc(r - 5, r + 2, angle + i, angle + i + 2, z0 + 34, z1 - 34, "steel", 2, steps=1)
    for angle in (45, 135, 225, 315):
        at(angle, lambda: gauge(Shell(2 * (r + 16), top), 1, 0, 36, SILO_GAUGE - 18, floors[-1] - 16, SILO_GAUGE))
        at(angle, lambda: box((r - 16, 0, (floors[0] + floors[-1]) / 2), (22, 74, floors[-1] - floors[0] + 26), "steel", 1))

    # The roof: plates between ribs up to a neck, and the hatch that something stacked on it stands on.
    eave, neck, z0, z1 = r - 6, 165, floors[-1] + 10, 1518
    lathe(0, 0, [(0, z0 - 6), (eave - 14, z0 - 6), (neck - 14, z1 - 6), (0, z1 - 6)], "rubber", 48)
    for i in range(12):
        a = i * 30 + 15
        for u0, u1, cell, out in ((.03, .5, "primary", 0), (.54, .97, "primary", 0), (.62, .88, "secondary", 4)):
            narrow = 5 if out else 0
            (ra, rb), za, zb = [eave + (neck - eave) * u for u in (u0, u1)], z0 + (z1 - z0) * u0, z0 + (z1 - z0) * u1
            arc(ra - 14, ra + out, a - 13.3 + narrow, a + 13.3 - narrow, za + out * .5, zb + out * .5, cell, 2, ra - rb)
        at(i * 30, lambda: rod((eave + 2, 0, z0 + 3), (neck, 0, z1 + 3), 7, "steel", 8))
    lathe(0, 0, [(0, z1 - 14), (neck + 6, z1 - 14), (neck + 6, z1 + 8), (neck - 6, z1 + 20), (neck - 22, z1 + 24), (neck - 22, top - 18), (neck - 8, top - 14), (neck - 8, top - 4), (neck - 14, top), (0, top)], "steel", 48)
    lathe(0, 0, [(0, top - 1), (112, top - 1), (108, top + 5), (0, top + 5)], "primary", 48)
    for i in range(16):
        a = i * math.tau / 16
        bolt((132 * math.cos(a), 132 * math.sin(a), top), (0, 0, 1), 4)
    lathe(0, 0, [(0, top + 4), (12, top + 4), (9, top + 20), (0, top + 20)], "chrome", 20)
    ring(0, 0, 46, 53, top + 13, top + 20, "chrome", 40, 2)
    for a in range(4):
        turned([box((26, 0, top + 16.5), (46, 6, 5), "chrome", 1)], Matrix.Rotation(a * math.pi / 2 + .3, 4, "Z"))
    # A hand rail round the eave.
    for h, thick in ((92, 4), (50, 2.5)):
        ring(0, 0, eave - 6 - thick, eave - 6 + thick, z0 + h - thick, z0 + h + thick, "amber" if h > 60 else "chrome", 64, thick * .8)
    for i in range(16):
        a = (i + .5) * math.tau / 16
        x, y = (eave - 6) * math.cos(a), (eave - 6) * math.sin(a)
        rod((x, y, z0 - 4), (x, y, z0 + 92), 3, "chrome", 8)

    def elevator():
        z = (base + 1400) / 2
        box((r + 22, 0, z), (76, 150, 1400 - base), "secondary", 3)
        for s in (-1, 1):
            box((r + 54, s * 70, z), (16, 18, 1400 - base), "steel", 3)
            rod((r + 28, s * 82, base + 8), (r + 28, s * 82, 1392), 5, "chrome", 8)
        for low, high in zip(floors, floors[1:]):
            box((r + 58, 0, (low + high) / 2), (9, 112, high - low - 42), "primary", 3)
            box((r + 63, 0, high - 78), (4, 78, 66), "rubber", 0)
            for i in range(5):
                box((r + 64.5, 0, high - 104 + i * 13), (6, 80, 4), "steel", .6)
            box((r + 63, 0, low + 104), (6, 78, 120), "primary", 2)
            stick("decal", "crush", (r + 66, 0, low + 112), (1, 0, 0), (54, 50))
        for z in floors:
            box((r + 54, 0, z), (22, 160, 24), "steel", 3)
            for s in (-1, 1):
                bolt((r + 65, s * 66, z), (1, 0, 0), 4)
        # Its head, over the eave and into the roof.
        prism([(r - 170, 1420), (r + 66, 1392), (r + 66, 1440), (r + 40, 1470), (r - 170, 1536)], -80, 80, "secondary", 1, 4)
        prism([(r - 158, 1534), (r + 36, 1473), (r + 36, 1480), (r - 158, 1541)], -64, 64, "primary", 1, 2)
        box((r + 67, 0, 1416), (6, 118, 26), "steel", 2)
        stick("decal", "hazard", (r + 70, 0, 1416), (1, 0, 0), (113, 22))
    for angle in (90, 270):
        at(angle, elevator)

    def ladder():
        for s in (-1, 1):
            rod((r + 40, s * 24, base + 2), (r + 40, s * 24, 1484), 3.5, "amber", 8)
            rod((r + 40, s * 24, 1484), (r - 24, s * 24, 1484), 3.5, "amber", 8)
        for i in range(34):
            rod((r + 40, -24, base + 26 + i * 30), (r + 40, 24, base + 26 + i * 30), 2, "chrome", 6)
        for z in floors:
            for s in (-1, 1):
                rod((r - 4, s * 24, z), (r + 40, s * 24, z), 3, "steel", 8)
        for i in range(8):  # the cage
            z = 640 + i * 105
            hoop = [(r + 40 + 42 * math.sin(a), 38 * math.cos(a), z) for a in (k * math.pi / 6 for k in range(7))]
            for a, b in zip(hoop, hoop[1:]):
                rod(a, b, 2.4, "steel", 6)
        for a in (math.pi / 6, math.pi / 2, math.pi * 5 / 6):
            x, y = r + 40 + 42 * math.sin(a), 38 * math.cos(a)
            rod((x, y, 640), (x, y, 640 + 7 * 105), 2, "steel", 6)
    at(180, ladder)

    def overflow():  # from the tank down to the side port
        lathe(r + 34, 0, [(0, base - 8), (42, base - 8), (42, 1330), (0, 1330)], "secondary", 24)
        for z in (base + 6, *(v for v in floors[1:3]), 1240):
            lathe(r + 34, 0, [(0, z - 11), (52, z - 11), (52, z + 11), (0, z + 11)], "steel", 24)
            box((r + 4, 0, z), (40, 60, 20), "steel", 2)
        for z in (590, 908):
            lathe(r + 34, 0, [(0, z - 46), (45, z - 46), (45, z + 46), (0, z + 46)], "primary", 24)
        rod((r + 34, 0, 1322), (r - 90, 0, 1452), 42, "secondary", 24)
        turned([lathe(0, 0, [(0, -9), (52, -9), (52, 9), (0, 9)], "steel", 24)], Matrix.Translation((r + 14, 0, 1343)) @ Vector((-124, 0, 130)).to_track_quat("Z", "Y").to_matrix().to_4x4())
    at(0, overflow)


def skids(shell, depth):
    """Two or three runners with forklift pockets, on feet."""
    lanes = [-shell.w + 95, shell.w - 95] + ([0] if shell.w > 300 else [])
    for x in lanes:
        box((x, 0, 28), (52, depth * 2 - 50, 26), "steel", 3)
        box((x, 0, 40), (72, depth * 2 - 30, 8), "secondary", 2)
        for y in (-depth + 60, -depth / 3, depth / 3, depth - 60) if depth > 300 else (-depth + 60, depth - 60):
            box((x, y, 8), (80, 70, 16), "rubber", 3)
            box((x, y, 18), (68, 58, 8), "steel", 2)
        for s in (-1, 1):
            for y in (-depth * .62, 0, depth * .62):
                box((x + s * 26, y, 28), (3, 90, 15), "rubber", 0)
    for y in (-depth + 40, -depth / 3, depth / 3, depth - 40) if depth > 300 else (-depth + 40, depth - 40):
        box((0, y, 34), (shell.w * 2 - 120, 34, 16), "steel", 2)


def rails(shell, ribs):
    """Hand rails along the roof's edges, held at each rib."""
    for s in (-1, 1):
        x = s * (shell.w - SHOULDER + 6)
        rod((x, ribs[0], shell.top + 5), (x, ribs[-1], shell.top + 5), 4, "chrome", 10)
        for y in ribs:
            box((x, y, shell.top), (12, 16, 14), "steel", 2)
        rod((x - s * 16, ribs[0], shell.top - 1), (x - s * 16, ribs[-1], shell.top - 1), 2.5, "rubber", 8)


RING = (474, 434, 1600)  # half its width and depth, and the height that something stacked stands at
ARMS = [(sx * x, sy * y) for sx in (-1, 1) for sy in (-1, 1) for x, y in ((430, 205), (205, 392))]  # where they meet the ring


def arm_angle(x, y):
    """Round the tank: 21 degrees each side of the gauges, which are on the diagonals."""
    a = 45 + (21 if abs(x) < abs(y) else -21)
    return math.degrees(math.atan2(math.copysign(math.sin(math.radians(a)), y), math.copysign(math.cos(math.radians(a)), x)))


def beam(a, b, wide, deep, cell="secondary", bevel=3):
    a, b = Vector(a), Vector(b)
    turned([box((0, 0, (b - a).length / 2), (deep, wide, (b - a).length), cell, bevel)], Matrix.Translation(a) @ (b - a).to_track_quat("Z", "Y").to_matrix().to_4x4())


def silo_ring():
    """What a Silo wears under something stacked on it: a square ring as wide as its base, on eight arms from the tank's wall."""
    w, d, top = RING
    low = top - 80

    def outline(w, d, cut):
        return [(-w + cut, -d), (w - cut, -d), (w, -d + cut), (w, d - cut), (w - cut, d), (-w + cut, d), (-w, d - cut), (-w, -d + cut)]

    def round_tank(r, a, z):
        return Vector((r * math.cos(math.radians(a)), r * math.sin(math.radians(a)), z))

    prism(outline(w - 8, d - 8, 100), low + 8, top - 10, "secondary", 2, 3, outline(w - 104, d - 104, 60))
    for z0, z1 in ((low, low + 14), (top - 22, top - 8)):
        prism(outline(w, d, 104), z0, z1, "steel", 2, 2.5, outline(w - 30, d - 30, 92))
    z, high = (low + top - 8) / 2, top - low - 44
    for s in (-1, 1):
        for c in (-1, 1):
            box((s * (w - 6), c * 192, z), (10, 210, high), "primary", 2.5)
            box((c * 212, s * (d - 6), z), (210, 10, high), "primary", 2.5)
            for off in (-92, 92):
                bolt((s * (w - 1), c * 192 + off, z), (s, 0, 0), 4)
                bolt((c * 212 + off, s * (d - 1), z), (0, s, 0), 4)
        stick("decal", "hazard", (s * (w - 7), 0, z), (s, 0, 0), (150, high - 4))
        stick("decal", "hazard", (0, s * (d - 7), z), (0, s, 0), (190, high - 4))
        # Spokes to the hatch, for something narrower.
        beam((s * (w - 90), 0, top - 40), (s * 140, 0, top - 40), 70, 44)
        beam((0, s * (d - 90), top - 40), (0, s * 140, top - 40), 70, 44)
        box((0, s * 200, top - 9), (96, 150, 10), "steel", 2)
    ring(0, 0, 140, 172, top - 64, top - 12, "steel", 48, 3)
    for x in (-400, 400):  # pads under the feet of what stands on it
        for y in (-380, -147, 147, 380):
            box((x, y, top - 5), (96, 84, 10), "rubber", 2)
    for x, y in ARMS:
        a, head = arm_angle(x, y), Vector((x, y, low + 4))
        foot = round_tank(404, a, 1120)
        beam(foot, head, 44, 40, "secondary", 4)
        beam(foot.lerp(head, .3), foot.lerp(head, .72), 50, 46, "primary", 3)
        beam(round_tank(385, a, 1500), head - Vector((0, 0, 4)), 40, 30, "steel", 3)
        turned([box((8, 0, 1120), (34, 74, 110), "steel", 4)], Matrix.Rotation(math.radians(a), 4, "Z") @ Matrix.Translation((400, 0, 0)))
        for z in (1080, 1160):
            for t in (-3.7, 3.7):
                bolt(round_tank(425, a + t, z), round_tank(1, a, 0), 5)


def silo_ring_boxes():
    w, d, top = RING
    z, high = top - 45, 76
    out = [((s * (w - 52), 0, z), (104, 2 * d - 200, high), 0, 0) for s in (-1, 1)] + [((0, s * (d - 52), z), (2 * w - 200, 104, high), 0, 0) for s in (-1, 1)]
    out += [((sx * (w - 77), sy * (d - 77), z), (110, 110, high), 0, 45) for sx in (-1, 1) for sy in (-1, 1)]
    out += [((0, 0, top - 40), (2 * w - 180, 70, 70), 0, 0), ((0, 0, top - 40), (96, 2 * d - 180, 70), 0, 0)]
    for x, y in ARMS:
        a = math.radians(arm_angle(x, y))
        foot, head = Vector((404 * math.cos(a), 404 * math.sin(a), 1120)), Vector((x, y, top - 76))
        way = head - foot
        flat = math.hypot(way.x, way.y)
        out.append(((*((foot + head) / 2),), (46, 50, way.length), math.degrees(math.atan2(flat, way.z)), math.degrees(math.atan2(way.y, way.x))))
    return [(tuple(round(v, 1) for v in c), tuple(round(v, 1) for v in s), round(t, 2), round(y, 2)) for c, s, t, y in out]


def model(name):
    """Builds one size at the origin and returns its objects."""
    width, top, depth, bays, ins, outs = SIZES[name]
    before = meshes()
    shell = Shell(width, top, depth, name == "Silo")
    inner = depth - RIM
    # The dark inside, as far as the ends' tunnels; in the middle the side port's tunnel comes in from +X.
    deep, side = depth - 440 + shell.back - 10, shell.w - SIDE + shell.back
    if deep > 106:
        prism(shell.outline(24), -deep, -106, "rubber", 1, 0)
        prism(shell.outline(24), 106, deep, "rubber", 1, 0)
    else:  # the Half: round the tunnels too
        for s in (-1, 1):
            a, b = sorted((s * deep, s * inner))
            prism([(x if x < 0 else -106, z) for x, z in shell.outline(24)], a, b, "rubber", 1, 0)
            prism([(x, max(z, 290)) for x, z in shell.outline(25)[2:7]], a, b, "rubber", 1, 0)  # 1 inside the other, or their tops flicker
    middle = min(deep, 106)
    prism([(min(x, side - 1), z) for x, z in shell.outline(24)], -middle, middle, "rubber", 1, 0)
    edges = [-inner + i * 2 * inner / bays for i in range(bays + 1)]
    for y in edges[1:-1]:
        band(shell, y, 24)
    for i in range(bays):
        bay(shell, edges[i] + (24 if i else 0), edges[i + 1] - (24 if i < bays - 1 else 0), i, i == bays // 2)
    end(shell, ins, False)
    end(shell, outs, True)
    skids(shell, depth)
    if shell.silo:
        tank(top)
    else:
        rails(shell, [-depth + 30, *edges[1:-1], depth - 30])
    return meshes() - before


def glows(obj):
    return obj.data.materials[0].name == "glow"


def boxes(shell, inputs, outputs):
    """Collision in Unreal's axes: centre, size, turn about Y and about Z. The shell with its shoulders cut off, the collars round the
    ports, and the Silo's tank. Within a few cm of what shows, or what is built on it (a monitor) floats or sinks in."""
    w, top, side, long = shell.w, shell.top, shell.top - SHOULDER, shell.depth * 2
    out = [((0, 0, (LOW + side) / 2), (w * 2, long, side - LOW), 0, 0), ((0, 0, top / 2), (w * 2 - SHOULDER * 2, long, top), 0, 0)]
    # A slab 20 thick just under each shoulder's face.
    for s in (-1, 1):
        out.append(((s * (w - SHOULDER / 2 - 7.07), 0, top - SHOULDER / 2 - 7.07), (SHOULDER * math.sqrt(2), long, 20), s * 45, 0))
    for side, ports in ((-1, inputs), (1, outputs)):
        out += [((x, side * (shell.depth + 38) / 2, z + 195), (196, shell.depth + 38, 270), 0, 0) for x, z in ports]
        out += [((x, side * (shell.depth + 38) / 2, z + 182), (240, shell.depth + 38, 160), 0, 0) for x, z in ports]
    if shell.silo:  # crossed boxes make each drum: the tank (16 sides), two steps of its roof, the hatch (8)
        out += [((0, 0, (top + 1390) / 2), ((TANK + 4) * 2, (TANK + 4) * 2 * math.tan(math.pi / 16), 1390 - top), 0, i * 22.5) for i in range(8)]
        # What stands on the tank: an elevator up each end, the overflow's pipe and the ladder.
        out += [((0, 0, (top + 1440) / 2), (160, 926, 1440 - top), 0, 0), ((237, 0, (top + 1420) / 2), (474, 90, 1420 - top), 0, 0), ((-241.5, 0, 1022), (483, 90, 796), 0, 0)]
        for radius, low, high in ((310, 1390, 1440), (210, 1440, 1500), (157, 1500, SILO)):
            out += [((0, 0, (low + high) / 2), (radius * 2, radius * 2 * math.tan(math.pi / 8), high - low), 0, yaw) for yaw in (0, 45, 90, 135)]
    return out


def write(name, objects, table, **more):
    """One mesh, mirrored for Unreal, and its row in models.json (bounds in Unreal's axes)."""
    settle(objects)
    for obj in objects:
        obj.data.transform(Matrix.Diagonal((1, -1, 1, 1)))
        obj.data.flip_normals()
    low, high = export(ROOT / "assets" / ("SM_Hyperstorage%s.obj" % name), objects)
    triangles = sum(len(p.vertices) - 2 for o in objects for p in o.data.polygons)
    table[name] = {"triangles": triangles, "bounds": [[round(v, 1) for v in (low.x, -high.y, low.z)], [round(v, 1) for v in (high.x, -low.y, high.z)]], **more}


def clear():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)


# As Teleport Logistics' icons (its render-icons-blender.py): the game's own icon camera, measured from its meshes and icons, a corner
# 45 degrees round, 17 down, 22.3 degrees wide; and suns matched to its light: energy, size, colour, from (to the camera, its left, up).
ICON_WIDTH, ICON_FROM = math.radians(22.3), Vector((1, -1, math.sqrt(2) * math.tan(math.radians(17)))).normalized()
ICON_LIGHTS = ((14, .6, (.93, .96, 1), (.1, 1, 1.1)), (1.6, .8, (.85, .9, 1), (.6, -1, .6)), (3.5, .5, (.85, .92, 1), (-1, .3, .9)),
               (1.1, 1, (.85, .88, 1), (1, .2, .35)))


def icon(name, files):
    """Transparent, in the game's own textures (vanilla/), at each size in files."""
    import preview_scene
    parts = stacked(name[2:]) if name.startswith("On") else model(name)
    for used in {o.data.materials[0].name for o in parts}:
        preview_scene.material(used)
    # Unreal's axes are the mirror image of Blender's. That puts the outputs in front; the Splitter and Collector show their single port.
    for obj in parts:
        obj.data.transform(Matrix.Diagonal((1, -1, 1, 1)))
        obj.data.flip_normals()
    if name == "Splitter":
        turned(parts, Matrix.Rotation(math.pi, 4, "Z"))
    scene = bpy.context.scene
    camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    scene.collection.objects.link(camera)
    scene.camera, camera.data.angle, camera.data.clip_end = camera, ICON_WIDTH, 20000
    camera.rotation_euler = (-ICON_FROM).to_track_quat("-Z", "Y").to_euler()
    bpy.context.view_layer.update()
    turn, half = camera.matrix_world.to_quaternion(), math.tan(ICON_WIDTH / 2)
    points = [turn.inverted() @ (o.matrix_world @ v.co) for o in parts for v in o.data.vertices]
    # Back until the outline just fits the square, seen from its middle.
    reach = [[max(sign * p[i] + half * p.z for p in points) for sign in (1, -1)] for i in (0, 1)]
    z = max(map(sum, reach)) / (2 * half)

    def middle(i):
        low, high = min(p[i] for p in points), max(p[i] for p in points)
        for _ in range(40):
            at = (low + high) / 2
            edges = [(p[i] - at) / (z - p.z) for p in points]
            low, high = (at, high) if max(edges) + min(edges) > 0 else (low, at)
        return at
    camera.location = turn @ Vector((middle(0), middle(1), z))
    front = Vector((ICON_FROM.x, ICON_FROM.y, 0)).normalized()
    left = Vector((front.y, -front.x, 0))
    for energy, size, colour, at in ICON_LIGHTS:
        sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
        sun.data.energy, sun.data.angle, sun.data.color = energy, size, colour
        sun.rotation_euler = (front * at[0] + left * at[1] + Vector((0, 0, at[2]))).to_track_quat("Z", "Y").to_euler()
        scene.collection.objects.link(sun)
    scene.world = bpy.data.worlds.new("sky")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.10, .12, .19, 1)
    scene.render.film_transparent = True
    scene.render.engine = "CYCLES"  # EEVEE leaves purple specks when there is no graphics card
    scene.cycles.samples, scene.cycles.use_denoising, scene.cycles.max_bounces = 192, False, 4
    for size, file in files.items():
        scene.render.resolution_x = scene.render.resolution_y = size
        scene.render.filepath = str(ROOT / file)
        bpy.ops.render.render(write_still=True)


def stacked(name):
    """A container on a Silo, for a picture: the Silo wears its support frame (silo_ring)."""
    upper = turned(model(name), Matrix.Translation((0, 0, RING[2])))
    before = meshes()
    silo_ring()
    return upper | (meshes() - before) | model("Silo")


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    clear()
    if args[0] == "export":
        global FILL
        FILL = 1
        (ROOT / "assets").mkdir(exist_ok=True)
        old = json.loads((ROOT / "assets/models.json").read_text())["models"] if (ROOT / "assets/models.json").exists() else {}
        table = {name: row for name, row in old.items() if name.startswith(("Tank", "PortPipe"))}  # tanks.py's
        for name, (width, top, depth, _, *ports) in SIZES.items():
            clear()
            parts = model(name)
            write(name, [o for o in parts if not glows(o)], table, boxes=boxes(Shell(width, top, depth, name == "Silo"), *ports))
            low, high = table[name]["bounds"]
            assert high[0] <= width / 2 + 5 and high[1] <= depth + 60 and low[1] >= -depth - 60 and low[2] >= 0, "outside its footprint"
            bars = turned([o for o in parts if o.get("gauge")], Matrix.Translation((0, 0, -(SILO_GAUGE if name == "Silo" else GAUGE))))
            write(name + "Gauge", bars, table, boxes=[])
        clear()
        silo_ring()
        write("SiloRing", list(meshes()), table, boxes=silo_ring_boxes())
        for name, out in (("PortIn", False), ("PortOut", True)):
            clear()
            port(0, 0, out)
            lit = [o for o in meshes() if glows(o)]
            write(name, turned(lit, Matrix.Rotation(math.pi, 4, "Z")) if out else lit, table, boxes=[])
        (ROOT / "assets/models.json").write_text(json.dumps({"lights": LIGHTS, "models": table}, indent=1) + "\n")
        for light, colour in LIGHTS.items():
            for kind, rgba in (("BC", (*colour, 255)), ("Refl", (0, 128, 255, 255)), ("AOMasks", (255, 0, 0, 255)), ("N", (128, 128, 255, 255))):
                flat_texture(ROOT / "assets" / ("T_HyperstorageLight%s_%s.png" % (light, kind)), rgba)
    elif args[0] == "icons":
        (ROOT / "assets/icons").mkdir(parents=True, exist_ok=True)
        for name in args[1:] or SIZES:
            clear()
            icon(name, {size: "assets/icons/T_Hyperstorage%s_%d.png" % (name, size) for size in (512, 256)})  # the build menu's card and list
    elif args[0] == "renders":
        for name in args[1:] or SIZES:
            clear()
            icon(name, {1100: "docs/media/render-%s.png" % name.lower()})
    elif args[0] == "look":  # look <folder>: quick pictures of the port side
        import preview_scene
        views = [(1, -.5, .3), (-.6, -1, .35), (.6, 1, .5), (-1, .35, .6)]
        for name, _, view in (each.partition(":") for each in args[2:] or SIZES):
            clear()
            parts = model(name)
            for used in {o.data.materials[0].name for o in parts}:
                preview_scene.material(used)
            amber = bpy.data.materials["glow"].copy()
            amber.node_tree.nodes["Principled BSDF"].inputs["Emission Color"].default_value = (*linear(LIGHTS["Leftovers"]), 1)
            for obj in parts:
                if glows(obj) and obj.get("reject"):
                    obj.data.materials[0] = amber
            render_look(Path(args[1]) / (name + view), [views[int(view or 0)]], 900, parts, 2.1, 85, True)
    else:
        import preview_scene
        (preview_scene.family if args[0] == "family" else preview_scene.build)(model, SIZES)
        bpy.ops.wm.save_as_mainfile(filepath=str(Path(args[1]).resolve()))


if __name__ == "__main__":
    main()
