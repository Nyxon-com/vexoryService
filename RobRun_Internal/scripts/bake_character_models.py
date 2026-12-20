#!/usr/bin/env python3
"""Bake the two character FBX models into the embedded .inl consumed by
src/character_models.cpp.

Usage: python scripts/bake_character_models.py [--preview]
Reads assets/models_src/{garam,sahur}, writes src/character_models_data.inl
and (with --preview) build/models-preview/*.png.
"""
import io
import math
import os
import struct
import sys
import zlib
from collections import OrderedDict, defaultdict

import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'assets', 'models_src')
OUT_INL = os.path.join(ROOT, 'src', 'character_models_data.inl')
PREVIEW_DIR = os.path.join(ROOT, 'build', 'models-preview')

# ---------------------------------------------------------------------------
# Binary FBX reader (version < 7500 uses 32-bit node records)
# ---------------------------------------------------------------------------
def _read_node(data, pos, wide=False):
    if wide:
        end, nprops, plen = struct.unpack_from('<QQQ', data, pos); pos += 24
    else:
        end, nprops, plen = struct.unpack_from('<III', data, pos); pos += 12
    nlen = data[pos]; pos += 1
    name = data[pos:pos + nlen].decode('ascii', 'replace'); pos += nlen
    if end == 0:
        return None, pos
    props = []
    for _ in range(nprops):
        t = chr(data[pos]); pos += 1
        if t == 'Y': v = struct.unpack_from('<h', data, pos)[0]; pos += 2
        elif t == 'C': v = data[pos] != 0; pos += 1
        elif t == 'I': v = struct.unpack_from('<i', data, pos)[0]; pos += 4
        elif t == 'F': v = struct.unpack_from('<f', data, pos)[0]; pos += 4
        elif t == 'D': v = struct.unpack_from('<d', data, pos)[0]; pos += 8
        elif t == 'L': v = struct.unpack_from('<q', data, pos)[0]; pos += 8
        elif t in 'fdlib':
            alen, enc, clen = struct.unpack_from('<III', data, pos); pos += 12
            raw = data[pos:pos + clen]; pos += clen
            if enc == 1:
                raw = zlib.decompress(raw)
            dt = {'f': '<f4', 'd': '<f8', 'l': '<i8', 'i': '<i4', 'b': 'i1'}[t]
            v = ('array', t, alen, raw)
        elif t in 'SR':
            alen = struct.unpack_from('<I', data, pos)[0]; pos += 4
            raw = data[pos:pos + alen]; pos += alen
            v = raw.decode('utf-8', 'replace') if t == 'S' else ('raw', raw)
        else:
            raise ValueError('unknown FBX property type %r' % t)
        props.append(v)
    children = []
    while pos < end:
        if data[pos:pos + 13] == b'\x00' * 13:
            pos += 13
            break
        node, pos = _read_node(data, pos, wide)
        if node is None:
            break
        children.append(node)
    return (name, props, children), end


def parse_fbx(path):
    data = open(path, 'rb').read()
    if data[:20] != b'Kaydara FBX Binary  ':
        raise ValueError('not a binary FBX: ' + path)
    version = struct.unpack_from('<I', data, 23)[0]
    pos = 27
    nodes = []
    while pos < len(data) - 128:
        if data[pos:pos + 13] == b'\x00' * 13:
            break
        node, pos = _read_node(data, pos, version >= 7500)
        if node is None:
            break
        nodes.append(node)
    return version, nodes


def arr(prop):
    _, t, n, raw = prop
    dt = {'f': '<f4', 'd': '<f8', 'l': '<i8', 'i': '<i4', 'b': 'i1'}[t]
    return np.frombuffer(raw, dtype=dt, count=n)


def _props70(node):
    out = {}
    for cn, cp, cc in node[2]:
        if cn == 'Properties70':
            for p in cc:
                if p[1]:
                    out[p[1][0]] = p[1][4:]
    return out


def _rot_xyz(rx, ry, rz):
    rx, ry, rz = map(math.radians, (rx, ry, rz))
    cx, sx = math.cos(rx), math.sin(rx)
    cy, sy = math.cos(ry), math.sin(ry)
    cz, sz = math.cos(rz), math.sin(rz)
    Rx = np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
    Ry = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]])
    Rz = np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    return Rz @ Ry @ Rx


