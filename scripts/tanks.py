"""Hyperstorage's fluid tanks, in the containers' style, from make-models.py's parts (docs/models.md):

    blender -b --factory-startup --python scripts/tanks.py -- export                 OBJs into assets/ and their rows in models.json
    blender -b --factory-startup --python scripts/tanks.py -- icons [name ...]       build menu icons into assets/icons/
    blender -b --factory-startup --python scripts/tanks.py -- <folder> <width> <samples> [name[:view] ...|family]   pictures

cm, base at z 0. Pipes join as the game's do: 1.75 m up, 1.5 m across, at the edge of the footprint.
Exports, for each tank: SM_HyperstorageTank<Name> (paint only), its Gauge (every fill bar at full, standing on z 0, which the mod
scales), its Band (what shows the fluid's colour all the time; the Fuel Silo has none), and one PortPipeIn and PortPipeOut (a port's
lights, for a port at 0, 0 that faces +X). The Multi Tank's Gauge and Band are its first tank's, and the mod turns them for the others.
"""
import importlib.util
import json
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("models", ROOT / "scripts/make-models.py")
mm = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mm)
import preview_scene  # noqa: E402
from parts import *  # noqa: E402,F403

meshes, turned, prism, cut, rod, stick, bolt, beam = mm.meshes, mm.turned, mm.prism, mm.cut, mm.rod, mm.stick, mm.bolt, mm.beam
PIPE = 175  # how high pipes join
UP = Vector((0, 0, 1))
# The fluids' own colours in the game, those that are nearly black lifted as ColourOf in HyperstorageTank.cpp does.
WATER, OIL, FUEL, ALUMINA, NITROGEN = (122, 176, 212), (108, 0, 108), (235, 125, 21), (193, 193, 193), (108, 108, 108)
# name: footprint, height, and the colour of what is in it in the picture
TANKS = {"Small": (490, 640, WATER), "Large": (990, 1240, WATER), "Silo": (1590, 2420, WATER),
         "Multi": (1190, 1240, WATER), "Oil": (1590, 1080, OIL), "Fuel": (1590, 1000, FUEL),
         "Water": (1190, 2420, WATER), "Gas": (1190, 1420, NITROGEN)}
CORNERS = ((-1, -1), (1, -1), (1, 1), (-1, 1))  # the Multi Tank's, in order
MULTI = [WATER, OIL, FUEL, ALUMINA]


def polar(r, a, z=0.0):
    return Vector((r * math.cos(math.radians(a)), r * math.sin(math.radians(a)), z))


def put(build, angle=0, at=(0, 0, 0)):
    """Runs build at the origin facing +X, then turns and moves what it made."""
    before = meshes()
    build()
    return turned(meshes() - before, Matrix.Translation(at) @ Matrix.Rotation(math.radians(angle), 4, "Z"))


def skin(curve, u0, u1, a0, a1, cell, out=0.0, back=20.0, bevel=2.0, tall=1):
    """A plate on a surface of revolution. curve(u) is its (radius, z), out and back are how far it stands off and goes in."""
    wide = max(1, round((a1 - a0) / max(4.5, min(9, math.degrees(60 / max(curve(u0)[0], 1))))))
    bm, sides = bmesh.new(), []
    for off in (out, -back):
        rows = []
        for j in range(tall + 1):
            u = u0 + (u1 - u0) * j / tall
            (ra, za), (rb, zb), (r, z) = curve(u - .001), curve(u + .001), curve(u)
            n = Vector((zb - za, ra - rb)).normalized()
            rows.append([bm.verts.new(polar(max(r + n.x * off, .5), a0 + (a1 - a0) * i / wide, z + n.y * off)) for i in range(wide + 1)])
        sides.append(rows)
    o, b = sides
    for j in range(tall):
        for i in range(wide):
            for s in (o, b):
                bm.faces.new((s[j][i], s[j][i + 1], s[j + 1][i + 1], s[j + 1][i]))
        for i in (0, wide):
            bm.faces.new((o[j][i], o[j + 1][i], b[j + 1][i], b[j][i]))
    for j in (0, tall):
        for i in range(wide):
            bm.faces.new((o[j][i], o[j][i + 1], b[j][i + 1], b[j][i]))
    obj = add(bm, cell, smooth=True, bevel=bevel)
    obj.data.set_sharp_from_angle(angle=math.radians(35))
    return obj


def rivet(at, facing, radius=2.4):
    """A small bolt head, for where there are hundreds."""
    turned([lathe(0, 0, [(0, 2.2), (radius, 2.2), (radius * 1.2, -1)], "chrome", 4, False)], Matrix.Translation(at) @ Vector(facing).to_track_quat("Z", "Y").to_matrix().to_4x4())


def sectors(gaps):
    """The arcs left between gaps (angle, half width)."""
    gaps = sorted(gaps) or [(0, 0)]
    return [(a + w, b - v + (360 if i == len(gaps) - 1 else 0)) for i, ((a, w), (b, v)) in enumerate(zip(gaps, gaps[1:] + gaps[:1]))]


def drum(r, floors, gaps=(), paint=lambda tier, angle: "primary", seed=1, plate=105, lid=None):
    """An armoured round wall: plates between bolted hoops, open at the gaps, where a gauge or a ladder goes. lid: how high it is solid."""
    dice = random.Random(seed)
    wall = lambda u: (r, u)
    lathe(0, 0, [(0, floors[0]), (r - 18, floors[0]), (r - 18, floors[-1]), *([(r - 24, floors[-1]), (r - 24, lid)] if lid else []), (0, lid or floors[-1])], "rubber", 96)
    for a0, a1 in sectors(gaps):
        for z in floors:
            skin(wall, z - 13, z + 13, a0, a1, "steel", 3, 24)
            skin(wall, z - 6, z + 6, a0, a1, "secondary", 8, 10, 1.5)
            n = max(2, round(math.radians(a1 - a0) * r / 85))
            for i in range(n):
                a = a0 + (a1 - a0) * (i + .5) / n
                rivet(polar(r + 8, a, z), polar(1, a), 2.8)
        n = max(1, round(math.radians(a1 - a0) * r / plate))
        step, gap = (a1 - a0) / n, math.degrees(1.4 / r)
        for tier, (z0, z1) in enumerate(zip(floors, floors[1:])):
            z0, z1 = z0 + 17, z1 - 17
            tall, last = z1 - z0, None
            for k in range(n):
                c0, c1 = a0 + step * k + gap, a0 + step * (k + 1) - gap
                mid, wide, edge = (c0 + c1) / 2, math.radians(step) * r, math.degrees(9 / r)
                cell = paint(tier, mid)
                face = lambda out, z: polar(r + out, mid, z)
                skin(wall, z0, z1, c0, c1, cell, 0, 24, 2.5)
                look = dice.choice([i for i in range(5) if i != last and (cell == "primary" or i not in (1, 3))])
                last = look
                if look == 0:  # louvres
                    skin(wall, z1 - 86, z1 - 16, c0 + edge, c1 - edge, "rubber", 1.5, 2, 0)
                    for i in range(5):
                        skin(wall, z1 - 80 + i * 13, z1 - 75 + i * 13, c0 + edge, c1 - edge, "steel", 6, 2, 0)
                    if tall > 190:
                        skin(wall, z0 + 16, z0 + tall * .45, c0 + edge, c1 - edge, cell, 4, 2, 1.5)
                        if dice.random() < .3:
                            stick("decal", dice.choice(("exclaim", "crush")), face(4, z0 + 16 + (tall * .45 - 16) / 2), polar(1, mid), (44, 40))
                elif look == 1:  # a pressed hatch
                    high = min(tall - 50, 190)
                    stick("panel", "hatch", face(0, z1 - 14 - high / 2), polar(1, mid), (min(wide - 16, high * .46), high), round_z=r)
                    stick("decal", "ficsit", face(0, z0 + 22), polar(1, mid), (56, 15), round_z=r)
                elif look == 2:  # a framed panel
                    skin(wall, z0 + 14, z1 - 14, c0 + edge, c1 - edge, cell, 4, 2)
                    skin(wall, z0 + tall * .42, z1 - 34, c0 + edge * 2, c1 - edge * 2, cell, 6.5, 2)
                    skin(wall, z0 + 30, z0 + 56, c0 + edge * 2, c1 - edge * 2, "secondary", 7, 2, 1.5)
                elif look == 3:  # pressed plate
                    stick("panel", "double", face(0, (z0 + z1) / 2), polar(1, mid), (wide - 14, min(tall - 40, wide * .5)), round_z=r)
                for a in (c0 + edge * .55, c1 - edge * .55):
                    for z in (z0 + 9, z1 - 9):
                        rivet(polar(r, a, z), polar(1, a))


EXPORTING = False  # then the bars are full


def glass(r, low, high, angle, fluid=0, half=36, fill=.64):
    """A gauge standing off a round wall."""
    def build():
        before = meshes()
        mm.FILL = 1 if EXPORTING else fill
        mm.gauge(mm.Shell(2 * (r + 16), high), 1, 0, half, low, high, low + 18)
        for o in meshes() - before:
            if o.data.materials[0].name == "glow":
                o["fluid"], o["top"] = fluid, high - 18
        box((r - 16, 0, (low + high) / 2), (22, half * 2 + 4, high - low + 10), "steel", 1)
    put(build, angle)


def rail(r, z, sides=16, gap=None):
    """gap: (from, to) in degrees, left open where one walks through."""
    for h, thick in ((92, 4), (50, 2.5)):
        cell = "amber" if h > 60 else "chrome"
        if not gap:
            ring(0, 0, r - thick, r + thick, z + h - thick, z + h + thick, cell, 96, thick * .8)
            continue
        n = 88
        at = [polar(r, gap[1] + (360 - gap[1] + gap[0]) * i / n, z + h) for i in range(n + 1)]
        for p, q in zip(at, at[1:]):
            rod(p, q, thick, cell, 8)
    ring(0, 0, r - 2, r + 2, z, z + 12, "steel", 96, 1) if not gap else mm.arc(r - 2, r + 2, gap[1], 360 + gap[0], z, z + 12, "steel", 0, 0, 88)
    for a in [(i + .5) * 360 / sides for i in range(sides)]:
        if not gap or not gap[0] <= a <= gap[1]:
            rod(polar(r, a, z - 4), polar(r, a, z + 92), 3, "chrome", 8)
    for a in gap or ():
        rod(polar(r, a, z - 4), polar(r, a, z + 92), 4, "amber", 8)


