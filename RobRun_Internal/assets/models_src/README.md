# Character model sources

Extracted from the two zips supplied for the Models page:

- `garam/` from `garamararam-3d-model-free.zip`: `source/Garamraman.fbx` (two figures, Garam and Ramar) and its 2048 px base-colour/normal/roughness/metallic/AO textures. The bake keeps the Garam figure only; the companion Ramar figure is dropped so the in-game tab renders a single character.
- `sahur/` from `tung-tung-tung-sahur.zip`: `source/tung tung tung sahur.fbx` and `textures/shaded.png`.

`scripts/bake_character_models.py` parses the binary FBX files, drops the untextured glass shell materials and drops Garam's companion Ramar figure, triangulates, welds and normalizes each model to metres (feet at y=0, centred on x/z, facing +Z), resizes the base-colour textures to 1024 px JPEG (for Sahur, first pre-blurring radius 6 and collapsing the source's mosaic blocks through a 192 px rebuild plus unsharp pass so the in-game close-up is smooth), and writes `src/character_models_data.inl` plus software previews in `build/models-preview/`.

```
python scripts\bake_character_models.py
```

The models and textures belong to their respective authors; check the original zip licences before redistributing.