def _dir(path):
    return os.path.dirname(os.path.abspath(path))


def load_fbx_meshes(path):
    """Return list of dicts: name, vertices(m), normals, uvs, tris, material(name, texture path)."""
    version, nodes = parse_fbx(path)
    objs = {}
    for top, props, ch in nodes:
        if top == 'Objects':
            for on, op, oc in ch:
                objs[op[0]] = (on, op, oc)
    conns = []
    for top, props, ch in nodes:
        if top == 'Connections':
            for cn, cp, cc in ch:
                conns.append(cp)
    tex_to_mat = defaultdict(list)
    model_mats = defaultdict(list)
    model_geom = {}
    tex_files = {}
    for t_id, (on, op, oc) in objs.items():
        if on == 'Texture':
            rel = ''
            for cn, cp, cc in oc:
                if cn == 'RelativeFilename' and cp:
                    rel = cp[0]
                elif cn == 'FileName' and cp and not rel:
                    rel = cp[0]
            tex_files[t_id] = rel
    for c in conns:
        if c[0] == 'OP' and len(c) >= 3:
            child, parent = c[1], c[2]
            if child in objs and parent in objs and objs[child][0] == 'Texture' and objs[parent][0] == 'Material':
                if c[3] == 'DiffuseColor':
                    tex_to_mat[parent].append(child)
        elif c[0] == 'OO' and len(c) >= 3:
            child, parent = c[1], c[2]
            if child in objs and parent in objs:
                ck, pk = objs[child][0], objs[parent][0]
                if ck == 'Material' and pk == 'Model':
                    model_mats[parent].append(child)
                elif ck == 'Geometry' and pk == 'Model':
                    model_geom[parent] = child

    texture_dir = os.path.join(_dir(path), '..', 'textures')
    tex_lookup = {}
    if os.path.isdir(texture_dir):
        for fn in os.listdir(texture_dir):
            tex_lookup[fn.lower()] = os.path.join(texture_dir, fn)

    meshes = []
    for mid, (on, op, oc) in objs.items():
        if on != 'Model' or model_geom.get(mid) is None:
            continue
        model_name = op[1].split('\x00')[0]
        p = _props70((on, op, oc))
        T = np.array(p.get('Lcl Translation', [0, 0, 0]), dtype=np.float64)
        R = _rot_xyz(*p.get('Lcl Rotation', [0, 0, 0]))
        S = np.array(p.get('Lcl Scaling', [1, 1, 1]), dtype=np.float64)
        gid = model_geom[mid]
        g = objs[gid]
        verts = None
        pvi = None
        normals = None; n_idx = None; n_map = ''; n_ref = 'Direct'
        uv = None; uv_idx = None; uv_ref = 'Direct'
        mats = None; mat_map = 'AllSame'
        uv_layers = 0
        for cn, cp, cc in g[2]:
            d = {x[0]: x[1][0] for x in cc if x[1]}
            if cn == 'Vertices':
                verts = arr(cp[0]).reshape(-1, 3).astype(np.float64)
            elif cn == 'PolygonVertexIndex':
                pvi = arr(cp[0]).astype(np.int64)
            elif cn == 'LayerElementNormal':
                normals = arr(d['Normals']).reshape(-1, 3).astype(np.float64)
                n_idx = arr(d['NormalsIndex']).astype(np.int64) if 'NormalsIndex' in d else None
                n_map = d.get('MappingInformationType', 'ByPolygonVertex')
                n_ref = d.get('ReferenceInformationType', 'Direct')
            elif cn == 'LayerElementUV':
                uv_layers += 1
                if uv_layers == 1:
                    uv = arr(d['UV']).reshape(-1, 2).astype(np.float64)
                    uv_idx = arr(d['UVIndex']).astype(np.int64) if 'UVIndex' in d else None
                    uv_ref = d.get('ReferenceInformationType', 'Direct')
            elif cn == 'LayerElementMaterial':
                mats = arr(d['Materials']).astype(np.int64)
                mat_map = d.get('MappingInformationType', 'AllSame')
        if verts is None or pvi is None:
            continue
        mat_ids = model_mats.get(mid, [])
        mat_names = [objs[m][1][1].split('\x00')[0] for m in mat_ids]
        mat_tex = []
        for m in mat_ids:
            tex_path = None
            for tid in tex_to_mat.get(m, []):
                base = os.path.basename(tex_files.get(tid, '').replace('\\', '/')).lower()
                if base in tex_lookup:
                    tex_path = tex_lookup[base]
                    break
            mat_tex.append((objs[m][1][1].split('\x00')[0], tex_path))

        # Expand polygons into corners, tracking polygon index per corner.
        corners = pvi.tolist()
        cp_idx = [i if i >= 0 else ~i for i in corners]
        poly_of_corner = []
        tri_corners = []
        poly = 0
        start = 0
        n = len(corners)
        for i in range(n):
            if corners[i] < 0:
                poly_of_corner.extend([poly] * (i - start + 1))
                # fan triangulation
                for k in range(start + 1, i):
                    tri_corners.extend((start, k, k + 1))
                poly += 1
                start = i + 1
        C = len(cp_idx)
        P = poly
        pos = verts[cp_idx]
        if n_map == 'ByPolygonVertex':
            nrm = normals[n_idx[:C]] if n_ref == 'IndexToDirect' and n_idx is not None else (normals[:C] if n_ref == 'Direct' else normals[cp_idx % len(normals)])
        elif n_map == 'ByControlPoint':
            nrm = normals[n_idx[cp_idx]] if n_ref == 'IndexToDirect' and n_idx is not None else normals[cp_idx % len(normals)]
        else:
            raise ValueError('unsupported normal mapping ' + n_map)
        if uv_ref == 'IndexToDirect' and uv_idx is not None:
            uvs = uv[uv_idx[:C]]
        elif uv is not None:
            uvs = uv[:C] if len(uv) >= C else uv[cp_idx % len(uv)]
        else:
            uvs = np.zeros((C, 2), dtype=np.float64)
        nrm = nrm.astype(np.float64)
        # normalize normals defensively
        ln = np.linalg.norm(nrm, axis=1, keepdims=True)
        ln[ln < 1e-12] = 1.0
        nrm = nrm / ln
        if mat_map == 'ByPolygon' and mats is not None:
            corner_mat = np.array([mats[min(pi, len(mats) - 1)] for pi in poly_of_corner], dtype=np.int64)
        else:
            corner_mat = np.full(C, int(mats[0]) if mats is not None and len(mats) else 0, dtype=np.int64)
        tri_corners = np.array(tri_corners, dtype=np.int64).reshape(-1, 3)
        # world transform: meters
        wpos = (pos * S) @ R.T + T
        wpos = wpos * 0.01
        wnrm = nrm @ R.T
        meshes.append({
            'name': model_name,
            'positions': wpos, 'normals': wnrm, 'uvs': uvs,
            'corner_mat': corner_mat, 'tris': tri_corners,
            'materials': mat_tex,
        })
    return meshes