def ladder(r, low, high, angle, floors=(), over=60):
    def build():
        for s in (-1, 1):
            rod((r + 40, s * 24, low), (r + 40, s * 24, high + 90), 3.5, "amber", 8)
            rod((r + 40, s * 24, high + 90), (r - over, s * 24, high + 90), 3.5, "amber", 8)
        for i in range(int((high - low) / 30)):
            rod((r + 40, -24, low + 20 + i * 30), (r + 40, 24, low + 20 + i * 30), 2, "chrome", 6)
        for z in floors:
            for s in (-1, 1):
                rod((r - 4, s * 24, z), (r + 40, s * 24, z), 3, "steel", 8)
        z0, n = low + 240, int((high + 40 - low - 240) / 95)
        for i in range(max(0, n) + 1):
            hoop = [(r + 40 + 42 * math.sin(a), 38 * math.cos(a), z0 + i * 95) for a in (k * math.pi / 6 for k in range(7))]
            for a, b in zip(hoop, hoop[1:]):
                rod(a, b, 2.4, "steel", 6)
        for a in (math.pi / 6, math.pi / 2, math.pi * 5 / 6):
            x, y = r + 40 + 42 * math.sin(a), 38 * math.cos(a)
            rod((x, y, z0), (x, y, z0 + max(0, n) * 95), 2, "steel", 6)
    put(build, angle)


def port(reach, wall, angle, out, offset=0.0, fluid=None):
    """A pipe port in an armoured housing: its flange at reach from the middle, its housing back to the wall."""
    def build():
        shape = lambda w, h, c: cut(offset, PIPE + 6, w, h, c)
        prism(shape(252, 262, 58), wall, reach - 62, "secondary", 0, 4)
        prism(shape(268, 278, 62), reach - 92, reach - 58, "steel", 0, 4)
        prism(shape(234, 244, 52), reach - 60, reach - 46, "primary", 0, 3)
        prism(shape(262, 272, 60), max(wall, reach - 230), reach - 100, "primary", 0, 4) if reach - wall > 190 else None
        def barrel(profile, cell, sides=40):  # along +X
            turned([lathe(0, 0, profile, cell, sides)], Matrix.Translation((reach, offset, PIPE)) @ Matrix.Rotation(math.pi / 2, 4, "Y"))
        barrel([(62, -70), (88, -70), (88, 0), (62, 0)], "steel")
        barrel([(62, -16), (102, -16), (102, -3), (99, 0), (62, 0)], "grey")
        barrel([(0, -45), (63, -45), (63, -43), (0, -43)], "rubber")
        before = meshes()
        barrel([(88, -32), (94, -32), (94, -23), (88, -23)], "glow")
        for i in range(12):
            a = (i + .5) * math.tau / 12
            bolt((reach, offset + 90 * math.cos(a), PIPE + 90 * math.sin(a)), (1, 0, 0), 5)
        for s in (-1, 1):
            for h in (-1, 1):
                bolt((reach - 46, offset + s * 100, PIPE + 6 + h * 82), (1, 0, 0), 4.5)
            stick("decal", "arrow", (reach - 46, offset + s * 95, PIPE + 6), (1, 0, 0), (26, 22), (0, s if out else -s, 0) and ((0, 0, 1) if out else (0, 0, -1)))
        # The light over it, with a hood.
        z = PIPE + 137
        prism([(offset - 78, z), (offset + 78, z), (offset + 70, z + 30), (offset - 70, z + 30)], reach - 100, reach - 48, "steel", 0, 3)
        box((reach - 47, offset, z + 14), (4, 96, 9), "glow", 1)
        for s in (-1, 1):
            t = 1 if out else -1
            prism([(offset + s * 60 - 8, z + 14 - t * 6), (offset + s * 60 + 8, z + 14 - t * 6), (offset + s * 60, z + 14 + t * 7)], reach - 50, reach - 45, "glow", 0, 0)
        for o in meshes() - before:
            if o.data.materials[0].name == "glow":
                o["port"] = out
    put(build, angle)


def handwheel(at, facing, radius=30):
    wheel = [lathe(0, 0, [(0, 0), (9, 0), (7, 20), (0, 20)], "chrome", 16), ring(0, 0, radius - 5, radius, 14, 20, "amber", 28, 2)]
    for a in range(4):
        wheel.append(turned([box((radius / 2, 0, 17), (radius - 3, 4, 4), "chrome", 1)], Matrix.Rotation(a * math.pi / 2 + .4, 4, "Z"))[0])
    turned(wheel, Matrix.Translation(at) @ Vector(facing).to_track_quat("Z", "Y").to_matrix().to_4x4())


# The worn stencil letters on the game's sheet of details: left and right of each, by row (top, bottom).
ROWS = {(.7515, .7835): {"A": (.0095, .0365), "E": (.1704, .1943), "F": (.2085, .2324), "I": (.3257, .3301), "L": (.4209, .4468), "N": (.5029, .5288), "O": (.543, .5688)},
        (.7905, .8235): {"R": (.0576, .0835), "T": (.1357, .1616), "U": (.1748, .2007), "W": (.2603, .2993), "1": (.5894, .6016)},
        (.8375, .8690): {"2": (.0132, .0391), "3": (.0532, .0791), "4": (.0918, .1162)}}
GLYPHS = {c: (x0 - .001, y0, x1 + .001, y1) for (y0, y1), row in ROWS.items() for c, (x0, x1) in row.items()}
mm.SHEETS["decal"].update({"letter " + c: box_ for c, box_ in GLYPHS.items()}, fire=(.876, .758, 1, .869), burst=(.752, .627, .876, .744))
mm.SIGNS += ("fire", "burst")


def lettering(text, high, place):
    """Stencilled text, centred. place(s): the point s cm along the line (as it reads in the game), and which way it faces, and its up."""
    size = [(GLYPHS[c][2] - GLYPHS[c][0]) / .033 * high for c in text]
    space = high * .3
    s = -(sum(size) + space * (len(text) - 1)) / 2
    for c, w in zip(text, size):
        at, facing, up = place(s + w / 2)
        stick("decal", "letter " + c, at, facing, (w, high), up)
        s += w + space


def marking(r, z, angle, text, high, sign=None, half=None):
    """A smooth painted panel round a wall with its name stencilled on it, and a hazard sign after that."""
    wide = sum((GLYPHS[c][2] - GLYPHS[c][0]) / .033 * high + high * .3 for c in text)
    tail = high * 1.5 if sign else 0
    half = half or math.degrees((wide + tail + high * .7) / 2 / r)
    skin(lambda u: (r, u), z - high * .85, z + high * .85, angle - half, angle + half, "secondary", 9, 10, 2.5)
    for a in (-1, 1):
        for b in (-1, 1):
            bolt(polar(r + 9, angle + a * (half - math.degrees(9 / r)), z + b * (high * .85 - 9)), polar(1, angle), 2.6)
    on = lambda s: (polar(r + 9.6, angle - math.degrees((s - tail / 2) / r), z), polar(1, angle - math.degrees((s - tail / 2) / r)), UP)
    lettering(text, high, on)
    if sign:
        at, facing, up = on(wide / 2 + tail / 2)
        stick("decal", sign, at, facing, (high * 1.25, high * 1.15), up)


def stripe(r, z, gaps, fluid=0, high=16):
    """Two painted bands round the tank, the upper in its fluid's colour, as the game's own tanks have."""
    for a0, a1 in sectors(gaps):
        skin(lambda u: (r, u), z, z + high, a0, a1, "steel", 9, 6, 1)["paint"] = fluid
        skin(lambda u: (r, u), z - high * .55, z - 1, a0, a1, "chrome", 9, 6, 1)


def plinth(size, top=62, corner=.2):
    """The base every tank stands on: feet, a dark slab with its corners cut, treads and tape along its edges."""
    c = size * corner
    for x in (-1, 0, 1):
        for y in (-1, 0, 1):
            if x or y:
                k = .30 if x and y else .42
                box((x * size * k, y * size * k, 9), (90, 90, 18), "rubber", 3)
    prism(cut(0, 0, size - 40, size - 40, c), 14, 34, "steel", 2, 3)
    prism(cut(0, 0, size - 16, size - 16, c), 32, top - 8, "secondary", 2, 4)
    prism(cut(0, 0, size - 50, size - 50, c - 8), top - 12, top, "primary", 2, 3)
    for i in range(4):
        def edge():
            stick("decal", "hazard", (size / 2 - 8, 0, 44), (1, 0, 0), (size - c * 2 - 30, 13))
            q = size / 2 - c / 2 - 10
            n = Vector((1, 1, 0)).normalized()
            stick("panel", "tread", Vector((q, q, 0)) - n * 40 + UP * top, UP, (min(130, c), 60), (1, 1, 0))
            for s in (-1, 1):
                eye = prism(cut(0, 0, 40, 40, 10), -5, 5, "chrome", 1, 1.5, cut(0, 2, 18, 18, 5))
                turned([eye], Matrix.Translation((size / 2 - 26, s * (size / 2 - c - 6), top + 14)) @ Matrix.Rotation(math.pi / 2, 4, "Z"))
        put(edge, i * 90)


def skirt(r, low, high, gaps=()):
    """The heavy ring at a tank's foot, where the ports go in."""
    lathe(0, 0, [(0, low - 6), (r + 22, low - 6), (r + 22, low + 14), (r + 8, low + 30), (0, low + 30)], "steel", 96)
    lathe(0, 0, [(0, low), (r - 4, low), (r - 4, high), (0, high)], "secondary", 96)
    n = round(math.tau * r / 80)
    for i in range(n):
        a = (i + .5) * 360 / n
        bolt(polar(r + 15, a, low + 22), polar(1, a) + UP * .8, 4.5)
        skin(lambda u: (r - 4, u), low + 40, high - 24, a - 60 / n, a + 60 / n, "steel", 7, 2, 1.5)


def cap(r, z, height, neck, top, gaps=(), n=12, round_=True, paint="primary"):
    """A roof from the eave to a neck with a hatch: domed or a cone, in plates between ribs."""
    eave = r - 6
    if round_:
        far = math.acos(neck / eave)
        curve = lambda u: (eave * math.cos(u * far), z + height * math.sin(u * far) / math.sin(far))
    else:
        curve = lambda u: (eave + (neck - eave) * u, z + height * u)
    steps = 12
    lathe(0, 0, [(0, z - 8), *((curve(i / steps)[0] - 13, curve(i / steps)[1] - 6) for i in range(steps + 1)), (0, z + height - 6)], "rubber", 96)
    for i in range(n):
        half, a = 180 / n, (i + .5) * 360 / n
        for u0, u1 in ((.02, .49), (.52, .98)):
            skin(curve, u0, u1, a - half + 1.3, a + half - 1.3, paint, 0, 14, 2, 5)
            narrow = half * .35
            skin(curve, u0 + .09, u1 - .09, a - half + narrow, a + half - narrow, "secondary" if (i + (u0 > .5)) % 2 else paint, 4, 2, 1.5, 4)
        at = [Vector((*polar(curve(k / 8)[0] + 2, i * 360 / n)[:2], curve(k / 8)[1] + 3)) for k in range(9)]
        for p, q in zip(at, at[1:]):
            rod(p, q, max(5, r / 65), "steel", 8)
    z1 = z + height
    lathe(0, 0, [(0, z1 - 14), (neck + 8, z1 - 14), (neck + 8, z1 + 6), (neck - 6, z1 + 16), (neck - 14, z1 + 20), (neck - 14, top - 16), (neck - 4, top - 12), (neck - 4, top - 3), (neck - 8, top), (0, top)], "steel", 64)
    lathe(0, 0, [(0, top - 1), (neck * .68, top - 1), (neck * .65, top + 5), (0, top + 5)], "primary", 48)
    for i in range(12):
        bolt(polar(neck * .82, i * 30, top), UP, 3.5)
    handwheel((0, 0, top + 4), UP, neck * .34)


