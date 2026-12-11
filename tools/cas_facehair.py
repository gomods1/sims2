"""Describe Create a Sim's facial hair and eyebrows by their shape, read from their textures.

  python -X utf8 tools/cas_facehair.py               write tools/cas_facehair.tsv, print the measures
  python -X utf8 tools/cas_facehair.py --show NAME   print one overlay's alpha map (rows 28-120)

Static analysis of the installed game only (reads the packages, never writes them). Set SIMS2_GAME
to the install folder if it is not one of the defaults below.

Files (verified on the Legacy Collection, 2026-12-07):
- Facial hair and eyebrows are texture overlays (property sets 0x2C1FD8A1 in
  TSData/Res/Catalog/Skins/Skins.package; `subtype` 0 facial hair, 1 eyebrows; `hairtone` the
  colour GUID 0000000n-...: 1 black 2 brown 3 blond 4 red 5 grey 6 other). Human ones
  (`species` 1): 50 facial hair (beard, goatee, mustache, sideburns, stubble1-4, vandyke, wispy,
  five colours each) and 15 eyebrows (browbushy, browcombed, browtweased), all in Base.
- The overlay's 3IDR (0xAC506764, same group and instance) points at a TXMT (0x49596978, group
  0x1C0532FA, in Base/TSData/Res/Sims3D/Sims02.package; its properties are u8-length name and
  value strings) whose `stdMatBaseTextureName` names the
  TXTR ("uuface-browbushy-black"; the TXTR is "uuface-browbushy-black_txtr", Sims07.package; its
  two largest mips are LIFOs in Sims12.package).
- TXTR (RCOL "cImageData"): after the name, u32 width, height, format, mip count, 12 more bytes,
  a u8-length string, u32 image count, then each image smallest first: u8 0 = inline (u32 size,
  data) or 1 = a LIFO name. The face overlays are 512x512 format 1 (32-bit BGRA); the inline mips
  go up to 128x128, which is what is read here. Formats decoded: 1 BGRA, 2 BGR, 4 DXT1, 5 DXT3,
  6 DXT5, 7 8-bit grey (as alpha).
- The texture covers the face skin's UV map (0..1, row 0 at the top of the head). The UV layout
  is the same for every human face (the 464-vertex skin, STRUCTS.md "Create a Sim"), so each
  texel's place on the face is read from one face mesh: `uuModNoseNostrilsNarrWide` in
  Base/TSData/Res/Sims3D/CASFace.package, its triangles (GMDC groups: u32 count, each u32
  primitive type, u32 link, u8-length name, u32 n + n u16 indices, u32 opacity, u32 m + m u16)
  rasterised in UV. On the 128 grid: x = left-right (columns below 64 are the Sim's left, x > 0),
  the centre column is 63.5; nose tip row 70, the mouth opening row ~95, chin rows 104-114, the
  brows rows 35-41 (inner end column ~58, x 0.008; outer end column ~30, x 0.055), the eyes rows
  43-50, the sideburns rows 40-78 at 0.06-0.08 from the middle.

Measures (alpha 0..1 on the 128 grid, both sides folded):
- Facial hair zones, by texel row r and distance d from the centre column: upper lip (r 72-93,
  d < 26), chin (r 97-118, d < 26), jaw and cheeks (r 78-118, 26 <= d < 60), sideburns (r 38-78,
  d >= 40). A zone is part of the shape when 10 % of it is covered (alpha > 0.25; zones outside
  a shape measure 0-1 %, inside 21-73 %).
  Density = the 99th percentile alpha of the texels painted at all (> 0.04); fill = the mean alpha
  of the texels above 0.04, over the density.
  Stubble: density < 0.75 (stubble 0.16-0.60, every other style 1.0): light < 0.23, plain
  < 0.36, else heavy (stubble1 0.16, stubble2 0.31, stubble3 0.42-0.47, stubble4 0.50-0.60);
  touching lip and chin only adds "only around the mouth and on the chin" (stubble4 black and
  grey are drawn so; its blond, brown and red cover the whole lower face). Otherwise the solid
  zones give the shape: lip + chin + jaw full beard; lip + chin moustache and chin beard (the
  game's "goatee"); chin alone chin beard without moustache (the game's "vandyke": no moustache
  is painted); lip alone moustache; sideburns alone sideburns. Sparse (the game's "wispy") when
  fill < 0.65 (wispy 0.54, the others 0.76-0.88). Any other shape is left unsaid.
- Eyebrows (rows 28-52, left half folded onto the right): per column, the alpha-weighted
  thickness in metres (alpha times the texel's height on the face), the centreline height; the
  brow is the columns whose thickness is over 1 mm. Length = x span; thickness = the median over
  the brow; peak = the thickest; arch = how far the centreline's highest point stands above the
  line between its ends; gap = twice the inner end's x. Fill as above.
  Thin < 3.7 mm median thickness, thick > 4.8 mm (tweased 3.1, combed 4.3, bushy 5.3: only three
  brows, so these thresholds are the midpoints between them); soft when fill < 0.6 (combed
  0.51, the others 0.67). Arch (2.3-2.6 mm), length (40-43 mm) and gap (28-32 mm) are the same
  for the three game brows: printed, never said. A gap under 4 mm (joined brows) is left unsaid.

The phrases' ids and their 19 translations are kept with the integration (Str::Cas<Id>); the
English is in PHRASES below.
"""

