# Weapon icon provenance

`weapon_icons.png` contains 17 default-skin weapon sprites extracted from the installed game's Unity SpriteAtlas. `../src/weapon_icons.inl` embeds the atlas pixels and English display names used by the overlay. Verified Mk tiers share the corresponding weapon-family icon and carry separate numeric tier metadata.

Source bundle filenames, their SHA-256 hashes, sprite rectangles, localization keys, atlas hash, and exact prefab evidence are recorded in [`weapon_icons.json`](weapon_icons.json). The three art/localization sources are:

- `ui-spriteatlas_assets_weaponsspriteatlas_4k.bundle`
- `localization-assets-shared_assets_all.bundle`
- `localization-string-tables-english(unitedstates)(en-us)_assets_all.bundle`

The extractor also opens each matching `weapon-<family>_assets_all.bundle` and accepts only exact `<family>_M1.prefab`, `_M2.prefab`, or `_M3.prefab` container paths. `SkinCenter_` and `_T` skin prefabs do not create weapon tiers. This installed build proves 46 Mk variants: 13 families have Mk1/Mk2/Mk3; DP-9, LBR44, and Vulture50 have Mk1/Mk2; LMG has Mk2 only. Unknown or absent tier suffixes receive no inferred icon or tier.

For example, `weapon-kl545_assets_all.bundle` contains `Assets/Content/Equipment/Weapons/Kl545/Kl545_M1.prefab`, `Kl545_M2.prefab`, and `Kl545_M3.prefab`. The UI atlas instead contains `kl_545_s_0` through `kl_545_s_15`; other families have differing sprite counts. Those numbered sprite variants have no verified Mk-to-sprite mapping, so `_s_1` and `_s_2` are not presented as Mk2 and Mk3. The actual default family art is used for every proven tier.

Exact localized tier names are retained when available. Where only the localized family name exists, the display name combines it with the Mk number proven by the prefab path; the manifest marks this derivation. `baseName` retains the family label for a separate Mk badge. No distinct tier art is invented.

The compact equipment row renders the family icon and `baseName` with a separate `MK I`, `MK II`, or `MK III` marker from verified `tier` metadata. Full `name` metadata retains the localized or proven-tier display name. `espWeaponIcon`, `espWeaponName`, and `espWeaponTier` independently control the three row components; `espWeaponScale` controls icon sizing. Enabled, recognized icons remain visible on small targets. Crowded equipment text yields to a compact icon placed nearby, with an anchor fallback if the nearby slots are occupied. Rows are clamped to the viewport.

Menu and renderer previews use synthetic character snapshots with supported weapon IDs. The preview artwork is real extracted family art, but the depicted player equipment is fixture data and does not establish live-game weapon-reading correctness. Build and test results are reported separately.

Regenerate from a local directory containing those bundles and the matching weapon-family bundles, with Python packages `UnityPy` and `Pillow` installed:

```powershell
python .\scripts\extract_weapon_icons.py "C:\path\to\installed\bundles" --project .
```

Run that command from the `RobRunInternal` project directory. The input directory is installation dependent; the script does not download assets. It rewrites the PNG, JSON manifest, and embedded `.inl` together.

The source assets belong to their respective rights holders. Redistribution and commercial rights have not been verified. The extraction manifest records provenance, not a license or permission to sell these assets.