def riser(r, low, high, angle, radius=30, clamps=3, into=120, top=None):
    """A pipe up the wall and over into the roof, in clamps."""
    def build():
        x = r + radius + 6
        rod((x, 0, low), (x, 0, high), radius, "chrome", 24)
        for i in range(clamps):
            z = low + (high - low) * (i + .5) / clamps
            lathe(x, 0, [(0, z - 10), (radius + 8, z - 10), (radius + 8, z + 10), (0, z + 10)], "steel", 24)
            box((r + 2, 0, z), (radius, radius * 1.6, 18), "steel", 2)
        for z in (low + 20, high - 14):
            lathe(x, 0, [(0, z - 7), (radius + 12, z - 7), (radius + 12, z + 7), (0, z + 7)], "grey", 24)
        bend = [Vector((x - 70 + 70 * math.cos(a), 0, high + 70 * math.sin(a))) for a in (k * math.pi / 16 for k in range(9))]
        for p, q in zip(bend, bend[1:]):
            rod(p, q, radius, "chrome", 24)
        rod(bend[-1], bend[-1] - Vector((into, 0, 0)), radius, "chrome", 24)
    put(build, angle)


def cabinet(at, angle):
    """A control box with a screen, a wheel and pipes."""
    def build():
        prism(cut(0, 74, 104, 148, 12), -34, 26, "primary", 0, 4)
        prism(cut(0, 74, 84, 126, 8), 24, 30, "secondary", 0, 2)
        box((31, 0, 110), (4, 60, 34), "rubber", 1)
        for i, h in enumerate((8, 16, 12, 22, 18)):
            box((33.5, -20 + i * 10, 98 + h / 2), (2, 6, h), "glow", 0)["fluid"] = 0
        stick("decal", "electric", (30, 24, 50), (1, 0, 0), (32, 30))
        handwheel((28, -18, 50), (1, 0, 0), 17)
    put(build, angle, at)


# The ribs outside a tank's wall: how far out the wall is, how far they stand off it, how wide they are, from and to what height, and where.
# The Multi Tank's stand round each of its four, from the way that one's window faces.
RIBS = {"Small": (190, 36, 24, 318, 552, [a + s * 24 for a in (135, 315) for s in (-1, 1)] + [90, 270, 25, 205, 245]),
        "Large": (390, 62, 36, 330, 1062, [a + s * 14.5 for a in (135, 315) for s in (-1, 1)] + [a + s * 13 for a in (45, 225) for s in (-1, 1)] + [5, 85, 185, 265]),
        "Silo": (655, 92, 50, 345, 2110, [a + s * 13 for a in (45, 135, 225, 315) for s in (-1, 1)] + [a + s * 11 for a in (0, 90, 180, 270) for s in (-1, 1)]),
        "Multi": (228, 34, 26, 330, 1056, [-20, 20, -72, 72])}


def ribs(name, turn=0):
    """Heavy uprights, each with a foot and a head."""
    r, deep, wide, low, high, angles = RIBS[name]
    for a in angles:
        def build():
            foot = wide * 1.2
            box((r + deep / 2 - 6, 0, (low + high) / 2), (deep, wide, high - low), "secondary", 4)
            box((r + deep - 4, 0, (low + high) / 2), (8, wide * .5, high - low - foot * 2), "steel", 2)
            box((r + deep / 2, 0, low + foot / 2), (deep + wide * .4, wide * 1.5, foot), "steel", 4)
            box((r + deep / 2, 0, high - foot * .4), (deep + wide * .3, wide * 1.4, foot * .8), "primary", 4)
            for z in range(int(low + foot * 2), int(high - foot * 1.5), 145):
                for s in (-1, 1):
                    bolt((r + deep - 5, s * wide * .36, z), (1, 0, 0), max(2.5, wide * .08))
        put(build, a + turn)


def band(r, z, gaps, high=68):
    """A ring that ties the ribs together."""
    for a0, a1 in sectors(gaps):
        skin(lambda u: (r - 4, u), z - high / 2, z + high / 2, a0, a1, "steel", 6, 30, 3)
        skin(lambda u: (r - 4, u), z - high * .2, z + high * .2, a0, a1, "primary", 12, 8, 2)


def crown(r0, r1, z, high):
    """The ring on the ribs' heads, which the roof stands on."""
    ring(0, 0, r0, r1, z, z + high, "steel", 96, 4)
    ring(0, 0, r1 - 46, r1 + 6, z + high * .17, z + high * .83, "primary", 96, 3)


def small():
    r = RIBS["Small"][0]
    plinth(490, 58, .22)
    skirt(r, 58, 318)
    gauges = [(135, 19), (315, 19)]
    drum(r, [318, 530], [*gauges, (225, 9)], plate=120, seed=3)
    for a, _ in gauges:
        glass(r, 300, 548, a, half=58)
    ribs("Small")
    crown(r - 8, r + 36, 540, 22)
    cap(r + 18, 562, 48, 62, 636, n=8)
    ladder(r, 60, 505, 225, (330, 490), 30)
    for a, out, reach, wall, off in PORTS["Small"]:
        port(reach, wall, a, out, off)
    stripe(r, 498, [*gauges, (225, 9)], high=16)


def large():
    r = RIBS["Large"][0]
    plinth(990, 66)
    skirt(r, 66, 330)
    gauges = [(135, 12), (315, 12)]
    floors = [330, 682, 1035]
    drum(r, floors, [*gauges, (225, 5), (45, 9)], seed=5, plate=165)
    for a, _ in gauges:
        glass(r, 312, 1053, a, half=78)
    skin(lambda u: (r, u), 347, 1018, 36.5, 53.5, "secondary", -3, 20)
    stripe(r, 975, [*gauges, (225, 5), (45, 9)], high=28)
    for a in (50, 40):
        riser(r, 330, 960, a, 17, 4, 60)
    ribs("Large")
    band(r + 60, 682, [*gauges, (225, 7)], 48)
    crown(r - 8, r + 70, 1046, 32)
    cap(r + 40, 1078, 102, 100, 1240, n=12)
    rail(r + 52, 1076)
    ladder(r + 32, 70, 1076, 225, (330, 1035))
    for a, out, reach, wall, off in PORTS["Large"]:
        port(reach, wall, a, out, off)
    cabinet((330, -330, 66), 315)


def silo():
    r = RIBS["Silo"][0]
    plinth(1590, 76, .2)
    skirt(r, 76, 345)
    gauges = [(a, 11) for a in (45, 135, 225, 315)]
    floors = [345, 925, 1505, 2085]
    drum(r, floors, gauges, seed=5, paint=lambda t, a: "primary" if t != 1 else "secondary", plate=200)
    for a, _ in gauges:
        glass(r, 327, 2103, a, half=122)
    ribs("Silo")
    for z in (925, 1505):
        band(r + 92, z, [(a, 11.5) for a, _ in gauges])
    crown(r - 10, r + 106, 2090, 46)
    out = r + 9
    for a in (0, 90, 180, 270):
        skin(lambda u: (r, u), 1540, 2050, a - 8.2, a + 8.2, "secondary", 9, 12, 3)
        for z in (1554, 2036):
            for k in range(5):
                bolt(polar(out, a - 7.2 + 3.6 * k, z), polar(1, a), 4)
        for sheet, z, size in (("ficsit", 1960, (170, 48)), ("hazard", 1575, (180, 22))):
            stick("decal", sheet, polar(out + .6, a, z), polar(1, a), size, round_z=out + .6)
        stick("decal", "exclaim", polar(out + 1, a, 1780), polar(1, a), (150, 140))
        for s in (-3.4, 3.4):
            riser(r, 345, 1440, a + s, 24, 4, 60)
    stripe(r, 2020, gauges, high=44)
    cap(r + 60, 2136, 150, 340, 2310, n=16, round_=False)
    lathe(0, 0, [(0, 2280), (300, 2280), (300, 2380), (270, 2408), (0, 2408)], "secondary", 64)
    for i in range(12):
        put(lambda: box((300, 0, 2330), (14, 70, 56), "rubber", 2), i * 30)
    lathe(0, 0, [(0, 2404), (150, 2404), (150, 2426), (0, 2426)], "primary", 48)
    handwheel((0, 0, 2424), UP, 60)
    rail(r + 86, 2134, 28)
    for a, out, reach, wall, off in PORTS["Silo"]:
        port(reach, wall, a, out, off)
    cabinet((565, -565, 76), 315)


def multi():
    plinth(1190, 66, .14)
    r = RIBS["Multi"][0]
    floors = [330, 682, 1035]
    for i, (sx, sy) in enumerate(CORNERS):
        a = math.degrees(math.atan2(sy, sx)) % 360
        def one():
            skirt(r, 66, 330)
            drum(r, floors, [(a, 16)], seed=20 + i, plate=135)
            glass(r, 312, 1053, a, i, half=62, fill=(.64, .35, .85, .5)[i])
            ribs("Multi", a)
            crown(r - 6, r + 32, 1040, 24)
            cap(r + 16, 1064, 84, 62, 1200, n=8)
        put(one, 0, (sx * 272, sy * 272, 0))
        put(lambda: (marking(r, 508, 90 * sy % 360, str(i + 1), 150, half=26), stripe(r, 960, [(a, 16)], i, high=30)), 0, (sx * 272, sy * 272, 0))
    for a, out, reach, wall, off in PORTS["Multi"]:
        port(reach, wall, a, out, off)
    # The frame that ties them together, a deck between the domes and the way up.
    lathe(0, 0, [(0, 60), (84, 60), (84, 1080), (0, 1080)], "secondary", 32)
    for z in (420, 700, 980):
        for x, y in ((1, 0), (0, 1)):
            box((0, 0, z), (90 + x * 500, 90 + y * 500, 40), "steel", 4)
            for s in (-1, 1):
                box((x * s * 300, y * s * 300, z), (16 + y * 200, 16 + x * 200, 70), "steel", 4)
    prism(cut(0, 0, 330, 330, 110), 1068, 1084, "steel", 2, 3)
    stick("panel", "tread", (0, 0, 1084), UP, (190, 190), (0, 1, 0))
    rail(140, 1084, 8)