# ---------------------------------------------------------------------------
# Assemble a model: weld, filter, normalize, encode
# ---------------------------------------------------------------------------
def assemble(parts_in, include, target_height, yaw_deg=0.0, center_x_mode='bbox'):
    """parts_in: list from load_fbx_meshes with material textures resolved.
    include(name, material_name) -> output submesh key or None to skip."""
    groups = OrderedDict()
    for mesh in parts_in:
        for ci in range(len(mesh['corner_mat'])):
            pass
        # Walk triangles per corner material key so triangles are kept whole.
        tri_mat = [mesh['corner_mat'][t[0]] for t in mesh['tris']]
        for ti, tri in enumerate(mesh['tris']):
            mi = int(tri_mat[ti])
            mname = mesh['materials'][mi][0]
            key = include(mesh['name'], mname)
            if key is None:
                continue
            groups.setdefault(key, []).append((mesh, tri))
    # Global bbox over included corners
    all_pos = []
    for key, entries in groups.items():
        for mesh, tri in entries:
            all_pos.append(mesh['positions'][tri])
    if not all_pos:
        return None
    P = np.concatenate(all_pos, axis=0)
    mn = P.min(axis=0); mx = P.max(axis=0)
    height = mx[1] - mn[1]
    scale = target_height / height
    cx = (mn[0] + mx[0]) * 0.5
    cz = (mn[2] + mx[2]) * 0.5
    yaw = math.radians(yaw_deg)
    cy_, sy_ = math.cos(yaw), math.sin(yaw)
    Ry = np.array([[cy_, 0, sy_], [0, 1, 0], [-sy_, 0, cy_]])
    def norm_p(p):
        q = (p - np.array([cx, mn[1], cz])) * scale
        return q @ Ry.T
    def norm_n(nv):
        return nv @ Ry.T

    out_parts = []
    for key, entries in groups.items():
        vertices = []
        lookup = {}
        indices = []
        for mesh, tri in entries:
            for c in tri:
                c = int(c)
                p = norm_p(mesh['positions'][c])
                nv = norm_n(mesh['normals'][c])
                u, v = mesh['uvs'][c]
                # FBX and Unity both put V=0 on the image's bottom row, so V is stored as authored.
                k = (round(float(p[0]), 4), round(float(p[1]), 4), round(float(p[2]), 4),
                     round(float(nv[0]), 3), round(float(nv[1]), 3), round(float(nv[2]), 3),
                     round(float(u), 4), round(float(v), 4))
                idx = lookup.get(k)
                if idx is None:
                    idx = len(vertices)
                    lookup[k] = idx
                    vertices.append((p[0], p[1], p[2], nv[0], nv[1], nv[2], u, v))
                indices.append(idx)
        out_parts.append({
            'key': key,
            'vertices': np.array(vertices, dtype=np.float32),
            'indices': np.array(indices, dtype=np.uint32),
        })
    # Normalized final bbox
    final = np.concatenate([p['vertices'][:, :3] for p in out_parts], axis=0)
    fmin = final.min(axis=0); fmax = final.max(axis=0)
    return {'parts': out_parts, 'min': fmin, 'max': fmax}