import glob
import os
import re
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dbpf  # noqa: E402
from cas_archetypes import GAME, packs, parse_cpf, parse_3idr, index_entries  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "cas_facehair.tsv")

T_OVERLAY, T_3IDR, T_TXMT, T_TXTR, T_GMDC = 0x2C1FD8A1, 0xAC506764, 0x49596978, 0x1C4A276C, 0xAC4F8687
ID_POS, ID_UV = 0x5B830781, 0xBB8307AB
N = 128
FACE_MESH = "uuModNoseNostrilsNarrWide_tslocator_gmdc"

PHRASES = {
    "CasBeardFull": "full beard",
    "CasBeardCircle": "moustache and chin beard",
    "CasBeardChin": "chin beard without moustache",
    "CasMoustache": "moustache",
    "CasSideburnsOnly": "sideburns",
    "CasStubbleLight": "light stubble",
    "CasStubbleMedium": "stubble",
    "CasStubbleHeavy": "heavy stubble",
    "CasStubbleMouthOnly": "only around the mouth and on the chin",
    "CasBeardSparse": "sparse, patchy hair",
    "CasBrowThin": "thin eyebrows",
    "CasBrowMedium": "eyebrows of medium thickness",
    "CasBrowThick": "thick eyebrows",
    "CasBrowSoft": "soft, lightly drawn hairs",
}
# The colour is not written: the mod already says it from the name's colour word ("couleur :
# noir"); the run checks that the `hairtone` property agrees with that word.
NAME_TONES = {"black": 1, "brown": 2, "blond": 3, "red": 4, "grey": 5, "gray": 5}


# ---------------------------------------------------------------- reading the game files

def head_decompress(data, want):
    """The first `want` bytes of a RefPack stream (enough for a resource's name)."""
    out = bytearray()
    i, n = 0, len(data)
    while i < n and len(out) < want:
        c0 = data[i]
        if c0 < 0x80:
            c1 = data[i + 1]
            plain, copy, off = c0 & 3, ((c0 >> 2) & 7) + 3, ((c0 & 0x60) << 3) + c1 + 1
            i += 2
        elif c0 < 0xC0:
            c1, c2 = data[i + 1], data[i + 2]
            plain, copy, off = (c1 >> 6) & 3, (c0 & 0x3F) + 4, ((c1 & 0x3F) << 8) + c2 + 1
            i += 3
        elif c0 < 0xE0:
            c1, c2, c3 = data[i + 1], data[i + 2], data[i + 3]
            plain, copy = c0 & 3, ((c0 & 0x0C) << 6) + c3 + 5
            off = ((c0 & 0x10) << 12) + (c1 << 8) + c2 + 1
            i += 4
        elif c0 < 0xFC:
            plain, copy, off = ((c0 & 0x1F) << 2) + 4, 0, 0
            i += 1
        else:
            plain, copy, off = c0 & 3, 0, 0
            i += 1
        out += data[i:i + plain]
        i += plain
        for _ in range(copy):
            out.append(out[-off])
        if c0 >= 0xFC:
            break
    return bytes(out)