OIL_WALL = 655  # leaves 1.06 m between the rim and the outer rail, for a player 1 m wide
STAIR = 46, 219, 134, 123, 134  # steps, from and to which angle, and the landing, where the rim's rail is open
STAIR_Z = 76, 926


def stair_step(i):
    """The angle of a step's middle, and its top."""
    n, a0, a1, *_ = STAIR
    return a0 + (a1 - a0) * (i + .5) / n, STAIR_Z[0] + (STAIR_Z[1] - STAIR_Z[0]) * (i + 1) / n


def oil_stair(r):
    """From the ground, over the base's cut corner, round the tank to a landing on the rim, and down onto the roof."""
    n, a0, a1, b0, b1 = STAIR
    near, far = r + 8, 790
    for i in range(n):
        a, z = stair_step(i)
        put(lambda: (box(((near + far) / 2, 0, z - 3), (far - near, 31, 6), "grey", 1),
                     stick("panel", "tread", ((near + far) / 2, 0, z), UP, (far - near - 26, 25), (0, 1, 0)),
                     box(((near + far) / 2, 13.5, z - 1.2), (far - near - 8, 5, 5), "amber", 1)), a)
    at = lambda q, a, h: polar(q, a, h + min(STAIR_Z[1], STAIR_Z[0] + (STAIR_Z[1] - STAIR_Z[0]) * (a0 - a) / (a0 - a1)))
    turns = [a0 - (a0 - a1) * i / 28 for i in range(29)]
    for a, b in zip(turns, turns[1:]):
        for q in (near + 4, far):  # what carries it
            beam(at(q, a, -4), at(q, b, -4), 7, 26, "secondary", 1.5)
        rod(at(far, a, 92), at(far, b, 92), 4, "amber", 8)
        rod(at(far, a, 50), at(far, b, 50), 2.5, "chrome", 8)
    for i, a in enumerate(turns[:-1]):
        rod(at(far, a, 0), at(far, a, 92), 4 if i == 0 else 3, "amber" if i == 0 else "chrome", 8)
        low = at(far, a, -14)
        if i % 3 == 2 and low.z > 330:
            rod(polar(r - 4, a, low.z - 74), low, 5, "steel", 8)
    top = STAIR_Z[1]
    mm.arc(r + 20, far + 4, b0, b1, top - 14, top, "secondary", 1.5, 0, 6)
    middle = (b0 + b1) / 2
    stick("panel", "tread", polar((r + 26 + far) / 2, middle, top), UP, (far - r - 44, 116), polar(1, middle + 90))
    edge = [polar(far, b1 - (b1 - b0) * i / 4, top) for i in range(5)] + [polar(r + 22, b0, top)]
    for h, thick, cell in ((92, 4, "amber"), (50, 2.5, "chrome")):
        for p, q in zip(edge, edge[1:]):
            rod(p + UP * h, q + UP * h, thick, cell, 8)
    for p in edge[:-1]:
        rod(p, p + UP * 92, 3, "chrome", 8)
    for a in (b0 + 2, b1 - 2):
        rod(polar(r - 4, a, top - 110), polar(far - 8, a, top - 12), 6, "steel", 8)
    put(roof_ladder, middle)
    for i in range(3):  # up onto the base, whose corner is cut there
        put(lambda: (box((CORNER + 15 + i * 30, 0, (76 - (i + 1) * 19) / 2), (32, 130, 76 - (i + 1) * 19), "secondary", 2),
                     stick("panel", "tread", (CORNER + 16 + i * 30, 0, 76 - (i + 1) * 19), UP, (24, 118), (0, 1, 0))), 225)


ROOF = (OIL_WALL - 30, 921), (215, 857)  # the ladder from the rim, where the stair comes over it, to the middle of the roof


def roof_ladder_z(q):
    (q0, z0), (q1, z1) = ROOF
    return z1 + (z0 - z1) * (q - q1) / (q0 - q1)


def roof_ladder():
    """The ladder that rides on a floating roof: its head on the rim, its foot on wheels."""
    (q0, z0), (q1, z1) = ROOF
    for s in (-1, 1):
        rod((q1, s * 48, z1), (q0, s * 48, z0), 5, "amber", 8)
        turned([lathe(0, 0, [(0, -4), (11, -4), (11, 4), (0, 4)], "rubber", 20)], Matrix.Translation((q1 + 6, s * 59, z1)) @ Matrix.Rotation(math.pi / 2, 4, "X"))
        box((q0 + 2, s * 48, z0 - 4), (12, 18, 16), "steel", 2)
    rod((q1 + 6, -62, z1), (q1 + 6, 62, z1), 3, "steel", 8)
    n = 15
    for i in range(n):
        q = q1 + 22 + (q0 - q1 - 36) * i / (n - 1)
        box((q, 0, roof_ladder_z(q)), (13, 92, 5), "grey", 1)


def blocked(boxes, at, feet, wide=50, step=45, tall=176):
    """Whether a player (a capsule 1 m wide) standing there would be inside a box, other than one low enough to step onto."""
    for (x, y, z), (l, w, h), _, yaw in boxes:
        d = polar(1, -yaw)
        dx, dy = at.x - x, at.y - y
        u, v = abs(dx * d.x - dy * d.y) - l / 2, abs(dx * d.y + dy * d.x) - w / 2
        if z + h / 2 > feet + step and z - h / 2 < feet + tall and math.hypot(max(u, 0), max(v, 0)) < wide:
            return (round(x), round(y), round(z)), (round(l), round(w), round(h)), round(yaw)


def check_stair(boxes):
    """Walks from the ground, up the stair, over the rim and onto the roof."""
    n, a0, a1, b0, b1 = STAIR
    lane, middle = (OIL_WALL + 26 + 787) / 2, (b0 + b1) / 2
    path = [(polar(q, 225), 0) for q in range(1200, 1040, -10)] + [(polar(q, 225), 57) for q in range(960, 850, -10)]
    path += [(polar(850 + (lane - 850) * t / 10, 225 + (a0 + 3 - 225) * t / 10), 76) for t in range(11)]
    path += [(polar(lane, stair_step(i)[0]), stair_step(i)[1]) for i in range(n)]
    path += [(polar(lane, a1 + (middle - a1) * t / 5), 926) for t in range(6)] + [(polar(q, middle), 926 if q > ROOF[0][0] else roof_ladder_z(q)) for q in range(int(lane), 230, -6)]
    for at, feet in path:
        hit = blocked(boxes, at, feet)
        assert not hit, "the stair is blocked at %s, %d up, by %s" % (at.to_tuple(0), feet, hit)


CORNER = (1590 - 16) / math.sqrt(2) - 1590 * .2 / math.sqrt(2)  # from the middle to the base's cut corner


def stair_solid():
    r, (n, a0, a1, b0, b1), top, out = OIL_WALL, STAIR, STAIR_Z[1], []
    block = lambda q0, q1, a, z0, z1, wide: ((*polar((q0 + q1) / 2, a)[:2], (z0 + z1) / 2), (q1 - q0, wide, z1 - z0), 0, a % 360)
    for i in range(n):
        a, z = stair_step(i)
        out.append(block(r + 8, 794, a, z - 20, z, 32))
        if i % 2:
            out.append(block(787, 794, a + (a0 - a1) / n / 2, z, z + 98, 54))
    middle = (b0 + b1) / 2
    out += [block(r + 20, 794, middle, top - 14, top, 142), block(787, 794, middle, top, top + 96, 152), block(r + 24, 794, b0, top, top + 96, 7),
            *(block(q, q + 59, middle, 836, roof_ladder_z(q + 29) + 3, 108) for q in range(ROOF[1][0], ROOF[0][0] - 30, 58))]
    out += [block(CORNER + i * 30 - 1, CORNER + i * 30 + 31, 225, 0, 76 - (i + 1) * 19, 130) for i in range(3)]
    return out + [b for b in hoop(r + 19, r + 25, top, top + 96, 48) if not b0 < b[3] < b1 + 4]


def oil():
    r = OIL_WALL
    plinth(1590, 76, .2)
    skirt(r, 76, 345)
    gauges = [(270, 4.4), (345, 4.4)]  # clear of the stair
    floors = [345, 620, 895]
    drum(r, floors, gauges, seed=12, paint=lambda t, a: "secondary", plate=112, lid=820)
    for a, _ in gauges:
        glass(r, 327, 913, a, half=48, fill=.7)
    wall = lambda u: (r, u)
    for a in (308, 120, 45):  # clear of the stair
        marking(r, 625, a, "OIL", 120, "fire")
    stripe(r, 762, gauges, high=20)
    # The rim, and a roof that floats inside it.
    ring(0, 0, r - 26, r + 26, 906, 926, "steel", 96, 3)
    ring(0, 0, r - 22, r - 4, 700, 910, "grey", 96, 2)
    lathe(0, 0, [(0, 820), (r - 24, 820), (r - 24, 834), (0, 834)], "secondary", 96)
    ring(0, 0, r - 120, r - 30, 832, 862, "steel", 96, 5)
    for i in range(24):
        a = i * 15
        skin(lambda u: (u, 836), 566, 160, a + .8, a + 14.2, "primary", 5, 4, 2)
        rod(polar(150, a, 840), polar(580, a, 840), 5, "steel", 8)
        if i == 8:
            continue  # where the stair comes over the rim
        box((0, 0, 0), (60, 30, 12), "amber", 2).data.transform(Matrix.Rotation(math.radians(a + 7.5), 4, "Z") @ Matrix.Translation((r - 74, 0, 866)))
    lathe(0, 0, [(0, 832), (160, 832), (150, 868), (0, 868)], "steel", 48)
    lathe(0, 0, [(0, 866), (100, 866), (96, 874), (0, 874)], "primary", 48)
    handwheel((0, 0, 874), UP, 46)
    rail(r + 22, 926, 28, STAIR[3:])
    oil_stair(r)
    for a, out, reach, wall, off in PORTS["Oil"]:
        port(reach, wall, a, out, off)
    cabinet((565, -565, 76), 315)


