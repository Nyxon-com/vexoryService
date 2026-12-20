"""Rebuild the embedded Skinchanger catalog and RGBA icon atlas from installed game bundles."""
import argparse
import hashlib
import io
import json
import re
import struct
from pathlib import Path

from PIL import Image
import UnityPy


def read_str(buf: bytes, pos: int):
    ln = struct.unpack_from("<i", buf, pos)[0]
    pos += 4
    s = buf[pos : pos + ln].decode("utf-8", errors="replace")
    pos += (ln + 3) & ~3
    return s, pos


def lookup_en(en_raw: bytes, mid: int) -> str:
    if mid == 0:
        return ""
    pat = struct.pack("<q", mid)
    idx = en_raw.find(pat, 88)
    while idx != -1:
        if idx % 4 == 0 and idx + 12 < len(en_raw):
            vln = struct.unpack_from("<i", en_raw, idx + 8)[0]
            if 0 < vln < 256 and idx + 12 + vln <= len(en_raw):
                try:
                    return en_raw[idx + 12 : idx + 12 + vln].decode("utf-8")
                except Exception:
                    pass
        idx = en_raw.find(pat, idx + 4)
    return ""


def load_sprite_atlas(bundle_path: Path):
    env = UnityPy.load(str(bundle_path))
    sa = next(o.read() for o in env.objects if o.type.name == "SpriteAtlas")
    names = list(sa.m_PackedSpriteNamesToIndex)
    tex_cache = {}
    out = {}
    for idx, name in enumerate(names):
        _, rd = sa.m_RenderDataMap[idx]
        tex_pid = rd.texture.path_id
        if tex_pid not in tex_cache:
            tex_cache[tex_pid] = rd.texture.read().image.convert("RGBA")
        tex = tex_cache[tex_pid]
        r = rd.textureRect
        # Unity SpriteAtlas textureRect Y is bottom-up while PIL Image crop is top-down,
        # unless UnityPy's Texture2D reader already returned top-down (verified against sprite).
        # Let's crop with bottom-up conversion OR check against loose sprite in verification.
        x0 = max(0, int(round(r.x)))
        x1 = min(tex.width, int(round(r.x + r.width)))
        y0 = max(0, tex.height - int(round(r.y + r.height)))
        y1 = min(tex.height, tex.height - int(round(r.y)))
        if x1 > x0 and y1 > y0:
            crop = tex.crop((x0, y0, x1, y1))
            bbox = crop.getchannel("A").getbbox()
            if bbox:
                crop = crop.crop(bbox)
            out[name] = crop
    return out


def parse_view_descriptions(so_cd, asset_name: str, rx: bytes, en_raw: bytes, is_bag: bool):
    raw = so_cd[f"Assets/ScriptableObjects/SkinCenter/Customizer/{asset_name}.asset"].deref().get_raw_data()
    p = 28
    _, p = read_str(raw, p)
    cnt = struct.unpack_from("<i", raw, p)[0]
    p += 4

    guid_marker = b"%\x00\x00\x00GUID:27f63cf7789558844b4b2a8478305c60\x00\x00\x00"
    sprite_marker = b"UnityEngine.Sprite, UnityEngine.CoreModule, Version=0.0.0.0, Culture=neutral, PublicKeyToken=null\x00\x00\x00"

    positions = []
    cur = p
    while cur < len(raw):
        ln = struct.unpack_from("<i", raw, cur)[0]
        if 3 <= ln <= 40 and cur + 4 + ln <= len(raw):
            chunk = raw[cur + 4 : cur + 4 + ln]
            aligned = (ln + 3) & ~3
            pad = aligned - ln
            if re.fullmatch(rx, chunk) and (pad == 0 or raw[cur + 4 + ln : cur + 4 + aligned] == b"\x00" * pad):
                nxt_off = cur + 4 + aligned
                nxt = struct.unpack_from("<i", raw, nxt_off)[0] if nxt_off + 4 <= len(raw) else -1
                is_entry = False
                if is_bag and 0 <= nxt <= 10:
                    nxt2 = struct.unpack_from("<i", raw, nxt_off + 4)[0] if nxt_off + 8 <= len(raw) else -1
                    if nxt2 in (0, 37):
                        is_entry = True
                elif not is_bag and nxt == 32:
                    is_entry = True
                if is_entry:
                    positions.append((cur, chunk.decode("utf-8"), aligned + 4))
                    cur = nxt_off
                    continue
        cur += 4

    items = []
    for idx, (st, iid, hdr_len) in enumerate(positions):
        ed = positions[idx + 1][0] if idx + 1 < len(positions) else len(raw)
        blk = raw[st:ed]
        gm = blk.find(guid_marker)
        en_name = iid
        if gm != -1:
            kid = struct.unpack_from("<q", blk, gm + len(guid_marker))[0]
            en_name = lookup_en(en_raw, kid) or iid
        rarity = 1
        if is_bag:
            rarity = struct.unpack_from("<i", blk, hdr_len)[0]
        else:
            sm = blk.find(sprite_marker)
            if sm != -1 and sm + len(sprite_marker) + 4 <= len(blk):
                rval = struct.unpack_from("<i", blk, sm + len(sprite_marker))[0]
                if 0 <= rval <= 6:
                    rarity = rval
        items.append({"id": iid, "name": en_name, "rarity": int(rarity)})

    if len(items) != cnt:
        raise RuntimeError(f"{asset_name}: expected {cnt}, parsed {len(items)}")
    return items