def resource_head(pk, e, want=320):
    t, g, inst, ihi, o, s = e
    raw = pk.data[o:o + s]
    if (t, g, inst, ihi) in pk.compressed and len(raw) > 9 and raw[4:6] == b"\x10\xfb":
        return head_decompress(raw[9:], want)
    return raw[:want]


def res_packages():
    files = []
    for pack in packs():
        for sub in ("Sims3D", "3D"):
            files += sorted(glob.glob(os.path.join(GAME, pack, "TSData", "Res", sub, "*.package")))
    return files


def load_overlays():
    """(group, instance) -> property set of every human facial hair and eyebrow overlay."""
    sets, refs = {}, {}
    for pack in packs():
        pk = dbpf.Package(os.path.join(GAME, pack, "TSData", "Res", "Catalog", "Skins", "Skins.package"))
        for e in pk.entries:
            if e[0] == T_OVERLAY:
                c = parse_cpf(pk.read(e))
                if c and c.get("species") == 1 and c.get("subtype") in (0, 1):
                    c["_pack"] = pack
                    sets[(e[1], e[2])] = c
            elif e[0] == T_3IDR:
                refs[(e[1], e[2])] = parse_3idr(pk.read(e))
    for k, c in sets.items():
        c["_txmt"] = [r[1:] for r in refs.get(k, []) if r[0] == T_TXMT]
    return sets


class Textures:
    def __init__(self):
        self.files = res_packages()
        self.where = {}                   # (group, instance, hi) of a TXMT -> file
        self.txtr_files = []
        for f in self.files:
            has_txtr = False
            for t, g, i, hi in index_entries(f):
                if t == T_TXMT:
                    self.where[(g, i, hi)] = f
                elif t == T_TXTR:
                    has_txtr = True
            if has_txtr:
                self.txtr_files.append(f)
        self.pk = {}
        self.txtr = None

    def package(self, f):
        if f not in self.pk:
            self.pk[f] = dbpf.Package(f)
        return self.pk[f]

    def texture_name(self, key):
        f = self.where.get(tuple(key))
        if not f:
            return None
        pk = self.package(f)
        for e in pk.of_type(T_TXMT):
            if (e[1], e[2], e[3]) == tuple(key):
                d = pk.read(e)
                j = d.find(b"stdMatBaseTextureName")
                if j < 0:
                    return None
                j += len(b"stdMatBaseTextureName")
                return d[j + 1:j + 1 + d[j]].decode("latin1")      # u8-length strings
        return None

    def index_txtr(self, wanted):
        """Names of the wanted TXTRs -> their data; a later pack's copy wins."""
        self.txtr = {}
        for f in self.txtr_files:
            pk = dbpf.Package(f)
            for e in pk.of_type(T_TXTR):
                m = re.search(rb"([\w\-~#!.]+)_txtr", resource_head(pk, e))
                if m:
                    nm = m.group(1).decode("latin1").lower().split("!")[-1]
                    if nm in wanted:
                        self.txtr[nm] = pk.read(e)
        return self.txtr

    def image(self, name):
        d = self.txtr.get(name.lower())
        return decode_txtr(d) if d else None


def dxt_colors(c0, c1, four):
    def rgb(c):
        return np.array([(c >> 11 & 31) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31], float)
    a, b = rgb(c0), rgb(c1)
    if four or c0 > c1:
        return [a, b, (2 * a + b) / 3, (a + 2 * b) / 3], False
    return [a, b, (a + b) / 2, np.zeros(3)], True


