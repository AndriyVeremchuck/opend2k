# Desert decorations

Run from the repository root with Python, NumPy, SciPy, Pillow and Numba. This offline tool reads the OpenD2K Reimagined and redesign model packs. The staged props have no dependency on the donor models at runtime. Use a fresh output directory to keep the previous version available for review.

```sh
python3 tools/models/desert_props/build.py --packs artpacks \
  --out /path/to/stage/models/props --review /path/to/local-review
python3 tools/models/desert_props/check.py /path/to/stage/models/props
```

For one asset, append `--only carcass_ribbed` to the build command. The check expects the entire set. A build writes a near GLB, a simplified `_lod1.glb` and an RGBA PNG per prop. The engine selects the prop by filename. The decoration renderer in the initial integration uses the near mesh at every distance.

To try the set with the decoration renderer, set `D2K_PROPS_DIR` to the directory containing the GLBs and PNGs and launch the game with `--decor-props on`. Use a build with the five-by-two crashed frigate placement for H4V1. The engine handles placement, yaw, scale and terrain replacement. Keep review files outside art packs.

## Geometry and lighting

- Model recipes in `build.py` work in cells with east, south and height axes. `geometry.py` exports east, up and south, with the ground at zero and the anchor at the footprint centre.
- Salvaged meshes use the OpenD2K model transforms and sample their colour atlases. Reduced meshes can borrow the full model's atlas. Team markings and lights are inactive on these ruins.
- `bake.py` rasterizes the same mesh from above, with a north-west light and a translucent ground shadow. Sprites have 64 pixels per cell and half a cell of padding on each side.
- Keep low debris in the traffic lanes. Inspect O6V2 for the worm, A8V1 for the Outpost, A3V2 for the wrecks and H4V1 for the frigate in both Enhanced and 3D.