def fuel():
    """A pressure tank lying on saddles, with the pipes in the skid under it."""
    r, long, z = 330, 1130, 590
    w, d = 890, 1590
    before = meshes()
    prism([(-w / 2 + 20, 14), (w / 2 - 20, 14), (w / 2 - 20, 34), (-w / 2 + 20, 34)], -d / 2 + 20, d / 2 - 20, "steel", 1, 3)
    prism([(-w / 2 + 34, 32), (w / 2 - 34, 32), (w / 2 - 34, 66), (-w / 2 + 34, 66)], -d / 2 + 30, d / 2 - 30, "secondary", 1, 3)
    for s in (-1, 1):
        box((s * (w / 2 - 60), 0, 62), (60, d - 90, 20), "primary", 3)
        stick("decal", "hazard", (s * (w / 2 - 20), 0, 24), (s, 0, 0), (d - 90, 13))
        for y in (-600, -200, 200, 600):
            box((s * (w / 2 - 90), y, 9), (110, 110, 18), "rubber", 3)
    # The tank, stood up to build and then laid along Y.
    before = meshes()
    floors = [-long / 2, -long / 4, 0, long / 4, long / 2]
    TOP = lambda a: 118 < a % 360 < 242  # laid down, 180 is its top, under the walkway
    drum(r, floors, [(0, 7.2), (180, 7.2)], seed=31, plate=100, paint=lambda t, a: "secondary" if TOP(a) else "primary")
    for a in (0, 180):
        wall = lambda u: (r, u)
        skin(wall, floors[0] + 15, floors[-1] - 15, a - 7, a + 7, "secondary", -4, 18)
    for s in (-1, 1):
        made = meshes()
        far = math.radians(84)
        curve = lambda u: ((r - 4) * math.cos(u * far), long / 2 + 12 + 190 * math.sin(u * far))
        lathe(0, 0, [(0, long / 2), *((curve(i / 14)[0] - 10, curve(i / 14)[1] - 5) for i in range(15)), (0, curve(1)[1] - 6)], "rubber", 96)
        for i in range(8):
            a = i * 45
            for u0, u1, n in ((.02, .5, 1), (.53, .93, 1)):
                skin(curve, u0, u1, a + 1.2, a + 43.8, "primary" if u0 < .5 else "secondary", 0, 14, 2, 6)
            for u in (.09, .43, .6):
                for b in (6, 39):
                    rr, zz = curve(u)
                    bolt(polar(rr, a + b, zz), polar(math.cos(u * far), a + b) + UP * math.sin(u * far), 3.5)
        lathe(0, 0, [(0, long / 2 + 190), (72, long / 2 + 190), (72, long / 2 + 208), (0, long / 2 + 208)], "steel", 40)
        handwheel((0, 0, long / 2 + 208), UP, 36)
        if s < 0:
            turned(meshes() - made, Matrix.Rotation(math.pi, 4, "X"))
    turned(meshes() - before, Matrix.Translation((0, 0, z)) @ Matrix.Rotation(-math.pi / 2, 4, "X") @ Matrix.Rotation(math.pi / 2, 4, "Z"))
    # Saddles.
    for y in (-long / 4 * 1.5, long / 4 * 1.5):
        under = [(-(r + 14) * math.cos(a), z - (r + 14) * math.sin(a)) for a in (math.radians(12 + k * 156 / 16) for k in range(17))]
        prism([(-395, 60), *[(x, zz) for x, zz in under], (395, 60)], y - 40, y + 40, "steel", 1, 3)
        for s in (-1, 1):
            prism([(-380, 78), *[(x * 1.045, zz - 8) for x, zz in under[1:-1]], (380, 78)], *sorted((y + s * 38, y + s * 48)), "primary", 1, 2)
            for x in (-330, -270, 270, 330):
                bolt((x, y + s * 48, 110), (0, s, 0), 6)
    # A walkway along the top, up to it, and what stands on it.
    top = z + r + 22
    box((0, 0, top), (190, long, 10), "steel", 2)
    n = 9
    for i in range(n):
        stick("panel", "tread", (0, -long / 2 + (i + .5) * long / n, top + 5), UP, (170, long / n - 6), (0, 1, 0))
    for s in (-1, 1):
        for h, thick, cell in ((92, 4, "amber"), (50, 2.5, "chrome")):
            rod((s * 92, -long / 2, top + h), (s * 92, long / 2, top + h), thick, cell)
        for i in range(8):
            rod((s * 92, -long / 2 + i * long / 7, top), (s * 92, -long / 2 + i * long / 7, top + 92), 3, "chrome", 8)
    for y in (-long / 2 + 30, -long / 6, long / 6, long / 2 - 30):  # what holds it up
        box((0, y, top - 22), (200, 22, 40), "steel", 2)
    for y in (-300, 0, 300):
        lathe(0, y, [(0, top), (46, top), (46, top + 24), (36, top + 30), (0, top + 30)], "steel", 32)
        handwheel((0, y, top + 30), UP, 26)
    put(lambda: ladder(r + 60, 66, top, 180, (z,), 260), 0, (0, 0, 0))
    # Gauges on both sides: a lying tank's is as tall as the tank, so it stands on its own post.
    for s in (-1, 1):
        for y in (240 * s,):
            put(lambda: glass(r + 34, z - 295, z + 295, 0, half=34), 0 if s > 0 else 180, (0, y, 0))
            for h in (-210, 0, 210):
                near = math.sqrt(r * r - h * h) - 14
                box((s * (near + r + 34) / 2, y, z + h), (r + 34 - near, 44, 18), "steel", 2)
                box((s * (r + 20), y, z + h), (20, 78, 30), "steel", 2)
    for s in (-1, 1):
        # On a panel bent to the tank, its letters along it.
        before = meshes()
        skin(lambda u: (r, u), -205, 205, -10.5, 10.5, "secondary", 13, 14, 2.5)
        turned(meshes() - before, Matrix.Translation((0, -50 * s, z)) @ Matrix.Rotation(0 if s > 0 else math.pi, 4, "Z") @ Matrix.Rotation(-math.pi / 2, 4, "X"))
        lettering("FUEL", 66, lambda t: (Vector((s * (r + 13.8), -50 * s - (t - 48) * s, z)), (s, 0, 0), UP))
        stick("decal", "fire", (s * (r + 13.8), -50 * s - 148 * s, z), (s, 0, 0), (76, 70))
    for a, out, reach, wall, off in PORTS["Fuel"]:
        port(reach, wall, a, out, off)
    rod((-150, -440, PIPE), (-150, 440, PIPE), 50, "chrome", 24)
    rod((150, -440, PIPE), (150, 440, PIPE), 50, "chrome", 24)
    for y in (-150, 150):
        for x in (-150, 150):
            rod((x, y, PIPE), (x * .8, y, z - r + 60), 34, "chrome", 20)
            turned([lathe(0, 0, [(0, -8), (66, -8), (66, 8), (0, 8)], "grey", 24)], Matrix.Translation((x, y + 90, PIPE)) @ Matrix.Rotation(math.pi / 2, 4, "X"))


def manifold(r, high, name):
    """What the raised tanks have on the ground: a pump drum with the ports round it."""
    skirt(r, 66, high)
    lathe(0, 0, [(0, high - 6), (r + 14, high - 6), (r + 14, high + 14), (r - 30, high + 44), (0, high + 44)], "steel", 64)
    lathe(0, 0, [(0, high + 40), (r - 44, high + 40), (r - 54, high + 58), (0, high + 58)], "primary", 64)
    for a, out, reach, wall, off in PORTS[name]:
        port(reach, wall, a, out, off)