def decode_dxt(data, w, h, kind):
    out = np.zeros((h, w, 4), np.uint8)
    bs = 8 if kind == 1 else 16
    p = 0
    for by in range(0, h, 4):
        for bx in range(0, w, 4):
            blk = data[p:p + bs]; p += bs
            alpha = np.full(16, 255.0)
            if kind == 3:
                bits = int.from_bytes(blk[:8], "little")
                alpha = np.array([(bits >> (4 * k) & 15) * 17 for k in range(16)], float)
                blk = blk[8:]
            elif kind == 5:
                a0, a1 = blk[0], blk[1]
                bits = int.from_bytes(blk[2:8], "little")
                if a0 > a1:
                    pal = [a0, a1] + [((7 - k) * a0 + k * a1) / 7 for k in range(1, 7)]
                else:
                    pal = [a0, a1] + [((5 - k) * a0 + k * a1) / 5 for k in range(1, 5)] + [0, 255]
                alpha = np.array([pal[bits >> (3 * k) & 7] for k in range(16)], float)
                blk = blk[8:]
            c0, c1 = struct.unpack_from("<HH", blk, 0)
            cols, transparent = dxt_colors(c0, c1, kind != 1)
            bits, = struct.unpack_from("<I", blk, 4)
            for k in range(16):
                y, x = by + k // 4, bx + k % 4
                if y < h and x < w:
                    ix = bits >> (2 * k) & 3
                    out[y, x, :3] = cols[ix]
                    out[y, x, 3] = 0 if (transparent and ix == 3) else alpha[k]
    return out


def decode_txtr(d):
    """RGBA uint8 of the largest inline image of a TXTR, or None."""
    m = re.search(rb"[\w\-~#!.]+_txtr", d[:400])
    if not m:
        return None
    i = m.end()
    w, h, fmt, _mips = struct.unpack_from("<4I", d, i)
    i += 28
    i += 1 + d[i]
    cnt, = struct.unpack_from("<I", d, i); i += 4
    best = None
    for k in range(cnt):
        t = d[i]; i += 1
        lw, lh = max(1, w >> (cnt - 1 - k)), max(1, h >> (cnt - 1 - k))
        if t == 0:
            sz, = struct.unpack_from("<I", d, i); i += 4
            best = (lw, lh, d[i:i + sz]); i += sz
        else:
            i += 1 + d[i]
    if not best:
        return None
    lw, lh, b = best
    if fmt == 1 and len(b) >= lw * lh * 4:
        a = np.frombuffer(b[:lw * lh * 4], np.uint8).reshape(lh, lw, 4)
        return a[..., [2, 1, 0, 3]].copy()
    if fmt == 2 and len(b) >= lw * lh * 3:
        a = np.frombuffer(b[:lw * lh * 3], np.uint8).reshape(lh, lw, 3)[..., ::-1]
        return np.concatenate([a, np.full((lh, lw, 1), 255, np.uint8)], 2)
    if fmt == 7 and len(b) >= lw * lh:
        g = np.frombuffer(b[:lw * lh], np.uint8).reshape(lh, lw)
        return np.stack([g * 0, g * 0, g * 0, g], 2)
    if fmt in (4, 5, 6):
        return decode_dxt(b, lw, lh, {4: 1, 5: 3, 6: 5}[fmt])
    return None


