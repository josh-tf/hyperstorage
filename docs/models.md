# Models and icons

The shapes are all our own work, built by `scripts/make-models.py`. They wear the game's own materials. The meshes, light textures, icons and `models.json` (sizes and collision boxes) are in `assets/`, so a build needs nothing else.

To rebuild them (Blender 4.3, headless; it needs the parts kit in `../tools/blender-parts`, which is not in this repo):

```bash
blender -b --factory-startup --python scripts/make-models.py -- export
../tools/asset-export/export.sh vanilla Buildable/Factory/StorageContainerMk1    # the game's textures, for pictures only
blender -b --factory-startup --python scripts/make-models.py -- icons            # or only some: icons Silo Vault
```

The fluid tanks are `scripts/tanks.py`, from the same parts. Its `export` replaces only the tanks' files and rows:

```bash
blender -b --factory-startup --python scripts/tanks.py -- export
blender -b --factory-startup --python scripts/tanks.py -- icons                  # or only some: icons Oil Fuel
blender -b --factory-startup --python scripts/tanks.py -- <folder> 1600 64 family   # a picture of all eight, or name one
```

`PORTS` and `GAUGES` there are also in `HyperstorageTank.cpp`: change both.

For a look at the models in a lit scene, with belts:

```bash
blender -b --factory-startup --python scripts/make-models.py -- scene scene.blend
blender -b scene.blend --python scripts/render-preview.py -- <folder> 1920 64 hero
scripts/denoise.sh <in.png> <out.png>
magick <out.png> -flop <final.png>
```

That is the Standard and the Vault (other shots: `port`, `side`, `back`, `vaultface`, `roof`). `family` in place of both `scene` and `hero` gives all eight sizes. `denoise.sh` needs Open Image Denoise in the toolchain folder. The flip is because the game shows a model as the mirror image of what Blender does, lettering included.

The banner, the two lineups, the logo and the mod's own icon, which is drawn from `assets/icon128.svg`:

```bash
blender -b --factory-startup --python scripts/make-models.py -- renders    # then trim: magick mogrify -trim +repage docs/media/render-*.png
node scripts/make-banner.mjs
magick -background none -density 384 assets/icon128.svg -resize 128x128 PNG32:Hyperstorage/Resources/Icon128.png
```

The wiki's pictures (`docs/wiki/images/`): the containers at work among the game's own belts and items, the fluid diagrams, and the windows, which `Private/Tests/HyperstorageWikiCaptureTest.cpp` draws in the editor (its head says how). Replace `docs/media/rules.png` with `ui-rules-sorter.png` when the window changes.

```bash
GAME=<asset export, see ../tools/blender-parts/game_scene.py> blender -b --factory-startup --python scripts/wiki-pictures.py -- <folder> 1600 48    # then denoise.sh and magick -flop
ICONS=<folder of IconDesc_*_256.png> node scripts/wiki-diagrams.mjs
```

- **Axes:** cm, base at z 0, inputs at -Y, outputs at +Y, the side port at +X.
- **A size is a row** in `SIZES`; its shell, bays, ports, gauges and collision follow from it.
- **Slots:** `factory` is the game's shared paint. `decal` is its printed markings (`DecalColor_Masked`: logos, signs, hazard tape) and `panel` its pressed relief (`Decal_Normal`: hatches, slats, tread plate). `stick` puts one of the pictures in `SHEETS` on a surface. Those textures stay in the game: neither the mod nor this repo holds them.
- **Collision** is made of boxes that follow what shows (`boxes`), because monitors are placed on it. Change the shape and the boxes together.
- **Icons** use the camera and light of the game's own building icons.

`make-assets.py` imports everything during a build.