# ---------------------------------------------------------------------------
# Software preview (orthographic, z-buffer, lambert)
# ---------------------------------------------------------------------------
def render_preview(model, textures, path, view='front', size=640):
    img = np.zeros((size, size, 3), dtype=np.float32)
    img[:] = (0.09, 0.10, 0.13)
    zbuf = np.full((size, size), 1e9, dtype=np.float32)
    mn = model['min']; mx = model['max']
    cy = (mn[1] + mx[1]) * 0.5
    ext = max(mx[0] - mn[0], mx[1] - mn[1], mx[2] - mn[2]) * 1.15
    def project(p):
        if view == 'front':   # camera at +Z looking toward -Z: x right, y up
            sx, sy, depth = p[:, 0], p[:, 1], -p[:, 2]
        elif view == 'back':
            sx, sy, depth = -p[:, 0], p[:, 1], p[:, 2]
        elif view == 'side':
            sx, sy, depth = p[:, 2], p[:, 1], -p[:, 0]
        else:
            raise ValueError(view)
        px = (sx - 0.0) / ext * size + size * 0.5
        py = size * 0.5 - (sy - cy) / ext * size
        return px, py, depth
    light = np.array([0.35, 0.55, 0.75])
    if view == 'back':
        light = np.array([-0.35, 0.55, -0.75])
    light = light / np.linalg.norm(light)
    for part in model['parts']:
        V = part['vertices'].astype(np.float32)
        I = part['indices'].reshape(-1, 3)
        timg = None
        tex = textures.get(part['key'])
        if tex is not None:
            timg = np.asarray(tex, dtype=np.float32) / 255.0
            th, tw = timg.shape[:2]
        px, py, pz = project(V[:, :3])
        for tri in I:
            i0, i1, i2 = tri
            x0, y0, z0 = px[i0], py[i0], pz[i0]
            x1, y1, z1 = px[i1], py[i1], pz[i1]
            x2, y2, z2 = px[i2], py[i2], pz[i2]
            minx = max(int(math.floor(min(x0, x1, x2))), 0)
            maxx = min(int(math.ceil(max(x0, x1, x2))), size - 1)
            miny = max(int(math.floor(min(y0, y1, y2))), 0)
            maxy = min(int(math.ceil(max(y0, y1, y2))), size - 1)
            if minx > maxx or miny > maxy:
                continue
            den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
            if abs(den) < 1e-9:
                continue
            xs = np.arange(minx, maxx + 1, dtype=np.float32) + 0.5
            ys = np.arange(miny, maxy + 1, dtype=np.float32) + 0.5
            gx, gy = np.meshgrid(xs, ys)
            w0 = ((y1 - y2) * (gx - x2) + (x2 - x1) * (gy - y2)) / den
            w1 = ((y2 - y0) * (gx - x2) + (x0 - x2) * (gy - y2)) / den
            w2 = 1.0 - w0 - w1
            inside = (w0 >= -1e-4) & (w1 >= -1e-4) & (w2 >= -1e-4)
            if not inside.any():
                continue
            z = w0 * z0 + w1 * z1 + w2 * z2
            sub = zbuf[miny:maxy + 1, minx:maxx + 1]
            mask = inside & (z < sub)
            if not mask.any():
                continue
            sub[mask] = z[mask]
            # color: texture * lambert
            n = (w0[..., None] * V[i0, 3:6] + w1[..., None] * V[i1, 3:6] + w2[..., None] * V[i2, 3:6])
            nr = np.linalg.norm(n, axis=2, keepdims=True); nr[nr < 1e-6] = 1.0
            n = n / nr
            lam = np.clip(np.sum(n * light, axis=2), 0.0, 1.0)
            lam = 0.35 + 0.65 * lam
            if timg is not None:
                u = w0 * V[i0, 6] + w1 * V[i1, 6] + w2 * V[i2, 6]
                v = w0 * V[i0, 7] + w1 * V[i1, 7] + w2 * V[i2, 7]
                fu = np.clip(u, 0.0, 1.0) * (tw - 1) if part['key'] == 'sahur' else (u % 1.0) * (tw - 1)
                fv = (1.0 - np.clip(v, 0.0, 1.0)) * (th - 1) if part['key'] == 'sahur' else ((1.0 - (v % 1.0)) % 1.0) * (th - 1)
                x0i = np.clip(np.floor(fu).astype(np.int32), 0, tw - 1)
                y0i = np.clip(np.floor(fv).astype(np.int32), 0, th - 1)
                x1i = np.clip(x0i + 1, 0, tw - 1)
                y1i = np.clip(y0i + 1, 0, th - 1)
                tx = (fu - x0i)[..., None]
                ty = (fv - y0i)[..., None]
                albedo = ((timg[y0i, x0i] * (1.0 - tx) + timg[y0i, x1i] * tx) * (1.0 - ty) +
                          (timg[y1i, x0i] * (1.0 - tx) + timg[y1i, x1i] * tx) * ty)
            else:
                albedo = np.ones((1, 1, 3), dtype=np.float32) * np.array([0.7, 0.7, 0.75], dtype=np.float32)
            col = albedo * lam[..., None]
            tile = img[miny:maxy + 1, minx:maxx + 1]
            tile[mask] = col[mask]
    out = Image.fromarray(np.clip(img * 255.0, 0, 255).astype(np.uint8))
    out.save(path)


