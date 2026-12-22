"""Extract Inventory Item, Cargo, Building, and Vehicle catalogs + PNG atlases."""
import argparse
import re
import struct
from pathlib import Path

from PIL import Image
import UnityPy

XOR_STR_BASE = 0x5E
XOR_STR_STEP = 17
XOR_PNG_BASE = 0xA7
XOR_PNG_STEP = 29

LOC_GUID_MARKER = b"%\x00\x00\x00GUID:27f63cf7789558844b4b2a8478305c60\x00\x00\x00"


def xor_encode(data: bytes, base: int, step: int) -> bytes:
    return bytes(b ^ ((base + i * step) & 0xFF) for i, b in enumerate(data))


def lookup_en(en_raw: bytes, mid: int) -> str:
    if mid == 0:
        return ""
    pat = struct.pack("<q", mid)
    idx = en_raw.find(pat, 80)
    while idx != -1:
        if idx % 4 == 0 and idx + 12 < len(en_raw):
            vln = struct.unpack_from("<i", en_raw, idx + 8)[0]
            if 0 < vln < 512 and idx + 12 + vln <= len(en_raw):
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
    pids = [p.path_id for p in sa.m_PackedSprites]
    tex_cache = {}
    crops_by_key = {}
    pid_to_key = {}
    name_to_key = {}
    for idx, rd in enumerate(sa.m_RenderDataMap):
        _, sdata = rd
        name = names[idx] if idx < len(names) else f"sprite_{idx}"
        pid = pids[idx] if idx < len(pids) else 0
        key = f"pid:{pid}" if pid else f"name:{name}:{idx}"
        if pid:
            pid_to_key[pid] = key
        name_to_key.setdefault(name, key)
        tex_pid = sdata.texture.path_id
        if tex_pid not in tex_cache:
            tex_cache[tex_pid] = sdata.texture.read().image.convert("RGBA")
        tex = tex_cache[tex_pid]
        r = sdata.textureRect
        # _FullSpriteAtlas_QHD stores packed layout coordinates against 8192x8192
        # while the streamed QHD texture is downscaled to 5460x5460 (downscale ~0.6665).
        sc = tex.width / 8192.0 if getattr(sdata, "downscaleMultiplier", 1.0) < 0.99 else 1.0
        x0 = max(0, int(round(r.x * sc)))
        x1 = min(tex.width, int(round((r.x + r.width) * sc)))
        y0 = max(0, tex.height - int(round((r.y + r.height) * sc)))
        y1 = min(tex.height, tex.height - int(round(r.y * sc)))
        if x1 > x0 and y1 > y0:
            crop = tex.crop((x0, y0, x1, y1))
            bbox = crop.getchannel("A").getbbox()
            if bbox:
                crop = crop.crop(bbox)
            crops_by_key[key] = (name, crop)
    return crops_by_key, pid_to_key, name_to_key


def parse_static_strings(sh_raw: bytes, en_raw: bytes):
    key_to_en = {}
    pos = 80
    while pos < len(sh_raw) - 16:
        ln = struct.unpack_from("<i", sh_raw, pos + 8)[0]
        if 2 <= ln <= 100 and pos + 12 + ln <= len(sh_raw):
            chunk = sh_raw[pos + 12 : pos + 12 + ln]
            al = (ln + 3) & ~3
            if all(32 <= b < 127 for b in chunk) and sh_raw[pos + 12 + ln : pos + 12 + al] == b"\x00" * (al - ln):
                kid = struct.unpack_from("<q", sh_raw, pos)[0]
                if kid != 0:
                    val = lookup_en(en_raw, kid)
                    if val:
                        key_to_en[chunk.decode("ascii")] = val
                        pos += 12 + al
                        continue
        pos += 4
    return key_to_en


def build_guid_to_sprite_map(cat_raw: bytes, name_to_key: dict):
    names_lower = {k.lower(): v for k, v in name_to_key.items()}
    norm_map = {re.sub(r"[^a-z0-9]", "", k.lower()): v for k, v in name_to_key.items()}

    def lookup(guid_str: str) -> str:
        p = cat_raw.find(guid_str.encode("ascii"))
        if p < 0:
            return ""
        cand_strs = []
        for off in range(p + 32, min(len(cat_raw) - 8, p + 220)):
            ln = struct.unpack_from("<i", cat_raw, off)[0]
            if 3 <= ln <= 80 and off + 4 + ln <= len(cat_raw):
                raw_s = cat_raw[off + 4 : off + 4 + ln]
                if all(32 <= b < 127 for b in raw_s):
                    s = raw_s.decode("ascii")
                    cand_strs.append(s)
        for s in cand_strs:
            if s in name_to_key:
                return name_to_key[s]
            sl = s.lower()
            if sl in names_lower:
                return names_lower[sl]
        for s in cand_strs:
            sn = re.sub(r"[^a-z0-9]", "", s.lower())
            if sn in norm_map:
                return norm_map[sn]
        return ""

    return lookup


