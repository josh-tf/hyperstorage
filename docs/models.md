# Models and icons

All our own work, built by `scripts/make-models.py` in the game's factory material. The meshes, light textures, icons and `models.json` (sizes and collision boxes) are in `assets/`, so a build needs nothing else.

To rebuild them (Blender 4.3, headless; it needs the parts kit in `../tools/blender-parts`, which is not in this repo):

```bash
blender -b --factory-startup --python scripts/make-models.py -- export
blender -b --factory-startup --python scripts/make-models.py -- icons            # or only some: icons Silo Vault
```

The pictures in `docs/media` are rendered from a lit scene:

```bash
blender -b --factory-startup --python scripts/make-models.py -- family family.blend
blender -b family.blend --python scripts/render-preview.py -- <folder> 1920 64 family
scripts/denoise.sh <in.png> <out.png>
```

`scene` in place of `family` gives the Standard and the Vault with belts (shots `hero`, `port`, `side`, `back`, `vaultface`, `roof`). `denoise.sh` needs Open Image Denoise in the toolchain folder. The names on `lineup.png` were added afterwards.

- **Axes:** cm, base at z 0, inputs at -Y, outputs at +Y, the side port at +X.
- **A size is a row** in `SIZES`; its shell, bays, ports, gauges and collision follow from it.
- **Collision** is made of boxes that follow what shows (`boxes`), because monitors are placed on it. Change the shape and the boxes together.
- **Icons** use the camera and light of the game's own building icons.

`make-assets.py` imports everything during a build.