# ---------------------------------------------------------------------------
# Main bake
# ---------------------------------------------------------------------------
def bake_texture(src_path, max_size=1024, quality=92, rebuild_grid=0, pre_blur=0):
    im = Image.open(src_path).convert('RGB')
    if pre_blur:
        im = im.filter(ImageFilter.GaussianBlur(pre_blur))
    if rebuild_grid:
        full = im.size
        im = im.resize((rebuild_grid, rebuild_grid), Image.LANCZOS)
        im = im.resize(full, Image.LANCZOS).filter(
            ImageFilter.UnsharpMask(radius=3, percent=90, threshold=2))
    if max(im.size) > max_size:
        im = im.resize((max_size, max_size), Image.LANCZOS)
    buf = io.BytesIO()
    im.save(buf, format='JPEG', quality=quality, optimize=True)
    return im, buf.getvalue()


def _dilate_masked(rgb, valid, passes):
    """Fill !valid pixels smoothly by propagating neighboring valid colors outward."""
    out = rgb.copy()
    v = valid.copy()
    for _ in range(passes):
        inv = ~v
        if not inv.any():
            break
        acc = np.zeros_like(out)
        cnt = np.zeros(v.shape, dtype=np.float32)
        for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (-1, 1), (1, -1), (1, 1)):
            sv = np.roll(np.roll(v, dy, axis=0), dx, axis=1)
            sc = np.roll(np.roll(out, dy, axis=0), dx, axis=1)
            if dy > 0:
                sv[:dy, :] = False
            elif dy < 0:
                sv[dy:, :] = False
            if dx > 0:
                sv[:, :dx] = False
            elif dx < 0:
                sv[:, dx:] = False
            acc[sv] += sc[sv]
            cnt[sv] += 1.0
        fill = inv & (cnt > 0.0)
        if not fill.any():
            break
        out[fill] = acc[fill] / cnt[fill, None]
        v[fill] = True
    return out, v