def parse_inventory_items(raw: bytes, en_raw: bytes, pid_to_key: dict, name_to_key: dict):
    items = {}
    cur = 68
    while cur < len(raw) - 64:
        ln = struct.unpack_from("<i", raw, cur)[0]
        if 2 <= ln <= 64 and cur + 4 + ln + 16 <= len(raw):
            al = (ln + 3) & ~3
            chunk = raw[cur + 4 : cur + 4 + ln]
            if (
                chunk != b"GUID"
                and not chunk.startswith(b"GUID:")
                and all(97 <= b <= 122 or 48 <= b <= 57 or b in (95, 45) or 65 <= b <= 90 for b in chunk)
                and raw[cur + 4 + ln : cur + 4 + al] == b"\x00" * (al - ln)
            ):
                lp = raw.find(LOC_GUID_MARKER, cur + 4 + al, min(len(raw), cur + 4 + al + 64))
                if lp >= 0:
                    iid = chunk.decode("ascii").strip()
                    pid = struct.unpack_from("<q", raw, cur + 8 + al)[0]
                    kid = struct.unpack_from("<q", raw, lp + len(LOC_GUID_MARKER))[0]
                    en_name = lookup_en(en_raw, kid) or iid
                    sp_key = pid_to_key.get(pid, name_to_key.get(iid, ""))
                    items[iid] = (en_name, sp_key)
                    cur = lp + len(LOC_GUID_MARKER) + 16
                    continue
        cur += 4
    return items


def parse_cargos(cd, pid_obj: dict, en_raw: bytes, pid_to_key: dict, name_to_key: dict, guid_lookup):
    names_lower = {k.lower(): v for k, v in name_to_key.items()}
    norm_map = {re.sub(r"[^a-z0-9]", "", k.lower()): v for k, v in name_to_key.items()}
    cargo_raw = cd["Assets/ScriptableObjects/Entities/CargoViewDescriptions.asset"].deref().get_raw_data()
    cargos = {}
    for cur in range(60, len(cargo_raw) - 16, 4):
        ln = struct.unpack_from("<i", cargo_raw, cur)[0]
        if 3 <= ln <= 56 and cur + 4 + ln + 12 <= len(cargo_raw):
            al = (ln + 3) & ~3
            chunk = cargo_raw[cur + 4 : cur + 4 + ln]
            if all(97 <= b <= 122 or 48 <= b <= 57 or b == 95 for b in chunk) and cargo_raw[cur + 4 + ln : cur + 4 + al] == b"\x00" * (al - ln):
                fid = struct.unpack_from("<i", cargo_raw, cur + 4 + al)[0]
                pid = struct.unpack_from("<q", cargo_raw, cur + 8 + al)[0]
                if fid == 0 and pid in pid_obj:
                    cid = chunk.decode("ascii")
                    c_raw = pid_obj[pid].get_raw_data()
                    en_name = ""
                    sp_key = ""
                    lp = c_raw.find(LOC_GUID_MARKER)
                    if lp >= 0:
                        kid = struct.unpack_from("<q", c_raw, lp + len(LOC_GUID_MARKER))[0]
                        en_name = lookup_en(en_raw, kid)
                        if lp >= 12:
                            sp_pid = struct.unpack_from("<q", c_raw, lp - 8)[0]
                            sp_key = pid_to_key.get(sp_pid, "")
                    if not sp_key:
                        guids = re.findall(rb"\x20\x00\x00\x00([0-9a-f]{32})", c_raw)
                        for g in reversed(guids):
                            sp_key = guid_lookup(g.decode("ascii"))
                            if sp_key:
                                break
                    if not sp_key:
                        cn = re.sub(r"[^a-z0-9]", "", cid.lower())
                        sp_key = names_lower.get(cid.lower(), norm_map.get(cn, ""))
                    cargos[cid] = (en_name or cid, sp_key)
    return cargos