def water():
    size, legs = 1190, 440
    plinth(size, 66, .2)
    manifold(230, 330, "Water")
    low, high, r = 1420, 1990, 490
    # The riser in the middle.
    lathe(0, 0, [(0, 330), (92, 330), (92, 1330), (0, 1330)], "secondary", 40)
    for z in range(440, 1300, 170):
        ring(0, 0, 80, 106, z - 12, z + 12, "steel", 40, 3)
        for i in range(4):
            skin(lambda u: (92, u), z + 20, z + 150, i * 90 + 8, i * 90 + 82, "primary", 6, 4, 2) if z < 1200 else None
    # Legs, leaning in, and what braces them.
    foot = [Vector((sx * legs, sy * legs, 66)) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
    head = [Vector((p.x * .84, p.y * .84, 1490)) for p in foot]
    at = lambda i, t: foot[i % 4].lerp(head[i % 4], t)
    for i in range(4):
        lathe(foot[i].x, foot[i].y, [(0, 60), (92, 60), (92, 78), (62, 96), (0, 96)], "steel", 24)
        for k in range(6):
            bolt(foot[i] + polar(78, k * 60, 12), UP, 6)
        rod(foot[i], head[i], 40, "secondary", 24)
        for t in (.03, .34, .66, .97):
            p, q = at(i, t - .012), at(i, t + .012)
            rod(p, q, 52, "steel" if t != .97 else "primary", 24)
        for t0, t1 in ((.03, .34), (.34, .66), (.66, .97)):
            rod(at(i, t0), at(i + 1, t1), 7, "chrome", 8)
            rod(at(i + 1, t0), at(i, t1), 7, "chrome", 8)
        for t in (.34, .66):
            rod(at(i, t), at(i + 1, t), 20, "steel", 12)
            rod(at(i, t), Vector((0, 0, at(i, t).z)), 12, "steel", 12)
    # The bowl, the wall and the cap.
    bowl = lambda u: (100 + (r - 104) * math.sin(u * math.pi / 2), low - 100 + 270 * (1 - math.cos(u * math.pi / 2)))
    lathe(0, 0, [(0, bowl(0)[1]), *((bowl(i / 12)[0] - 9, bowl(i / 12)[1] + 9) for i in range(13)), (0, bowl(1)[1] + 8)], "rubber", 96)
    for i in range(16):
        for u0, u1 in ((.03, .5), (.53, .97)):
            skin(lambda u: bowl(1 - u), 1 - u1, 1 - u0, i * 22.5 + 1, i * 22.5 + 21.5, "secondary" if u0 > .5 else "primary", 0, 12, 2, 6).data.flip_normals()
    ring(0, 0, 70, 125, low - 120, low - 84, "steel", 48, 4)
    floors = [low + 180, 1785, high]
    drum(r, floors, [(45, 5), (135, 5), (225, 5), (315, 5)], seed=41, plate=110, paint=lambda t, a: "primary")
    for a in (45, 135, 225, 315):
        glass(r, floors[0] - 18, high + 18, a, half=40)
    ring(0, 0, r - 10, r + 100, floors[0] - 40, floors[0] - 26, "steel", 96, 3)  # the walk round it
    ring(0, 0, r + 6, r + 98, floors[0] - 27, floors[0] - 23, "grey", 96, 0)
    rail(r + 94, floors[0] - 26, 28)
    for i in range(16):
        a = i * 22.5 + 11.25
        rod(polar(r - 40, a, floors[0] - 120), polar(r + 80, a, floors[0] - 38), 7, "steel", 8)
    for a in (0, 90, 180, 270):
        marking(r, 1692, a, "WATER", 80)
    stripe(r, 1940, [(45, 5), (135, 5), (225, 5), (315, 5)], high=18)
    cap(r, high + 14, 330, 80, 2420, n=16)
    ladder(120, 400, floors[0] - 110, 45, range(440, 1400, 170), 0)
    cabinet((400, -210, 66), 300)


def gas():
    size, r, mid = 1190, 480, 830
    plinth(size, 66, .2)
    manifold(220, 262, "Gas")
    ball = lambda u: (r * math.cos(math.radians(u)), mid + r * math.sin(math.radians(u)))
    lathe(0, 0, [((r - 14) * math.cos(math.radians(u)) if abs(u) < 90 else 0, mid + (r - 14) * math.sin(math.radians(u))) for u in range(-90, 91, 6)], "rubber", 96)
    dice = random.Random(4)
    gaps = [(135, 4.6), (315, 4.6)]
    for low, high, n in ((-84, -58, 8), (-57, -31, 16), (-30, -5, 16), (5, 30, 16), (31, 57, 16), (58, 80, 8)):
        for i in range(n):
            a0, a1 = i * 360 / n + .8, (i + 1) * 360 / n - .8
            cell = "secondary" if low < 0 or low + high > 130 else "primary"
            if abs(low + high) < 40 and any(abs((a0 + a1) / 2 - g) < 13 for g, _ in gaps):
                g = min(gaps, key=lambda g: abs((a0 + a1) / 2 - g[0]))
                a0, a1 = (a0, min(a1, g[0] - 5)) if (a0 + a1) / 2 < g[0] else (max(a0, g[0] + 5), a1)
            skin(ball, low, high, a0, a1, cell, 0, 16, 2.5, 5)
            m, inset = (a0 + a1) / 2, (a1 - a0) * .16
            if dice.random() < .4 and n == 16:
                skin(ball, low + 4, high - 4, a0 + inset, a1 - inset, cell, 5, 3, 2, 4)
            for u in (low + 2, high - 2):
                for a in (a0 + inset * .5, a1 - inset * .5):
                    rr, zz = ball(u)
                    bolt(polar(rr, a, zz), polar(math.cos(math.radians(u)), a) + UP * math.sin(math.radians(u)), 3.2)
    for a0, a1 in sectors(gaps):  # the belt the legs hold it by
        skin(lambda u: (r, u), mid - 36, mid + 36, a0, a1, "steel", 10, 30, 3)
        skin(lambda u: (r, u), mid - 14, mid + 14, a0, a1, "secondary", 17, 8, 2)
    for i in range(8):
        a = i * 45 + 22.5
        top, foot = polar(r - 2, a, mid + 20), polar(r - 2, a, 66)
        rod(foot, top, 32, "secondary", 24)
        lathe(foot.x, foot.y, [(0, 60), (66, 60), (66, 76), (44, 92), (0, 92)], "steel", 24)
        lathe(foot.x, foot.y, [(0, mid - 44), (40, mid - 44), (40, mid + 44), (28, mid + 58), (0, mid + 58)], "primary", 24)
        b = a + 45
        if i % 2 == 1:  # braces, but not across a port
            for p, q in ((150, mid - 70), (mid - 70, 150)):
                rod(polar(r - 2, a, p), polar(r - 2, b, q), 6, "chrome", 8)
    for a, _ in gaps:  # straight, as the mod fills it by its height, on arms from the ball
        glass(r + 34, mid - 270, mid + 270, a)
        for h in (-225, 0, 225):
            near = math.sqrt(r * r - h * h) - 14
            put(lambda: (box(((near + r + 34) / 2, 0, mid + h), (r + 34 - near, 48, 18), "steel", 2), box((r + 20, 0, mid + h), (20, 82, 30), "steel", 2)), a)
    for a in (270, 90):
        skin(ball, 9, 27, a - 23, a + 23, "secondary", 9, 10, 2.5, 5)
        def on(t, u=18):
            b = a - math.degrees(t / (r * math.cos(math.radians(u))))
            n = polar(math.cos(math.radians(u)), b) + UP * math.sin(math.radians(u))
            return UP * mid + n * (r + 10.5), n, UP - n * n.z
        lettering("N2", 92, lambda t: on(t - 55))
        at, facing, up = on(107)
        stick("decal", "burst", at, facing, (108, 100), up)
    for a0, a1 in sectors(gaps):
        skin(ball, 32, 34.2, a0, a1, "steel", 8, 6, 1, 1)["paint"] = 0
        skin(ball, 30.6, 31.8, a0, a1, "chrome", 8, 6, 1, 1)
    # The deck on top, with its relief valves.
    z = mid + r - 14
    lathe(0, 0, [(0, z - 40), (170, z - 40), (170, z), (0, z)], "steel", 48)
    prism(cut(0, 0, 380, 380, 111), z - 4, z + 10, "steel", 2, 3)
    stick("panel", "tread", (0, 0, z + 10), UP, (250, 250), (0, 1, 0))
    rail(178, z + 10, 12)
    for a in (60, 180, 300):
        p = polar(80, a)
        lathe(p.x, p.y, [(0, z + 8), (34, z + 8), (34, z + 22), (18, z + 30), (18, z + 74), (28, z + 80), (28, z + 94), (0, z + 94)], "chrome" if a != 180 else "primary", 24)
    # A stair ladder from the ground, over the belt.
    ladder(r + 26, 70, mid + 40, 180 - 22.5 + 45, (mid,), 0)
    pts = [Vector((*polar(ball(u)[0] + 34, 202.5)[:2], ball(u)[1] + 34 * math.sin(math.radians(u)))) for u in range(4, 72, 4)]
    side = polar(1, 292.5)
    for p, q in zip(pts, pts[1:]):
        for s in (-24, 24):
            rod(p + side * s, q + side * s, 3.5, "amber", 8)
        rod(p - side * 24, p + side * 24, 2.4, "chrome", 6)
    lathe(0, 0, [(0, 300), (70, 300), (70, 380), (0, 380)], "chrome", 32)
    cabinet((400, -210, 66), 300)


BUILD = {"Small": small, "Large": large, "Silo": silo, "Multi": multi, "Oil": oil, "Fuel": fuel, "Water": water, "Gas": gas}
# name: direction, whether out, how far from the middle it ends, where its housing starts, and how far to the side (whole metres). In HyperstorageTank.cpp too.
PORTS = {"Small": [(270, False, 245, 60, 0), (90, True, 245, 60, 0)],
         "Large": [(a, out, 495, 200, 0) for a, out in ((270, False), (180, False), (90, True), (0, True))],
         "Silo": [(a, out, 795, 500, off) for a, out in ((270, False), (90, True)) for off in (-200, 200)] + [(0, True, 795, 500, 0)],
         "Multi": [(270 if sy < 0 else 90, False, 595, 400, 300 * (sx if sy < 0 else -sx)) for sx, sy in CORNERS]
         + [(0 if sx > 0 else 180, True, 595, 400, 300 * (sy if sx > 0 else -sy)) for sx, sy in CORNERS],
         "Fuel": [(a, out, 795, 420, off) for a, out in ((270, False), (90, True)) for off in (-200, 200)],
         "Water": [(a, a != 270, 595, 120, 0) for a in (270, 90, 0, 180)], "Gas": [(a, a != 270, 595, 120, 0) for a in (270, 90, 0, 180)]}
PORTS["Oil"] = PORTS["Silo"]


def glowing(name, rgb, strength):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    s = m.node_tree.nodes["Principled BSDF"]
    s.inputs["Base Color"].default_value = (*(c * .15 for c in linear(rgb)), 1)
    s.inputs["Emission Color"].default_value, s.inputs["Emission Strength"].default_value = (*linear(rgb), 1), strength
    return m


def stand(name, at=(0, 0, 0), pipes=600):
    before = meshes()
    BUILD[name]()
    made = meshes() - before
    size, height, *_ = TANKS[name]
    xs = [max(abs(v.co[i]) for o in made for v in o.data.vertices) for i in range(2)]
    top = max(v.co.z for o in made for v in o.data.vertices)
    print("SIZE", name, [round(x * 2) for x in xs], round(top), "triangles", sum(len(p.vertices) - 2 for o in made for p in o.data.polygons))
    if pipes:
        for a, _, _, _, off in PORTS[name]:
            def pipe():
                x0, x1 = size / 2, size / 2 + pipes
                rod((x0, off, PIPE), (x1, off, PIPE), 66, "grey", 32)
                for x in range(int(x0) + 6, int(x1), 200):
                    turned([lathe(0, 0, [(0, -6), (76, -6), (76, 6), (0, 6)], "steel", 32)], Matrix.Translation((x, off, PIPE)) @ Matrix.Rotation(math.pi / 2, 4, "Y"))
                for x in (x0 + pipes * .5,):
                    box((x, off, 52), (30, 100, 104), "steel", 3)
            put(pipe, a)
    made = meshes() - before
    turned(made, Matrix.Translation(at))
    for o in made:
        o["of"] = name
    return made


def finish(tiles):
    """Ground, light and the lit parts' colours."""
    box((0, 0, -60), (4e5, 4e5, 100), "floor", 0)
    preview_scene.light(tiles)
    ports = {out: glowing("port%d" % out, (40, 215, 255) if out else (40, 215, 255), 1.2) for out in (0, 1)}
    fluids = {(n, i): glowing("fluid %s %d" % (n, i), rgb, .75) for n, t in TANKS.items() for i, rgb in enumerate(MULTI if n == "Multi" else [t[2]])}
    paints = {key: glowing("paint %s %d" % key, m[1], 0) for key, m in ((k, (0, MULTI[k[1]] if k[0] == "Multi" else TANKS[k[0]][2])) for k in fluids)}
    for m in paints.values():  # paint, not light
        s = m.node_tree.nodes["Principled BSDF"]
        s.inputs["Base Color"].default_value, s.inputs["Roughness"].default_value = (*s.inputs["Emission Color"].default_value[:3], 1), .45
    for o in meshes():
        if o.get("paint") is not None:
            o.data.materials[0] = paints[o["of"], o["paint"]]
        elif o.get("fluid") is not None:
            o.data.materials[0] = fluids[o["of"], o["fluid"]] if (o["of"], o["fluid"]) in fluids else fluids[o["of"], 0]
        elif o.get("port") is not None:
            o.data.materials[0] = ports[int(o["port"])]


VIEWS = {"stair": (-1, .25, .55), "foot": (-.8, -1, .3), "": (.62, -1, .42), "back": (-.8, 1, .5), "Oil": (.75, -1, .8), "Fuel": (1.15, -1, .42), "Small": (.75, -1, .4)}
FAMILY = {"Small": (-2300, -1500), "Large": (-1250, -1300), "Multi": (100, -1300), "Gas": (1500, -1300), "Fuel": (2900, -1200),
          "Oil": (-2950, 700), "Silo": (-300, 1000), "Water": (1500, 900)}


def shoot(file, objects, view, width, samples, shape, lens=42, grow=1.06, aim=0.0):
    scene = bpy.context.scene
    camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    scene.collection.objects.link(camera)
    scene.camera, camera.data.lens, camera.data.clip_end = camera, lens, 1e5
    back = Vector(view).normalized()
    camera.rotation_euler = (-back).to_track_quat("-Z", "Y").to_euler()
    turn = camera.rotation_euler.to_quaternion().inverted()
    points = [turn @ v.co for o in objects for v in list(o.data.vertices)[::7]]
    hx = 18 / lens
    hy = hx * shape
    reach = lambda i, h: [max(s * p[i] + h * p.z for p in points) for s in (1, -1)]
    x, y = reach(0, hx), reach(1, hy)
    z = max(sum(x) / 2 / hx, sum(y) / 2 / hy) * 1.0
    at = Vector(((x[0] - x[1]) / 2, (y[0] - y[1]) / 2, z))
    middle = max(p.z for p in points)
    at.z = middle + (at.z - middle) * grow
    camera.location = turn.inverted() @ at
    scene.render.engine = "CYCLES"
    scene.cycles.samples, scene.cycles.use_denoising, scene.cycles.max_bounces, scene.cycles.sample_clamp_indirect = samples, False, 4, 3
    scene.view_settings.view_transform, scene.view_settings.look = "AgX", "AgX - Medium High Contrast"
    scene.render.resolution_x, scene.render.resolution_y = width, int(width * shape)
    scene.render.filepath = str(Path(file).resolve())
    bpy.ops.render.render(write_still=True)  # flop it (magick -flop): as every model here it is made mirrored for Unreal


GAUGES = {"Small": 318, "Large": 330, "Silo": 345, "Multi": 330, "Oil": 345, "Fuel": 313, "Water": 1600, "Gas": 578}  # where the bars start; in HyperstorageTank.cpp too


def drums(r, low, high, n=8, at=(0, 0)):
    """Crossed boxes that make an upright drum of 2n sides."""
    return [((*at, (low + high) / 2), (r * 2, r * 2 * math.tan(math.pi / 2 / n), high - low), 0, i * 180 / n) for i in range(n)]


def hoop(r0, r1, low, high, n=24):
    """Boxes round a ring."""
    r = (r0 + r1) / 2
    return [((*polar(r, i * 360 / n)[:2], (low + high) / 2), (r1 - r0, r1 * 2 * math.tan(math.pi / n), high - low), 0, i * 360 / n) for i in range(n)]


def solid(name):
    """Collision in Unreal's axes, as make-models.py's boxes: within a few cm of what shows."""
    size = TANKS[name][0]
    out = []
    if name != "Fuel":  # the plinth, its corners cut
        c = size * {"Small": .22, "Large": .2, "Multi": .14}.get(name, .2)
        top, w = {"Small": 58, "Silo": 76, "Oil": 76}.get(name, 66), size - 16
        out += [((0, 0, top / 2), (w, w - c * 2, top), 0, 0), ((0, 0, top / 2), (w - c * 2, w, top), 0, 0)]
        out += [((0, 0, top / 2), ((w - c) * math.sqrt(2), c * math.sqrt(2), top), 0, a) for a in (45, 135)]
    for a, _, reach, wall, off in PORTS[name]:
        at = Matrix.Rotation(math.radians(a), 3, "Z") @ Vector(((reach + wall) / 2 - 24, off, 0))
        out.append(((at.x, at.y, 181), (reach - wall - 48, 266, 274), 0, a))
        for low, high, wide, r0, r1 in ((87, 263, 176, reach - 60, reach), (300, 341, 150, reach - 100, reach - 48)):  # its collar, and the hood over it
            at = Matrix.Rotation(math.radians(a), 3, "Z") @ Vector(((r0 + r1) / 2, off, 0))
            out.append(((at.x, at.y, (low + high) / 2), (r1 - r0, wide, high - low), 0, a))
    if name in RIBS:
        r, deep, wide, low, high, angles = RIBS[name]
        turns = [(0, (0, 0))] if name != "Multi" else [(math.degrees(math.atan2(y, x)), (x * 272, y * 272)) for x, y in CORNERS]
        for turn, (x, y) in turns:
            for a in angles:
                at = polar(r + deep / 2, a + turn)
                out.append(((at[0] + x, at[1] + y, (low + high) / 2), (deep, wide, high - low), 0, (a + turn) % 360))
    for r, low, high, a in {"Small": [(190, 60, 505, 225)], "Large": [(422, 70, 1076, 225)], "Gas": [(506, 70, 870, 202.5)]}.get(name, ()):  # ladders: rungs and cage
        for r0, r1, wide, z0, z1 in ((r - 20, r + 43, 55, low, high + 90), (r + 30, r + 82, 70, low + 240, high + 40)):
            out.append(((*polar((r0 + r1) / 2, a)[:2], (z0 + z1) / 2), (r1 - r0, wide, z1 - z0), 0, a))
    for r, out_by, wide, low, high, angles in {"Large": [(387, 35, 40, 330, 960, (40, 50))], "Silo": [(655, 55, 56, 345, 1440, [a + s for a in (0, 90, 180, 270) for s in (-3.4, 3.4)])]}.get(name, ()):
        out += [((*polar(r + out_by / 2, a)[:2], (low + high) / 2), (out_by, wide, high - low), 0, a) for a in angles]  # pipes up the wall
    for x, y, z, a in {"Large": [(330, -330, 66, 315)], "Silo": [(565, -565, 76, 315)], "Oil": [(565, -565, 76, 315)], "Water": [(400, -210, 66, 300)], "Gas": [(400, -210, 66, 300)]}.get(name, ()):
        out.append(((x, y, z + 74), (64, 104, 148), 0, a))  # the control box
    if name == "Small":
        out += drums(196, 58, 540) + drums(228, 540, 562) + drums(150, 562, 600) + drums(70, 600, 630)
    elif name == "Large":
        out += drums(396, 66, 1046) + drums(462, 1046, 1078) + drums(330, 1078, 1130) + drums(108, 1130, 1238)
        out += [b for b in hoop(425, 456, 658, 706) if b[3] not in (135, 225, 315)]
    elif name == "Silo":
        out += drums(661, 76, 2090, 12) + drums(763, 2090, 2136, 12) + drums(560, 2136, 2190) + drums(345, 2190, 2290) + drums(300, 2290, 2408)
        out += [b for z in (925, 1505) for b in hoop(712, 755, z - 34, z + 34) if b[3] not in (45, 135, 225, 315)]
    elif name == "Multi":
        for x in (-272, 272):
            for y in (-272, 272):
                out += drums(234, 66, 1040, 8, (x, y)) + drums(263, 1040, 1064, 8, (x, y)) + drums(150, 1064, 1120, 4, (x, y)) + drums(70, 1120, 1198, 4, (x, y))
        out.append(((0, 0, 575), (330, 330, 1018), 0, 0))
    elif name == "Oil":  # you can climb its stair and stand on the roof
        r = OIL_WALL
        out += drums(r + 6, 76, 841, 12) + hoop(r - 26, r + 26, 841, 926, 48) + hoop(r - 120, r - 30, 836, 862) + stair_solid()
    elif name == "Fuel":
        z, r = 590, 336
        out += [((0, 0, z), (r * 2, 1150, r * 2 * math.tan(math.pi / 16)), i * 22.5, 0) for i in range(8)]
        out += [((0, 0, z), (r * 1.5, 1430, r * 1.5 * math.tan(math.pi / 8)), i * 45, 0) for i in range(4)]
        out += [((0, 0, 35), (850, 1550, 70), 0, 0), ((0, 0, 932), (190, 1130, 40), 0, 0)]
        out += [((0, y, 180), (790, 96, 240), 0, 0) for y in (-424, 424)]
        out += [((0, 0, z), (wide, long, wide), 0, 0) for wide, long in ((250, 1500), (140, 1562))]  # the ends' middles
        out += [((s * (r + 42), s * 240, z), (36, 72, 590), 0, 0) for s in (-1, 1)]  # the gauges
        out += [((s * 92, 0, 988), (8, 1130, 104), 0, 0) for s in (-1, 1)]  # the walkway's rails
    elif name == "Water":
        out += drums(244, 66, 388) + drums(106, 388, 1340, 4) + drums(300, 1330, 1420) + drums(440, 1420, 1560) + drums(588, 1560, 1577, 12) + drums(496, 1577, 2010, 12)
        out += drums(400, 2010, 2150) + drums(250, 2150, 2270) + drums(90, 2270, 2415)
        out += [((sx * (440 - 24 * i - 12), sy * (440 - 24 * i - 12), 66 + 475 * (i + .5)), (88, 88, 475), 0, 0) for i in range(3) for sx in (-1, 1) for sy in (-1, 1)]
    elif name == "Gas":
        out += drums(234, 66, 320)
        for up in range(-60, 61, 20):  # the ball: slabs that lean with it, so that what is put on one lies flat
            c, s, wide = math.cos(math.radians(up)), math.sin(math.radians(up)), 486 * 2 * math.tan(math.radians(10))
            out += [((*polar(466 * c, i * 22.5)[:2], 830 + 466 * s), (40, 2 * 486 * c * math.tan(math.pi / 16) + 8, wide), -up, i * 22.5) for i in range(16)]
        out += drums(190, 1290, 1306, 4) + [((*polar(478, i * 45 + 22.5)[:2], 450), (66, 66, 780), 0, i * 45 + 22.5) for i in range(8)]
    return out


# What a tank wears under another of its kind: half its base, that one's cut corner, the height the next stands at (HyperstorageTank.cpp too), how high and wide the
# frame is, and the tank's wall, with where an arm starts on it and where it turns upright. The Multi Tank's stands on posts between its four.
FRAMES = {"Small": (245, 108, 700, 44, 34, 214, 385, 505), "Large": (495, 198, 1300, 62, 66, 390, 790, 985),
          "Silo": (795, 318, 2500, 84, 104, 655, 1690, 1960), "Multi": (595, 167, 1300, 66, 72, None, None, None)}
ARMS = [i * 90 + s * 21 for i in range(4) for s in (-1, 1)]  # clear of the ribs, windows, pipes and ladder


def arm(name):
    """An arm's foot and knee, from the middle, and its width."""
    h, _, _, _, wide, r, foot, knee = FRAMES[name]
    return Vector((r + 6, 0, foot)), Vector(((h - wide / 2) / math.cos(math.radians(21)), 0, knee)), 62 * h / 795 + 6


def frame(name):
    """As the item Silo's ring, in the shape of the base that stands on it."""
    h, c, top, high, wide, r, *_ = FRAMES[name]
    low, k, side = top - high, h / 795, h - c

    def octagon(inset, z0, z1, cell):
        prism(cut(0, 0, 2 * (h - inset), 2 * (h - inset), c), z0, z1, cell, 2, 2.5, cut(0, 0, 2 * (h - wide), 2 * (h - wide), c - wide * .55))
    octagon(8 * k + 2, low + 6, top - 6, "secondary")
    octagon(0, low, low + 12, "steel")
    octagon(0, top - 14, top - 4, "steel")

    def edge():
        z, face = (low + top - 2) / 2, high - 30
        for s in (-1, 1):
            box((h - 6 * k, s * side * .62, z), (12, side * .66, face), "primary", 2)
            for d in (-.27, .27):
                bolt((h + 1, s * side * .62 + d * side, z), (1, 0, 0), max(2.4, 4.5 * k))
        stick("decal", "hazard", (h - 2 * k, 0, z), (1, 0, 0), (side * .5, face))
        box((h - wide / 2 - 8, 0, top - 4), (wide * .8, 150 * k, 8), "rubber", 2)
        # Across the corner, under the next one's feet.
        m, out, z = .6 * h, h - wide * .6, low + high * .5
        beam((out, 2 * m - out, z), (2 * m - out, out, z), 70 * k + 14, high * .62)
        box((m, m, top - 6), (110 * k + 20, 110 * k + 20, 8), "rubber", 2)

    def posts():
        for s in (-46, 46):
            box((h - 42, s, (66 + low) / 2), (48, 44, low - 66), "secondary", 4)
            box((h - 42, s, 96), (70, 62, 60), "steel", 4)
            box((h - 42, s, low - 24), (66, 60, 48), "steel", 4)
            for z0, z1 in ((420, 640), (700, 920)):
                box((h - 17, s, (z0 + z1) / 2), (6, 28, z1 - z0), "primary", 2)
        for z in (380, 670, 960):
            box((h - 42, 0, z), (40, 130, 34), "steel", 3)
            box((h - 160, 0, z), (240, 40, 30), "steel", 3)

    def bracket():
        foot, knee, w = arm(name)
        box((r + 10, 0, foot.z), (30 * k + 8, w * 1.7, w * 2.4), "steel", 4)
        for q in (-1, 1):
            for t in (-1, 1):
                bolt((r + 25 * k + 14, t * w * .6, foot.z + q * w * .85), (1, 0, 0), max(2.4, 5 * k))
        beam(foot, knee, w, w * .9, "secondary", 4)
        beam(foot.lerp(knee, .28), foot.lerp(knee, .8), w + 5, w * .9 + 5, "primary")
        box((knee.x, 0, (knee.z + low) / 2 - 6), (w * .82, w, low - knee.z + 24), "secondary", 4)
        box((knee.x, 0, low - w * .28), (w * 1.05, w * 1.3, w * .5), "steel", 3)
        box((knee.x, 0, knee.z), (w * 1.02, w * 1.2, w * .6), "steel", 3)
    for i in range(4):
        put(edge, i * 90)
        if name == "Multi":
            put(posts, i * 90)
    if name != "Multi":
        for a in ARMS:
            put(bracket, a)


def frame_boxes(name):
    h, c, top, high, wide, *_ = FRAMES[name]
    low, z, out = top - high, top - high / 2 - 2, []
    tall, m, reach = high - 4, .6 * h, h - wide * .6
    for a in range(0, 360, 90):
        turn = lambda x, y, z: (*(Matrix.Rotation(math.radians(a), 3, "Z") @ Vector((x, y, z))),)
        corner = h - c / 2 - wide / 2 / math.sqrt(2)
        out += [(turn(h - wide / 2, 0, z), (wide, 2 * (h - c), tall), 0, a), (turn(corner, corner, z), (wide, c * math.sqrt(2), tall), 0, a + 45),
                (turn(m, m, z), (high * .62, 2 * math.sqrt(2) * (reach - m), tall), 0, a + 45)]
        if name == "Multi":
            out += [(turn(h - 42, s, (66 + low) / 2), (48, 44, low - 66), 0, a) for s in (-46, 46)]
    if name != "Multi":
        foot, knee, w = arm(name)
        way = knee - foot
        for a in ARMS:
            turn = Matrix.Rotation(math.radians(a), 3, "Z")
            out += [((*(turn @ ((foot + knee) / 2)),), (w * .9, w, way.length), math.degrees(math.atan2(way.x, way.z)), a % 360),
                    ((*(turn @ Vector((knee.x, 0, (knee.z + low) / 2))),), (w * .82, w, low - knee.z), 0, a % 360)]
    return out


def matte():
    """Handrails in the yellow of the game's sheet of signs: the factory sheet's yellow is a lamp, and glows."""
    (x0, y0, x1, y1), (u0, v0, u1, v1) = mm.CELLS["amber"], (.398, .467, .477, .546)
    for o in meshes():
        if o.data.materials[0].name == "amber":
            for loop in o.data.uv_layers[0].data:
                x, y = loop.uv
                loop.uv = u0 + (x - x0) / (x1 - x0) * (u1 - u0), v0 + (y - y0) / (y1 - y0) * (v1 - v0)
            o.data.materials[0] = bpy.data.materials.get("decal") or bpy.data.materials.new("decal")


def export_all():
    check_stair(solid("Oil"))
    table_file = ROOT / "assets/models.json"
    data = json.loads(table_file.read_text())
    table = {name: row for name, row in data["models"].items() if not name.startswith(("Tank", "PortPipe"))}
    global EXPORTING
    EXPORTING = True
    glow = lambda o: o.data.materials[0].name == "glow"

    def lit(objects):
        for o in objects:
            o.data.materials[0] = bpy.data.materials.get("glow") or bpy.data.materials.new("glow")
        return objects
    for name, build in BUILD.items():
        mm.clear()
        build()
        matte()
        made = meshes()
        bars = [o for o in made if o.get("gauge")]
        for o in bars:
            assert abs(max(v.co.z for v in o.data.vertices) - o["top"]) < .1, name + ": a bar that is not full"
        band = [o for o in made if not o.get("gauge") and (o.get("paint") is not None or o.get("fluid") is not None)]
        mm.write("Tank" + name, [o for o in made if o not in bars and o not in band and not glow(o)], table, boxes=solid(name))
        if name == "Multi":
            bars, band = ([o for o in group if (o.get("paint") if o.get("paint") is not None else o.get("fluid")) == 0] for group in (bars, band))
        low = min(v.co.z for o in bars for v in o.data.vertices)
        assert abs(low - GAUGES[name]) < .1, "%s: the bars start at %.1f" % (name, low)
        mm.write("Tank" + name + "Gauge", turned(bars, Matrix.Translation((0, 0, -GAUGES[name]))), table, boxes=[])
        if band:
            mm.write("Tank" + name + "Band", lit(band), table, boxes=[])
    for name in FRAMES:
        mm.clear()
        frame(name)
        mm.write("Tank" + name + "Frame", list(meshes()), table, boxes=frame_boxes(name))
    for name, out in (("PortPipeIn", False), ("PortPipeOut", True)):
        mm.clear()
        port(0, -120, 0, out)
        mm.write(name, [o for o in meshes() if glow(o)], table, boxes=[])
    data["models"] = table
    data["lights"]["Fluid"] = [22, 22, 22]  # the mod colours it as the fluid
    for kind, rgba in (("BC", (22, 22, 22, 255)), ("Refl", (0, 128, 255, 255)), ("AOMasks", (255, 0, 0, 255)), ("N", (128, 128, 255, 255))):
        flat_texture(ROOT / "assets" / ("T_HyperstorageLightFluid_%s.png" % kind), rgba)
    table_file.write_text(json.dumps(data, indent=1) + "\n")


def icon(name, files=None, stacked=False):
    """As the containers' icons, with the tank's fluid in its colour. Stacked: one on another, with the frame between."""
    def model(_):
        BUILD[name]()
        if stacked:
            low = meshes()
            BUILD[name]()
            turned(meshes() - low, Matrix.Translation((0, 0, FRAMES[name][2])))
            frame(name)
        matte()
        for o in meshes():
            if o.get("paint") is not None or o.get("fluid") is not None:
                key = o["paint"] if o.get("paint") is not None else o["fluid"]
                rgb = MULTI[key] if name == "Multi" else TANKS[name][2]
                o.data.materials[0] = glowing("paint" if o.get("paint") is not None else "fluid", rgb, 1)
        return meshes()
    plain, preview_scene.material = preview_scene.material, lambda used: None if used.startswith(("paint", "fluid")) else plain(used)
    mm.model = model
    mm.icon(name, files or {size: "assets/icons/T_HyperstorageTank%s_%d.png" % (name, size) for size in (512, 256)})
    preview_scene.material = plain


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    if args[0] == "export":
        return export_all()
    if args[0] == "icons":
        for name in args[1:] or BUILD:
            mm.clear()
            icon(name)
        return
    if args[0] == "stacked":  # for stacking-tanks.png
        for name in args[1:] or FRAMES:
            mm.clear()
            icon(name, {1100: "docs/media/render-stacked%s.png" % name.lower()}, True)
        return
    folder, width, samples, *names = args
    mm.clear()
    for each in names or BUILD:
        name, _, view = each.partition(":")
        mm.clear()
        for m in list(bpy.data.materials):
            bpy.data.materials.remove(m)
        if name == "family":
            made = [o for n, at in FAMILY.items() for o in stand(n, (*at, 0), 0)]
            preview_scene.pioneer(-1900, -1900, .3)
            finish(9)
            shoot("%s/family.png" % folder, made, (.12, -1, .36), int(width), int(samples), .52, 38, 1.03)
            continue
        made = stand(name)
        body = [o for o in made if max(abs(v.co[i]) for v in o.data.vertices for i in (0, 1)) < TANKS[name][0] / 2 + 60]
        half = TANKS[name][0] / 2
        old = meshes()
        preview_scene.pioneer(TANKS[name][0] / 2 + 130 if name != "Fuel" else 600, -half * .55, .6)
        body += meshes() - old
        finish(5)
        shoot("%s/%s%s.png" % (folder, name.lower(), "-" + view if view else ""), body, VIEWS[view or (name if name in VIEWS else "")], int(width), int(samples), .9)


if __name__ == "__main__":
    main()