def bake_sahur_texture(src_path, sahur_model, max_size=1024, quality=94):
    """Remove 32px mosaic gutter blocks, stray back-torso eye, black bottom cap,
    and seam speckles BEFORE smoothing so gutter colors never bleed into seams."""
    src = Image.open(src_path).convert('RGB')
    w, h = src.size
    arr_src = np.asarray(src, dtype=np.float32)

    # Rasterize UV triangles to locate true UV surface pixels.
    cov_img = Image.new('L', (w, h), 0)
    dr = ImageDraw.Draw(cov_img)
    for part in sahur_model['parts']:
        V = part['vertices']
        tris = part['indices'].reshape(-1, 3)
        for t in tris:
            pts = [(float(V[i, 6] * (w - 1)), float((1.0 - V[i, 7]) * (h - 1))) for i in t]
            dr.polygon(pts, fill=255)
    eroded = np.asarray(cov_img.filter(ImageFilter.MinFilter(7)), dtype=np.uint8) > 128
    face_cov = np.asarray(cov_img.filter(ImageFilter.MinFilter(5)), dtype=np.uint8) > 128
    covered = np.asarray(cov_img, dtype=np.uint8) > 128

    cleaned = arr_src.copy()
    yy, xx = np.mgrid[0:h, 0:w]
    lum = cleaned.mean(axis=2)

    # 1. Lift the pitch-black bottom-cap void into shaded underside cedar brown.
    cx0, cx1 = int(w * 0.39), int(w * 0.60)
    cy0, cy1 = int(h * 0.03), int(h * 0.24)
    in_bot_cap = (xx >= cx0) & (xx < cx1) & (yy >= cy0) & (yy < cy1)
    dark_cap = in_bot_cap & (lum < 52.0)
    if dark_cap.any():
        t_cap = np.clip(lum / 52.0, 0.0, 1.0)[..., None]
        warm_shadow = np.array([68.0, 42.0, 24.0], dtype=np.float32)
        cleaned[dark_cap] = cleaned[dark_cap] * (0.25 + 0.75 * t_cap[dark_cap]) + warm_shadow * (1.0 - t_cap[dark_cap]) * 0.85

    # 2. Identify valid interior pixels FIRST (discarding all gutter blocks, white specks,
    # and the stray half-eye sclera peeking on the back-right cutout margin).
    face_region = (xx <= int(w * 0.205)) & (yy >= int(h * 0.715))
    top_cap = (xx < int(w * 0.165)) & (yy < int(h * 0.22))
    white_specks = (yy < int(h * 0.56)) & (~top_cap) & (lum > 152.0)
    nose_seam_specks = (xx < int(w * 0.145)) & (yy >= int(h * 0.79)) & (yy <= int(h * 0.87)) & (lum > 142.0)
    stray_eye = (xx >= int(w * 0.66)) & (xx <= int(w * 0.77)) & (yy >= int(h * 0.84)) & (yy <= int(h * 0.96)) & (lum > 105.0)
    dark_specks = covered & (~face_region) & (~in_bot_cap) & (lum < 32.0)
    valid_hi = np.where(face_region, face_cov, eroded) & (~white_specks) & (~nose_seam_specks) & (~stray_eye) & (~dark_specks)

    # Downsample to target size while excluding any invalid gutter/speck pixels,
    # then fill outward into seams/gutters BEFORE smoothing wood bark.
    half = max_size
    block = cleaned.reshape(half, 2, half, 2, 3)
    vmask = valid_hi.reshape(half, 2, half, 2).astype(np.float32)
    vcnt = vmask.sum(axis=(1, 3))
    rgb_sm = np.where(vcnt[..., None] > 0.0, (block * vmask[..., None]).sum(axis=(1, 3)) / np.maximum(vcnt[..., None], 1.0), 0.0)
    valid_sm = vcnt >= 2.0

    dilated, _ = _dilate_masked(rgb_sm, valid_sm, passes=32)

    # 3. Gentle vertical bark finish ONLY on wood outside the sharp face (safe now because gutters are clean!).
    yys, xxs = np.mgrid[0:half, 0:half]
    u_face = np.clip((int(half * 0.21) - xxs) / 24.0, 0.0, 1.0)
    v_face = np.clip((yys - int(half * 0.70)) / 24.0, 0.0, 1.0)
    face_weight = (u_face * v_face * np.clip(xxs / 2.0, 0.0, 1.0) * np.clip((half - 1 - yys) / 2.0, 0.0, 1.0)).astype(np.float32)

    dil_img = Image.fromarray(np.clip(dilated, 0, 255).astype(np.uint8))
    wood_soft = np.asarray(dil_img.filter(ImageFilter.GaussianBlur(radius=1.8)), dtype=np.float32)
    rng = np.random.default_rng(42)
    col_noise = rng.normal(0.0, 1.8, size=(1, half, 1)).astype(np.float32)
    row_soft = np.sin(yys.astype(np.float32) * 0.07)[..., None] * 0.9
    wood_soft = np.clip(wood_soft + col_noise + row_soft, 0.0, 255.0)

    final_arr = dilated * face_weight[..., None] + wood_soft * (1.0 - face_weight[..., None])
    im_out = Image.fromarray(np.clip(final_arr, 0, 255).astype(np.uint8))

    # Subtle clarity boost on the sharp face region so irises, brows, and smile pop in-game.
    face_crop_box = (0, int(half * 0.74), int(half * 0.20), half)
    fc = im_out.crop(face_crop_box)
    fc = ImageEnhance.Color(fc).enhance(1.08)
    fc = ImageEnhance.Contrast(fc).enhance(1.06)
    fc = fc.filter(ImageFilter.UnsharpMask(radius=1.1, percent=40, threshold=2))
    im_out.paste(fc, face_crop_box)

    buf = io.BytesIO()
    im_out.save(buf, format='JPEG', quality=quality, optimize=True)
    return im_out, buf.getvalue()