def parse_named_view_asset(raw: bytes, en_raw: bytes, extra_fallback: dict = None):
    results = {}
    markers = list(re.finditer(LOC_GUID_MARKER, raw))
    # First entry usually starts after header name; scan for preceding alphanumeric ASCII id string
    prev_end = 48
    for m in markers:
        kid = struct.unpack_from("<q", raw, m.end())[0]
        en_name = lookup_en(en_raw, kid)
        window_start = max(prev_end, m.start() - 140)
        best_id = ""
        for off in range(window_start, m.start() - 8, 4):
            ln = struct.unpack_from("<i", raw, off)[0]
            if 3 <= ln <= 48 and off + 4 + ln <= m.start():
                chunk = raw[off + 4 : off + 4 + ln]
                al = (ln + 3) & ~3
                if (
                    raw[off + 4 + ln : off + 4 + al] == b"\x00" * (al - ln)
                    and all(32 <= b < 127 for b in chunk)
                ):
                    s = chunk.decode("ascii").strip()
                    if (
                        not re.fullmatch(r"[0-9a-f]{32}", s)
                        and not re.fullmatch(r"[0-9a-f\-]{36}", s)
                        and s not in ("GUID", "LocalizedString", "UnityEngine.Localization", "Unity.Localization")
                        and any(97 <= ord(c) <= 122 for c in s)
                        and "_" in s
                    ):
                        best_id = s
                        break
        if best_id and en_name and best_id not in results:
            results[best_id] = en_name
        prev_end = m.end() + 8
    if extra_fallback:
        for k, v in extra_fallback.items():
            results.setdefault(k, v)
    return results