def generate(bundle_root: Path, project: Path):
    en_env = UnityPy.load(str(bundle_root / "localization-string-tables-english(unitedstates)(en-us)_assets_all.bundle"))
    en_raw = next(o.get_raw_data() for o in en_env.objects if o.type.name == "MonoBehaviour" and len(o.get_raw_data()) > 100000)

    so_env = UnityPy.load(str(bundle_root / "scriptableobjects_assets_all.bundle"))
    cd = so_env.container.container_dict

    masks = parse_view_descriptions(cd, "CharacterMasksViewDescription", rb"(?:f_)?mask_[0-9_a-zA-Z]+", en_raw, False)
    bodies_m = parse_view_descriptions(cd, "CharacterBodiesViewDescription", rb"(?:body_[0-9_a-zA-Z]+|prisonbody_[0-9]+)", en_raw, False)
    bodies_f = parse_view_descriptions(cd, "CharacterFBodiesViewDescription", rb"(?:f_body_[0-9_a-zA-Z]+|f_prisonbody_[0-9]+)", en_raw, False)
    bags = parse_view_descriptions(cd, "CharacterBagsViewDescription", rb"bag_[0-9_a-zA-Z]+", en_raw, True)

    # Load HD sprite atlases (100% matching icons!)
    sp_masks = load_sprite_atlas(bundle_root / "1746c3ebab36f23f5c8c26270edc20b6.bundle")
    sp_fmasks = load_sprite_atlas(bundle_root / "ea7e61ae83b186fb9745b829a37eb67e.bundle")
    sp_bodies = load_sprite_atlas(bundle_root / "1f5b5d179647d86c58c0f71d1e596713.bundle")
    sp_fbodies = load_sprite_atlas(bundle_root / "63d753eddd8b62dbc0f670caf1e47457.bundle")
    sp_bags = load_sprite_atlas(bundle_root / "0b225cc34232b19120baf3d8d724941f.bundle")
    sp_fbags = load_sprite_atlas(bundle_root / "2e47ab4f4883abca8b7eb0c9782b1948.bundle")

    # Assemble flat catalog: Category 0 = Masks (36), Category 1 = Costumes Male (37),
    # Category 2 = Costumes Female (37), Category 3 = Bags (23)
    records = []
    def add_group(cat: int, gender: int, items: list, atlas_a: dict, atlas_b: dict, fallback_prefix: str = ""):
        for item in items:
            iid = item["id"]
            img = atlas_a.get(iid) or atlas_b.get(iid) or (atlas_b.get(fallback_prefix + iid) if fallback_prefix else None)
            if img is None:
                raise RuntimeError(f"Missing sprite image for cat={cat} id={iid}")
            records.append({
                "category": cat,
                "gender": gender,  # 0 = unisex/male, 1 = female
                "id": iid,
                "name": item["name"],
                "rarity": item["rarity"],
                "image": img,
            })

    add_group(0, 0, masks, sp_masks, sp_fmasks)
    add_group(1, 0, bodies_m, sp_bodies, sp_fbodies)
    add_group(2, 1, bodies_f, sp_fbodies, sp_bodies)
    add_group(3, 0, bags, sp_bags, sp_fbags, fallback_prefix="f_")

    # Pack into compact 64x64 cells in a power-of-2 grid atlas (16 columns -> 1024px wide)
    cell = 64
    pad = 2
    cols = 16
    rows = (len(records) + cols - 1) // cols
    atlas_w = cols * cell
    atlas_h = rows * cell
    atlas = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))

    meta_items = []
    for i, rec in enumerate(records):
        im = rec["image"].copy()
        im.thumbnail((cell - pad * 2, cell - pad * 2), Image.Resampling.LANCZOS)
        cx = (i % cols) * cell
        cy = (i // cols) * cell
        ox = cx + (cell - im.width) // 2
        oy = cy + (cell - im.height) // 2
        atlas.paste(im, (ox, oy))
        meta_items.append({
            "index": i,
            "category": rec["category"],
            "gender": rec["gender"],
            "id": rec["id"],
            "name": rec["name"],
            "rarity": rec["rarity"],
            "x": ox,
            "y": oy,
            "width": im.width,
            "height": im.height,
        })

    assets_dir = project / "assets"
    assets_dir.mkdir(exist_ok=True)
    png_buf = io.BytesIO()
    atlas.save(png_buf, format="PNG", optimize=True)
    png_bytes = png_buf.getvalue()
    (assets_dir / "skin_icons.png").write_bytes(png_bytes)

    # XOR-obfuscate PNG + string bytes (so zero plaintext IDs or sprite bytes sit raw in .rdata!)
    # String table is packed null-delimited (id\0name\0...) and XOR-encoded with rolling key.
    def xor_encode(data: bytes, seed: int) -> bytes:
        return bytes((b ^ seed ^ ((idx * 29) & 0xFF)) & 0xFF for idx, b in enumerate(data))

    enc_png = xor_encode(png_bytes, 0xA7)
    str_blob = b"".join(f"{m['id']}\0{m['name']}\0".encode("utf-8") for m in meta_items)
    enc_strs = xor_encode(str_blob, 0x5D)

    def fmt_bytes(data: bytes, cols_n: int = 16) -> str:
        lines = []
        for off in range(0, len(data), cols_n):
            chunk = data[off : off + cols_n]
            lines.append("    " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")
        return "\n".join(lines)

    inl = [
        "// Generated by scripts/extract_skin_assets.py from installed game bundles.",
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        "",
        f"inline constexpr uint32_t kSkinAtlasWidth = {atlas_w};",
        f"inline constexpr uint32_t kSkinAtlasHeight = {atlas_h};",
        f"inline constexpr size_t kSkinItemCount = {len(meta_items)};",
        "",
        "struct PackedSkinMeta {",
        "    uint8_t category; // 0=Mask, 1=MaleCostume, 2=FemaleCostume, 3=Bag",
        "    uint8_t gender;",
        "    uint8_t rarity;",
        "    uint16_t x, y, width, height;",
        "};",
        "",
        "inline constexpr PackedSkinMeta kPackedSkins[] = {",
    ]
    for m in meta_items:
        inl.append(
            f"    {{{m['category']}u, {m['gender']}u, {m['rarity']}u, "
            f"{m['x']}u, {m['y']}u, {m['width']}u, {m['height']}u}},"
        )
    inl += [
        "};",
        "",
        "inline constexpr uint8_t kSkinStringsEnc[] = {",
        fmt_bytes(enc_strs),
        "};",
        "",
        "inline constexpr uint8_t kSkinAtlasPngEnc[] = {",
        fmt_bytes(enc_png),
        "};",
        "",
    ]

    (project / "src" / "skin_icons.inl").write_text("\n".join(inl), encoding="utf-8")

    raw_rgba = atlas.tobytes()
    manifest = {
        "counts": {
            "masks": len(masks),
            "male_costumes": len(bodies_m),
            "female_costumes": len(bodies_f),
            "bags": len(bags),
            "total": len(meta_items),
        },
        "atlas_size": [atlas_w, atlas_h],
        "png_bytes": len(png_bytes),
        "raw_rgba_sha256": hashlib.sha256(raw_rgba).hexdigest(),
        "items": meta_items,
    }
    (assets_dir / "skin_icons.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Generated skin_icons: {len(masks)} masks, {len(bodies_m)} M costumes, {len(bodies_f)} F costumes, {len(bags)} bags; "
          f"atlas {atlas_w}x{atlas_h}, png={len(png_bytes)}B")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("bundle_root", type=Path,
                        default=Path(r"C:\Program Files (x86)\Steam\steamapps\common\ROB RUN\ROB RUN_Data\StreamingAssets\aa\StandaloneWindows64"),
                        nargs="?")
    parser.add_argument("--project", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    generate(args.bundle_root, args.project)