def emit_bytes(f, name, data, chunk=48):
    f.write('inline constexpr unsigned char %s[] = {\n' % name)
    for i in range(0, len(data), chunk):
        f.write('    ' + ','.join('0x%02X' % b for b in data[i:i + chunk]) + ',\n')
    f.write('};\n')


def _cpp_float(value):
    text = '%.7g' % float(value)
    if '.' not in text and 'e' not in text and 'E' not in text:
        text += '.0'
    return text + 'f'


def emit_floats(f, name, data):
    f.write('inline constexpr float %s[] = {\n' % name)
    flat = data.reshape(-1)
    for i in range(0, len(flat), 12):
        f.write('    ' + ','.join(_cpp_float(v) for v in flat[i:i + 12]) + ',\n')
    f.write('};\n')


def emit_uints(f, name, data):
    f.write('inline constexpr unsigned int %s[] = {\n' % name)
    flat = data.reshape(-1)
    for i in range(0, len(flat), 24):
        f.write('    ' + ','.join('%du' % int(v) for v in flat[i:i + 24]) + ',\n')
    f.write('};\n')


def main():
    preview_only = '--preview' in sys.argv
    garam_meshes = load_fbx_meshes(os.path.join(SRC, 'garam', 'source', 'Garamraman.fbx'))
    sahur_meshes = load_fbx_meshes(os.path.join(SRC, 'sahur', 'source', 'tung tung tung sahur.fbx'))
    for m in garam_meshes:
        print('garam mesh', m['name'], m['materials'])
    for m in sahur_meshes:
        print('sahur mesh', m['name'], m['materials'])

    # Model 1: Garamaraman. Two characters, Garam (right, +x) and Ramar (left, -x).
    # Glass shells (materials without a base-color texture) are transparent lenses
    # whose texture was not shipped; skipping them keeps the figures solid.
    def garam_include(name, mat):
        # The pack ships two figures side by side (Garam and Ramar). A single
        # character replacement uses the main Garam figure; dropping Ramar also
        # lets the bake fit one figure instead of a 2.3 m wide pair.
        if mat == 'Garam': return 'garam'
        return None

    def sahur_include(name, mat):
        if mat == 'Material': return 'sahur'
        return None

    garam = assemble(garam_meshes, garam_include, target_height=1.90)
    sahur = assemble(sahur_meshes, sahur_include, target_height=1.85)
    for tag, mdl in (('garam', garam), ('sahur', sahur)):
        print(tag, 'bbox', np.round(mdl['min'], 3), np.round(mdl['max'], 3),
              [(p['key'], len(p['vertices']), len(p['indices']) // 3) for p in mdl['parts']])

    textures = {}
    tex_data = {}
    tex_dims = {}
    garam_path = os.path.join(SRC, 'garam', 'textures', 'Garam_Base_color.png')
    sahur_path = os.path.join(SRC, 'sahur', 'textures', 'shaded.png')
    im_g, jpg_g = bake_texture(garam_path)
    textures['garam'], tex_data['garam'], tex_dims['garam'] = im_g, jpg_g, im_g.size
    im_s, jpg_s = bake_sahur_texture(sahur_path, sahur)
    textures['sahur'], tex_data['sahur'], tex_dims['sahur'] = im_s, jpg_s, im_s.size
    for key in ('garam', 'sahur'):
        print('texture', key, tex_dims[key], len(tex_data[key]), 'bytes')

    if preview_only or True:
        os.makedirs(PREVIEW_DIR, exist_ok=True)
        for tag, mdl in (('garam', garam), ('sahur', sahur)):
            for view in ('front', 'back', 'side'):
                render_preview(mdl, textures, os.path.join(PREVIEW_DIR, '%s_%s.png' % (tag, view)), view)
        print('previews ->', PREVIEW_DIR)
    if preview_only:
        return

    lines = []
    with open(OUT_INL, 'w', newline='\n') as f:
        f.write('// Generated by scripts/bake_character_models.py. Do not edit by hand.\n')
        f.write('// Source: assets/models_src/garam (Garamraman.fbx) and assets/models_src/sahur\n')
        f.write('// (tung tung tung sahur.fbx). Geometry is normalized to metres: feet at\n')
        f.write('// y=0, centred on x/z, facing +Z; base-colour textures are 1024px JPEG.\n')
        f.write('namespace rr::models::generated {\n\n')
        f.write('struct Part {\n'
                '    const char* name;\n'
                '    unsigned int vertexCount;\n'
                '    const float* vertices;      // 8 floats per vertex: pos.xyz, normal.xyz, uv.xy\n'
                '    unsigned int indexCount;\n'
                '    const unsigned int* indices;\n'
                '    unsigned int textureWidth;\n'
                '    unsigned int textureHeight;\n'
                '    unsigned int textureSize;\n'
                '    const unsigned char* texture;   // JPEG bytes, decoded at runtime and uploaded as RGBA32\n'
                '};\n'
                'struct Model {\n'
                '    const char* name;\n'
                '    unsigned int partCount;\n'
                '    const Part* parts;\n'
                '    float height;\n'
                '    float width;\n'
                '    float depth;\n'
                '};\n\n')
        emitted_tex = set()
        for tag, mdl, label in (('garam', garam, 'Garamaraman'), ('sahur', sahur, 'TungTungTungSahur')):
            for i, part in enumerate(mdl['parts']):
                key = part['key']
                base = '%s%d' % (tag.capitalize(), i)
                emit_floats(f, 'k%sVertices' % base, part['vertices'])
                emit_uints(f, 'k%sIndices' % base, part['indices'])
                if key not in emitted_tex:
                    emit_bytes(f, 'kTex%s' % key.capitalize(), tex_data[key])
                    emitted_tex.add(key)
                f.write('\n')
            f.write('inline constexpr Part k%sParts[] = {\n' % tag.capitalize())
            for i, part in enumerate(mdl['parts']):
                key = part['key']
                tw, th = tex_dims[key]
                f.write('    {"%s", %du, k%s%dVertices, %du, k%s%dIndices, %du, %du, %du, kTex%s},\n' % (
                    key, len(part['vertices']), tag.capitalize(), i, len(part['indices']),
                    tag.capitalize(), i, tw, th, len(tex_data[key]), key.capitalize()))
            f.write('};\n')
            size = mdl['max'] - mdl['min']
            f.write('inline constexpr Model k%s = {"%s", %du, k%sParts, %.4ff, %.4ff, %.4ff};\n\n' % (
                tag.capitalize(), label, len(mdl['parts']), tag.capitalize(),
                float(size[1]), float(size[0]), float(size[2])))
        f.write('} // namespace rr::models::generated\n')
    print('wrote', OUT_INL, os.path.getsize(OUT_INL), 'bytes')


if __name__ == '__main__':
    main()
