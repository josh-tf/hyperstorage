"""blender -b <scene.blend> --python scripts/render-preview.py -- <out dir> <width> <samples> <shot ...>: pictures of the preview scene (Cycles)."""
import sys
from pathlib import Path

import bpy
from mathutils import Vector

# shot: camera, target, lens (mm), height / width
SHOTS = {"hero": ((-1900, -2150, 620), (0, -120, 300), 38, .56), "port": ((-870, -1010, 235), (-565, -430, 205), 34, .75),
         "side": ((-1500, 260, 215), (-800, -60, 200), 30, .6), "back": ((1900, 2250, 1150), (20, 120, 300), 40, .56),
         "vaultface": ((-60, -1560, 560), (400, -440, 390), 30, .75), "roof": ((-1300, -900, 1050), (-560, -40, 330), 40, .66),
         "family": ((-1700, -6600, 2700), (-170, 0, 330), 36, .54), "family-back": ((2600, 6000, 2500), (0, 0, 430), 34, .5)}
out, width, samples, *names = sys.argv[sys.argv.index("--") + 1:]
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples, scene.cycles.use_denoising, scene.cycles.max_bounces = int(samples), False, 4  # Debian's Blender has no denoiser
scene.cycles.sample_clamp_indirect = 3
scene.view_settings.view_transform, scene.view_settings.look = "AgX", "AgX - Medium High Contrast"
camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
camera.data.clip_end = 1e5
scene.collection.objects.link(camera)
scene.camera = camera
for name in names:
    at, to, lens, shape = SHOTS[name]
    camera.location, camera.data.lens = at, lens
    camera.rotation_euler = (Vector(to) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    scene.render.resolution_x, scene.render.resolution_y = int(width), int(int(width) * shape)
    scene.render.filepath = str(Path(out).resolve() / ("detail-%s.png" % name))
    bpy.ops.render.render(write_still=True)