def pack_atlas(sprite_keys: list, crops_by_key: dict, cell_size: int, cols: int):
    unique_keys = []
    seen = set()
    for n in sprite_keys:
        if n and n in crops_by_key and n not in seen:
            seen.add(n)
            unique_keys.append(n)
    rows = max(1, (len(unique_keys) + cols - 1) // cols)
    pad = 2
    stride = cell_size + pad * 2
    atlas = Image.new("RGBA", (cols * stride, rows * stride), (0, 0, 0, 0))
    rects = {}
    for idx, key in enumerate(unique_keys):
        _, src = crops_by_key[key]
        img = src.copy()
        img.thumbnail((cell_size, cell_size), Image.Resampling.LANCZOS)
        cx = (idx % cols) * stride + pad
        cy = (idx // cols) * stride + pad
        ox = cx + (cell_size - img.width) // 2
        oy = cy + (cell_size - img.height) // 2
        atlas.paste(img, (ox, oy))
        rects[key] = (ox, oy, img.width, img.height)
    import io
    buf = io.BytesIO()
    atlas.save(buf, format="PNG", optimize=True)
    return atlas.width, atlas.height, rects, buf.getvalue()


def format_hex_array(name: str, data: bytes) -> str:
    lines = [f"inline constexpr uint8_t {name}[] = {{"]
    for i in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02X}" for b in data[i : i + 16])
        lines.append(f"    {chunk},")
    lines.append("};")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--game-root", default=r"C:\Program Files (x86)\Steam\steamapps\common\Rob Run\Rob Run_Data\StreamingAssets\aa")
    ap.add_argument("--out", default=str(Path(__file__).resolve().parents[1] / "src" / "world_catalog.inl"))
    args = ap.parse_args()

    aa = Path(args.game_root)
    bundles = aa / "StandaloneWindows64"

    sh_raw = next(o.get_raw_data() for o in UnityPy.load(str(bundles / "localization-assets-shared_assets_all.bundle")).objects if o.type.name == "MonoBehaviour" and b"StaticStrings" in o.get_raw_data()[:64])
    en_raw = next(o.get_raw_data() for o in UnityPy.load(str(bundles / "localization-string-tables-english(unitedstates)(en-us)_assets_all.bundle")).objects if o.type.name == "MonoBehaviour" and b"StaticStrings_en-US" in o.get_raw_data()[:64])
    key_to_en = parse_static_strings(sh_raw, en_raw)

    crops_by_key, pid_to_key, name_to_key = load_sprite_atlas(bundles / "361777d4ecee2c333b3982268ba708c1.bundle")
    cat_raw = (aa / "catalog.bin").read_bytes()
    guid_lookup = build_guid_to_sprite_map(cat_raw, name_to_key)

    so_env = UnityPy.load(str(bundles / "scriptableobjects_assets_all.bundle"))
    cd = so_env.container
    pid_obj = {o.path_id: o for o in so_env.objects}

    items = parse_inventory_items(cd["Assets/ScriptableObjects/Inventory/InventoryItemViewDescriptions.asset"].deref().get_raw_data(), en_raw, pid_to_key, name_to_key)
    cargos = parse_cargos(cd, pid_obj, en_raw, pid_to_key, name_to_key, guid_lookup)

    # Buildings & Vehicles (add explicit fallbacks from StaticStrings for IDs whose ViewDescription asset uses separate fields)
    main_buildings = parse_named_view_asset(
        cd["Assets/ScriptableObjects/PlotMainBuildingViewDescriptions.asset"].deref().get_raw_data(), en_raw,
        {"home_0": key_to_en.get("home_1_name", "Trailer"), "home_1": key_to_en.get("home_2_name", "Small House"), "home_2": key_to_en.get("home_3_name", "Mansion")},
    )
    walls = parse_named_view_asset(
        cd["Assets/ScriptableObjects/PlotCompoundWallViewDescriptions.asset"].deref().get_raw_data(), en_raw,
        {"compound_wall_0": key_to_en.get("wall_1_name", "Farm Fence"), "compound_wall_1": key_to_en.get("wall_2_name", "Mesh Fence"), "compound_wall_2": key_to_en.get("wall_3_name", "Metal Fence"), "compound_wall_3": key_to_en.get("wall_4_name", "Concrete Fence")},
    )
    outbuildings = parse_named_view_asset(
        cd["Assets/ScriptableObjects/PlotOutbuildingViewDescriptions.asset"].deref().get_raw_data(), en_raw,
        {"crypto_farm_1": key_to_en.get("crypto_farm_1_name", "Crypto Farm"), "car_lift": "Car Lift", "car_garage_0": "Car Garage", "car_garage_1": "Large Car Garage", "helicopter_garage_0": "Helipad", "storage_1": "Warehouse", "workshop_1": "Workshop", "meth_lab_1": "Chemical Laboratory", "narco_farm_1": "Grow Room"},
    )
    # Vehicles: read IDs directly from CarViewDescriptions & HelicopterViewDescriptions + match StaticStrings
    cars_raw = cd["Assets/ScriptableObjects/Entities/CarViewDescriptions.asset"].deref().get_raw_data()
    helis_raw = cd["Assets/ScriptableObjects/Entities/HelicopterViewDescriptions.asset"].deref().get_raw_data()
    vehicles = {}
    for m in re.finditer(rb"([a-z][a-z0-9_]{3,36})", cars_raw + b"\x00" + helis_raw):
        vid = m.group(1).decode("ascii").strip()
        if any(vid.startswith(p) for p in ("police_", "fukurou_", "longhorn_", "royal_", "buletti_", "romanov_")):
            base = re.sub(r"_\d+$", "", vid)
            num_m = re.search(r"_(\d+)$", vid)
            suffix = f" {num_m.group(1)}" if num_m else ""
            loc = key_to_en.get(f"car_{base}") or key_to_en.get(f"{base}_name") or key_to_en.get(vid)
            if not loc:
                loc = " ".join(w.capitalize() for w in base.split("_"))
            if suffix and not loc.endswith(suffix):
                vehicles[vid] = f"{loc}{suffix}"
            else:
                vehicles[vid] = loc
    for cid, en_n in parse_named_view_asset(cars_raw, en_raw).items():
        vehicles.setdefault(cid, en_n)
    for hid, en_n in parse_named_view_asset(helis_raw, en_raw).items():
        vehicles.setdefault(hid, en_n)

    # Pack Atlases
    item_sprites = [sp for _, sp in items.values() if sp]
    cargo_sprites = [sp for _, sp in cargos.values() if sp]
    iw, ih, item_rects, item_png = pack_atlas(item_sprites, crops_by_key, 40, 20)
    cw, ch, cargo_rects, cargo_png = pack_atlas(cargo_sprites, crops_by_key, 56, 10)

    # Build deduplicated XOR string pool
    pool = bytearray()
    str_cache = {}
    def intern(s: str) -> tuple[uint16, uint16] if False else tuple:
        if s in str_cache:
            return str_cache[s]
        b = s.encode("ascii", errors="replace")
        off = len(pool)
        pool.extend(b)
        pool.append(0)
        str_cache[s] = (off, len(b))
        return off, len(b)

    item_entries = []
    for iid in sorted(items):
        en_name, sp = items[iid]
        ioff, _ = intern(iid)
        noff, _ = intern(en_name)
        rx, ry, rw, rh = item_rects.get(sp, (0, 0, 0, 0))
        item_entries.append((ioff, noff, rx, ry, rw, rh))

    cargo_entries = []
    for cid in sorted(cargos):
        en_name, sp = cargos[cid]
        coff, _ = intern(cid)
        noff, _ = intern(en_name)
        rx, ry, rw, rh = cargo_rects.get(sp, (0, 0, 0, 0))
        cargo_entries.append((coff, noff, rx, ry, rw, rh))

    named_entries = []
    # tag: 0=main, 1=wall, 2=outbuilding, 3=vehicle
    for tag, tbl in ((0, main_buildings), (1, walls), (2, outbuildings), (3, vehicles)):
        for nid in sorted(tbl):
            ioff, _ = intern(nid)
            noff, _ = intern(tbl[nid])
            named_entries.append((tag, ioff, noff))

    enc_pool = xor_encode(bytes(pool), XOR_STR_BASE, XOR_STR_STEP)
    enc_item_png = xor_encode(item_png, XOR_PNG_BASE, XOR_PNG_STEP)
    enc_cargo_png = xor_encode(cargo_png, XOR_PNG_BASE, XOR_PNG_STEP)

    out_lines = [
        "// Generated by scripts/extract_world_icons.py from installed game assets.",
        f"inline constexpr uint32_t kItemAtlasWidth = {iw};",
        f"inline constexpr uint32_t kItemAtlasHeight = {ih};",
        f"inline constexpr uint32_t kCargoAtlasWidth = {cw};",
        f"inline constexpr uint32_t kCargoAtlasHeight = {ch};",
        f"inline constexpr uint8_t kWorldStrXorBase = 0x{XOR_STR_BASE:02X};",
        f"inline constexpr uint8_t kWorldStrXorStep = 0x{XOR_STR_STEP:02X};",
        f"inline constexpr uint8_t kWorldPngXorBase = 0x{XOR_PNG_BASE:02X};",
        f"inline constexpr uint8_t kWorldPngXorStep = 0x{XOR_PNG_STEP:02X};",
        "",
        "struct CatalogItemEntry { uint32_t idOff, nameOff; uint16_t x, y, w, h; };",
        "struct CatalogNamedEntry { uint8_t kind; uint32_t idOff, nameOff; };",
        "",
        format_hex_array("kWorldStringsEnc", enc_pool),
        "",
        "inline constexpr CatalogItemEntry kItemCatalog[] = {",
    ]
    for ioff, noff, rx, ry, rw, rh in item_entries:
        out_lines.append(f"    {{{ioff}, {noff}, {rx}, {ry}, {rw}, {rh}}},")
    out_lines += ["};", "", "inline constexpr CatalogItemEntry kCargoCatalog[] = {"]
    for coff, noff, rx, ry, rw, rh in cargo_entries:
        out_lines.append(f"    {{{coff}, {noff}, {rx}, {ry}, {rw}, {rh}}},")
    out_lines += ["};", "", "inline constexpr CatalogNamedEntry kWorldNamedCatalog[] = {"]
    for tag, ioff, noff in named_entries:
        out_lines.append(f"    {{{tag}, {ioff}, {noff}}},")
    out_lines += [
        "};",
        "",
        format_hex_array("kItemAtlasPngEnc", enc_item_png),
        "",
        format_hex_array("kCargoAtlasPngEnc", enc_cargo_png),
        "",
    ]

    Path(args.out).write_text("\n".join(out_lines), encoding="utf-8")
    print(f"Wrote {args.out}")
    print(f"Items: {len(item_entries)} (sprites {sum(1 for e in item_entries if e[4]>0)}/{len(item_entries)}), atlas {iw}x{ih}, png {len(item_png)} bytes")
    print(f"Cargos: {len(cargo_entries)} (sprites {sum(1 for e in cargo_entries if e[4]>0)}/{len(cargo_entries)}), atlas {cw}x{ch}, png {len(cargo_png)} bytes")
    missing_cargos = [cid for cid, (_, sp) in cargos.items() if not sp or sp not in cargo_rects]
    if missing_cargos:
        print("Cargos without sprite:", missing_cargos[:25])
    print(f"Main={len(main_buildings)}, Walls={len(walls)}, Outbuildings={len(outbuildings)}, Vehicles={len(vehicles)}, StrPool={len(pool)}B")


if __name__ == "__main__":
    main()