def to_grid(img):
    """Resample an image to N x N (block means, or nearest when smaller)."""
    h, w = img.shape[:2]
    f = img.astype(float) / 255.0
    if h >= N and w >= N and h % N == 0 and w % N == 0:
        return f.reshape(N, h // N, N, w // N, 4).mean((1, 3))
    ys = (np.arange(N) * h // N)
    xs = (np.arange(N) * w // N)
    return f[ys][:, xs]


# ---------------------------------------------------------------- the face's UV layout

def parse_gmdc_tris(d):
    """(positions, uvs, triangles) of the first link of a GMDC."""
    p = 4
    links, = struct.unpack_from("<I", d, p); p += 4 + 16 * links
    blocks, = struct.unpack_from("<I", d, p); p += 4 + 4 * blocks
    p += 1 + d[p]; p += 8
    p += 1 + d[p]; p += 8
    p += 1 + d[p]
    count, = struct.unpack_from("<I", d, p); p += 4
    els = []
    for _ in range(count):
        num, ident, rep, _bf, _sf, blen = struct.unpack_from("<6I", d, p); p += 24
        els.append((num, ident, rep, d[p:p + blen])); p += blen
        items, = struct.unpack_from("<I", d, p); p += 4 + 2 * items
    nl, = struct.unpack_from("<I", d, p); p += 4
    lk = []
    for _ in range(nl):
        n, = struct.unpack_from("<I", d, p); p += 4
        lk.append(struct.unpack_from("<%dH" % n, d, p)); p += 2 * n + 8
        for _ in range(3):
            m, = struct.unpack_from("<I", d, p); p += 4 + 2 * m
    ng, = struct.unpack_from("<I", d, p); p += 4
    tris = None
    for _ in range(ng):
        _pt, li = struct.unpack_from("<2I", d, p); p += 8
        p += 1 + d[p]
        fc, = struct.unpack_from("<I", d, p); p += 4
        idx = struct.unpack_from("<%dH" % fc, d, p); p += 2 * fc
        p += 4
        sc, = struct.unpack_from("<I", d, p); p += 4 + 2 * sc
        if li == 0 and tris is None:
            tris = np.array(idx).reshape(-1, 3)
    use = [els[k] for k in lk[0]]
    pos = [e for e in use if e[1] == ID_POS and e[3]][0]
    uv = [e for e in use if e[1] == ID_UV and e[2] == 0 and e[3]][0]
    P = np.frombuffer(pos[3], "<f4").reshape(pos[0], 3).astype(float)
    U = np.frombuffer(uv[3], "<f4").reshape(uv[0], 2).astype(float)
    return P, U, tris


def face_grid():
    """N x N x 3: the face position under each texel (NaN where no skin)."""
    pk = dbpf.Package(os.path.join(GAME, "Base", "TSData", "Res", "Sims3D", "CASFace.package"))
    for e in pk.of_type(T_GMDC):
        d = pk.read(e)
        if FACE_MESH.encode() in d[:400]:
            P, U, T = parse_gmdc_tris(d)
            break
    else:
        raise SystemExit("face mesh not found")
    pos = np.full((N, N, 3), np.nan)
    for t in T:
        a, b, c = U[t] * N
        lo = np.floor(np.minimum(np.minimum(a, b), c)).astype(int)
        hi = np.ceil(np.maximum(np.maximum(a, b), c)).astype(int)
        xs, ys = np.meshgrid(np.arange(max(lo[0], 0), min(hi[0], N)) + .5,
                             np.arange(max(lo[1], 0), min(hi[1], N)) + .5)
        M = np.array([[b[0] - a[0], c[0] - a[0]], [b[1] - a[1], c[1] - a[1]]])
        if abs(np.linalg.det(M)) < 1e-12 or xs.size == 0:
            continue
        q = np.stack([xs - a[0], ys - a[1]], -1) @ np.linalg.inv(M).T
        w1, w2 = q[..., 0], q[..., 1]
        w0 = 1 - w1 - w2
        m = (w0 >= -1e-3) & (w1 >= -1e-3) & (w2 >= -1e-3)
        X = w0[..., None] * P[t[0]] + w1[..., None] * P[t[1]] + w2[..., None] * P[t[2]]
        pos[(ys[m] - .5).astype(int), (xs[m] - .5).astype(int)] = X[m]
    return pos


# ---------------------------------------------------------------- measures

ROWS, COLS = np.mgrid[0:N, 0:N]
DIST = np.abs(COLS - (N - 1) / 2)
ZONES = {
    "lip": (ROWS >= 72) & (ROWS <= 93) & (DIST < 26),
    "chin": (ROWS >= 97) & (ROWS <= 118) & (DIST < 26),
    "jaw": (ROWS >= 78) & (ROWS <= 118) & (DIST >= 26) & (DIST < 60),
    "sideburns": (ROWS >= 38) & (ROWS <= 78) & (DIST >= 40),
}


def hair_measures(A):
    painted = A > 0.04
    dens = float(np.percentile(A[painted], 99)) if painted.any() else 0.0
    fill = float(A[painted].mean() / dens) if dens else 0.0
    cover = {z: float((A[m] > 0.25).mean()) for z, m in ZONES.items()}
    touch = {z: float((A[m] > 0.04).mean()) for z, m in ZONES.items()}
    return {"density": dens, "fill": fill, "cover": cover, "touch": touch}


ZONE_ON = 0.1        # a zone is part of the shape when 10 % of it is covered (the others are at 0-1 %)


def hair_phrases(ms):
    touch = {z for z, v in ms["touch"].items() if v >= ZONE_ON}
    if ms["density"] < 0.75:
        # Stubble: no texel painted solid. How dense, then where when it is not the whole lower face.
        d = ms["density"]
        out = ["CasStubbleLight" if d < 0.23 else "CasStubbleMedium" if d < 0.36 else "CasStubbleHeavy"]
        if touch == {"lip", "chin"}:
            out.append("CasStubbleMouthOnly")
        elif touch != set(ZONES):
            return []                     # a stubble of another shape: not said rather than wrong
        return out
    on = {z for z, v in ms["cover"].items() if v >= ZONE_ON}
    if {"lip", "chin", "jaw"} <= on:
        out = ["CasBeardFull"]
    elif on == {"lip", "chin"}:
        out = ["CasBeardCircle"]
    elif on == {"chin"}:
        out = ["CasBeardChin"]
    elif on == {"lip"}:
        out = ["CasMoustache"]
    elif on == {"sideburns"}:
        out = ["CasSideburnsOnly"]
    else:
        return []
    if ms["fill"] < 0.65:
        out.append("CasBeardSparse")
    return out


def brow_measures(A, pos):
    rows = slice(28, 53)
    a = A[rows]
    a = np.maximum(a[:, :N // 2], a[:, N // 2:][:, ::-1])     # both brows folded on the left one
    z = pos[rows, :N // 2, 2]
    x = pos[rows, :N // 2, 0]
    dz = np.abs(np.gradient(np.where(np.isnan(z), np.nanmean(z), z), axis=0))
    thick = np.nansum(a * dz, axis=0)                          # metres of brow, per column
    cols = np.nonzero(thick > 0.001)[0]
    if not len(cols):
        return None
    wsum = a.sum(0)
    zc = np.array([np.nansum(a[:, c] * z[:, c]) / wsum[c] if wsum[c] else np.nan for c in range(a.shape[1])])
    xc = np.nanmedian(x, axis=0)
    xs, zs = xc[cols], zc[cols]
    ok = ~np.isnan(xs) & ~np.isnan(zs)
    xs, zs = xs[ok], zs[ok]
    o = np.argsort(xs)
    xs, zs = xs[o], zs[o]
    line = zs[0] + (zs[-1] - zs[0]) * (xs - xs[0]) / max(xs[-1] - xs[0], 1e-9)
    painted = a > 0.04
    dens = float(np.percentile(a[painted], 99))
    return {"length": float(xs[-1] - xs[0]), "thick": float(np.median(thick[cols])),
            "peak": float(thick.max()), "arch": float((zs - line).max()),
            "slope": float(zs[-1] - zs[0]), "gap": float(2 * xs[0]),
            "fill": float(a[painted].mean() / dens)}


def brow_phrases(ms):
    if ms["gap"] < 0.004:
        return []                         # joined brows: none in the game, not calibrated
    out = ["CasBrowThin" if ms["thick"] < 0.0037 else "CasBrowThick" if ms["thick"] > 0.0048
           else "CasBrowMedium"]
    if ms["fill"] < 0.6:
        out.append("CasBrowSoft")
    return out


# ---------------------------------------------------------------- calibration by names

def expected(name):
    """The shape the internal name promises (None: the name says nothing sure)."""
    n = name.lower()
    for tok, ph in (("stubble1", "CasStubbleLight"), ("stubble2", "CasStubbleMedium"),
                    ("stubble3", "CasStubbleHeavy"), ("stubble4", "CasStubbleHeavy"),
                    ("beard", "CasBeardFull"), ("goatee", "CasBeardCircle"),
                    ("mustache", "CasMoustache"), ("moustache", "CasMoustache"),
                    ("sideburn", "CasSideburnsOnly"), ("wispy", "CasBeardSparse"),
                    ("bushy", "CasBrowThick"), ("tweased", "CasBrowThin"), ("tweezed", "CasBrowThin"),
                    ("thin", "CasBrowThin"), ("thick", "CasBrowThick"), ("unibrow", "CasBrowUnibrow")):
        if tok in n:
            return ph
    return None


def main(argv):
    if not GAME:
        raise SystemExit("game folder not found (set SIMS2_GAME)")
    sets = load_overlays()
    tex = Textures()
    names = {}
    for k, c in sets.items():
        nm = tex.texture_name(c["_txmt"][0]) if c["_txmt"] else None
        c["_tex"] = nm
        if nm:
            names[nm.lower()] = k
    tex.index_txtr(set(names))
    pos = face_grid()

    if argv[:1] == ["--show"]:
        want = argv[1].lower()
        for k, c in sets.items():
            if want in c.get("name", "").lower():
                A = to_grid(tex.image(c["_tex"]))[..., 3]
                print(c["name"])
                for r in range(28, 121, 2):
                    print("%3d " % r + "".join(" .:-=+*#%@"[min(9, int(A[r:r + 2, x:x + 2].mean() * 10))]
                                               for x in range(0, N, 2)))
        return

    rows, agree, judged, missing = [], 0, 0, []
    tones_checked = tones_agree = 0
    for (g, i), c in sorted(sets.items(), key=lambda kv: kv[1].get("name", "")):
        img = tex.image(c["_tex"]) if c["_tex"] else None
        name = c.get("name", "")
        if img is None:
            missing.append(name)
            continue
        A = to_grid(img)[..., 3]
        if c["subtype"] == 0:
            ms = hair_measures(A)
            ph = hair_phrases(ms)
            info = "dens %.2f fill %.2f cover %s touch %s" % (
                ms["density"], ms["fill"],
                " ".join("%s %.2f" % kv for kv in ms["cover"].items()),
                " ".join("%s %.2f" % kv for kv in ms["touch"].items()))
        else:
            ms = brow_measures(A, pos)
            ph = brow_phrases(ms) if ms else []
            info = " ".join("%s %.4f" % kv for kv in ms.items()) if ms else "empty"
        tone = c.get("hairtone", "")
        tn = int(tone[:8], 16) if isinstance(tone, str) and re.fullmatch(r"[0-9a-fA-F]{8}-.*", tone) else 0
        word = name.rsplit("_", 1)[-1].lower()
        if word in NAME_TONES:
            tones_checked += 1
            tones_agree += NAME_TONES[word] == tn
        exp = expected(name)
        if exp:
            judged += 1
            agree += exp in ph
        mark = "" if not exp else ("ok" if exp in ph else "DIFF(%s)" % exp)
        print("%-28s %-40s %-10s %s" % (name, ",".join(ph), mark, info))
        rows.append("0x%08X\t0x%08X\t0x%08X\t%s" % (T_OVERLAY, g, i, ",".join(ph)))

    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("# Create a Sim's facial hair and eyebrows (texture overlays): type, group, instance, phrase ids\n")
        fh.write("# (Str::<Id>), the shape read from the texture by tools/cas_facehair.py (the colour is the name's word).\n")
        fh.write("\n".join(rows) + "\n")
    print("%d overlays, %d written (%d with a phrase), %d without texture %s; names agreeing %d / %d;"
          " hairtone agreeing with the name's colour %d / %d"
          % (len(sets), len(rows), sum(not r.endswith("\t") for r in rows), len(missing), missing,
             agree, judged, tones_agree, tones_checked))


if __name__ == "__main__":
    main(sys.argv[1:])
