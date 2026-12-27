# Models and icons

The shapes are all our own work, built by `scripts/make-models.py`. They wear the game's own materials. The meshes, light textures, icons and `models.json` (sizes and collision boxes) are in `assets/`, so a build needs nothing else.

To rebuild them (Blender 4.3, headless; it needs the parts kit in `../tools/blender-parts`, which is not in this repo):

```bash
blender -b --factory-startup --python scripts/make-models.py -- export
../tools/asset-export/export.sh vanilla Buildable/Factory/StorageContainerMk1    # the game's textures, for pictures only
blender -b --factory-startup --python scripts/make-models.py -- icons            # or only some: icons Silo Vault
```

The pictures in `docs/media` are rendered from a lit scene:

```bash
blender -b --factory-startup --python scripts/make-models.py -- family family.blend
blender -b family.blend --python scripts/render-preview.py -- <folder> 1920 64 family
scripts/denoise.sh <in.png> <out.png>
magick <out.png> -flop <final.png>
```

`scene` in place of `family` gives the Standard and the Vault with belts (shots `hero`, `port`, `side`, `back`, `vaultface`, `roof`). `denoise.sh` needs Open Image Denoise in the toolchain folder. The flip is because the game shows a model as the mirror image of what Blender does, lettering included. The names on `lineup.png` were added afterwards.

The banner, the logo and the mod's own icon, which is drawn from `assets/icon128.svg`:

```bash
blender -b --factory-startup --python scripts/make-models.py -- renders    # then trim: magick mogrify -trim +repage docs/media/render-*.png
node scripts/make-banner.mjs
magick -background none -density 384 assets/icon128.svg -resize 128x128 PNG32:Hyperstorage/Resources/Icon128.png
```

- **Axes:** cm, base at z 0, inputs at -Y, outputs at +Y, the side port at +X.
- **A size is a row** in `SIZES`; its shell, bays, ports, gauges and collision follow from it.
- **Slots:** `factory` is the game's shared paint. `decal` is its printed markings (`DecalColor_Masked`: logos, signs, hazard tape) and `panel` its pressed relief (`Decal_Normal`: hatches, slats, tread plate). `stick` puts one of the pictures in `SHEETS` on a surface. Those textures stay in the game: neither the mod nor this repo holds them.
- **Collision** is made of boxes that follow what shows (`boxes`), because monitors are placed on it. Change the shape and the boxes together.
- **Icons** use the camera and light of the game's own building icons.

`make-assets.py` imports everything during a build.
