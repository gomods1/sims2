"""Describe Create a Sim's makeup, glasses and jewelry from the game's textures and meshes.

  python -X utf8 tools/cas_makeup.py                  write tools/cas_makeup.tsv
  python -X utf8 tools/cas_makeup.py --show WORD      print the measures of the families whose
                                                       representative's name contains WORD
  python -X utf8 tools/cas_makeup.py --check          compare with the internal names (colour
                                                       words, sun / clear lenses, side, kind)

About 30 seconds. Static analysis of the installed game only (reads the packages, never writes
them); SIMS2_GAME overrides the game folder (tools/cas_clothes.py).

What the grids caption (seen in the game on 2026-12-07): the makeup, glasses and jewelry grids
caption each cell with the "family" GUID their property sets share (one design in several ages or
genders). The mod finds the family in nav/cas_words_data.h (kMakeup, written by tools/cas_words.py
from tools/cas_makeup.tsv) and speaks its phrases.

Files (verified on the Legacy Collection, 2026-12-07):
- Texture overlays 0x2C1FD8A1 (binary CPF, STRUCTS.md "Create a Sim"): `subtype` 2 lipstick,
  4 costume makeup, 6 blush, 7 eyeliner and eyeshadow (the page tells them apart by `bin`),
  `materialkeyidx` the TXMT in the 3IDR (same group and instance). The TXMT names a 128 x 128
  face texture: RGB the pigment, alpha how much of it covers the skin (the colour runs on past
  the alpha, so only the alpha says where it shows). Face UV layout: forehead above y 36 (of 128),
  eyes 36-54, cheeks and nose 54-80, mouth 80-98 (x 40-88), chin under it; x 16-111 is the face,
  outside it the neck and ears (a hickey sits at x 2-13, y 102-118).
- Mesh overlays 0x0C1FE246: `subtype` 5 glasses (with snorkels, goggles, eye patches, a monocle,
  a nose ring and vampire teeth), 8 jewelry (EP6 Skins.package, EP7-9 Jewelry.package);
  `shapekeyidx` the SHPE, `override<k>subset` / `override<k>resourcekeyidx` each mesh group's
  TXMT. Meshes are GMDCs in the Sims*.package of each pack (tools/cas_clothes.py has the layout);
  space: x the Sim's right (a left earring "accl..." sits at x < 0), +y the front, z up. A
  lens's TXMT has no texture: stdMatDiffCoef is its colour, stdMatUntexturedDiffAlpha its
  opacity (clear lenses 0.3-0.5 grey, sunglasses 0.69-0.79); some later lenses are textures.
  Jewelry's TXMTs tint a shared metal texture ("shineymetal2") with stdMatDiffCoef
  (1, 0.87, 0.37 for gold). Skeleton joints (the dominant one per vertex): 7 head, 5/4/3 chest
  and spine (necklaces), 13 / 28 the right / left wrist, 14-23 / 29-38 the hands and fingers.

Method:
- Makeup: the pigment's colours are the texels where the alpha is at least half its peak,
  clustered as tools/cas_clothes.py does (k-means in Lab), named with its colour names (pinks and
  plums read more finely: lipsticks are mostly reds). Relative to the other items of the same
  kind (lipsticks with lipsticks...): the darkest third is "dark", the lightest third "light".
  A peak alpha under 0.55 is a "sheer" touch; a strong fine-grained contrast in the covered texels
  is "glitter". Where it lies (costume makeup, blush, eye makeup reaching the cheeks) from the
  covered texels per face zone; many small separate patches are "small spots".
- Glasses: one lens's outline (x > 0, in the x-z plane): its convex hull fills ~0.9 of its box for
  rectangles, ~0.76 for circles; wider at the top than at the bottom (by 20 %+) is a drop
  (aviator); wider than 1.3 x its height is oval. Lens width over 55 mm is oversized; under 22 mm
  high narrow. The frame: no frame vertices round the lens (the front's height under 0.6 of the
  lens's) is rimless; the ring's band over 4 mm thick. Lenses: opacity 0.6+ or a dark texture are
  sunglasses, with their colour when it has one; else clear (tinted when coloured).
- Jewelry: the body part from the dominant joint (wrist: bracelet or watch, fingers: ring, the
  thumb's joints: thumb ring, chest: necklace, head: earring when |x| > 5.5 cm, else a facial
  piercing, named by its mesh: nose, lip, eyebrow); the side from x; the style from the mesh's
  name (hoop, stud, chandelier...). Earrings: under 1.2 cm tall "close to the lobe", over 2.5 cm
  "hangs below the ear"; necklaces: a drop under 7.5 cm "close to the neck", over 10 cm "down on
  the chest"; bracelets wider than 4 cm along the arm "wide". Colours from the textures the mesh's
  UVs cover, tinted by the material: gold-like (hue 30-60, saturation 0.3-0.85) and silver-like
  (grey, bright) are said as metal; other colours as colours, a separate "color" / gem group as the
  stone's.
"""

import argparse
import os
import re
import struct
import sys
from collections import defaultdict

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cas_clothes as cc  # noqa: E402
from cas_archetypes import parse_cpf, parse_3idr  # noqa: E402

OUT = os.path.join(HERE, "cas_makeup.tsv")
T_TEX, T_MESH, T_3IDR = 0x2C1FD8A1, 0x0C1FE246, 0xAC506764
KINDS = {(T_TEX, 2): "lipstick", (T_TEX, 4): "costume", (T_TEX, 6): "blush", (T_TEX, 7): "eyes",
         (T_MESH, 5): "glasses", (T_MESH, 8): "jewelry"}

# Id -> English (Str::<Id>, util/strings_table.h). The colours are tools/cas_clothes.py's
# CasClothCol<Colour>.
ENGLISH = {
    "CasMakeShadeLight": "light %s",
    "CasMakeShadeDark": "dark %s",
    "CasMakeSheer": "sheer touch",
    "CasMakeGlitter": "glitter",
    "CasMakeWholeFace": "whole face",
    "CasMakeForehead": "forehead",
    "CasMakeAroundEyes": "around the eyes",
    "CasMakeCheeks": "cheeks",
    "CasMakeMouth": "mouth",
    "CasMakeChin": "chin and jaw",
    "CasMakeNeck": "neck",
    "CasMakeSpots": "small spots",
    "CasMakeThinLine": "thin line",
    "CasMakeWide": "wide",
    "CasGlassSun": "sunglasses",
    "CasGlassClear": "clear lenses",
    "CasGlassTinted": "tinted lenses",
    "CasGlassGoggles": "goggles",
    "CasGlassSnorkel": "diving mask and snorkel",
    "CasGlassMonocle": "monocle",
    "CasGlassEyePatch": "eye patch",
    "CasGlassMask": "mask",
    "CasGlassFangs": "fangs",
    "CasGlassRound": "round lenses",
    "CasGlassOval": "oval lenses",
    "CasGlassRect": "rectangular lenses",
    "CasGlassDrop": "drop-shaped lenses, aviator style",
    "CasGlassBig": "oversized",
    "CasGlassNarrow": "narrow",
    "CasGlassRimless": "rimless",
    "CasGlassThinFrame": "thin frame",
    "CasGlassThickFrame": "thick frame",
    "CasGlassFrameLabel": "frame:",
    "CasGlassLensLabel": "lenses:",
    "CasGlassTortoise": "tortoiseshell",
    "CasJewEarring": "earring",
    "CasJewBracelet": "bracelet",
    "CasJewWatch": "watch",
    "CasJewNecklace": "necklace",
    "CasJewChoker": "choker",
    "CasJewRing": "ring",
    "CasJewThumbRing": "thumb ring",
    "CasJewNose": "nose piercing",
    "CasJewLip": "lip piercing",
    "CasJewBrow": "eyebrow piercing",
    "CasJewLeft": "on the left",
    "CasJewRight": "on the right",
    "CasJewMiddle": "in the middle",
    "CasJewHoop": "hoop",
    "CasJewStud": "stud",
    "CasJewChandelier": "chandelier",
    "CasJewFan": "fan-shaped",
    "CasJewShell": "shells",
    "CasJewBeads": "beads",
    "CasJewChain": "chain",
    "CasJewCharm": "with a charm",
    "CasJewTooth": "with a tooth",
    "CasJewFlower": "with a flower",
    "CasJewGem": "with a stone",
    "CasJewShort": "close to the lobe",
    "CasJewLong": "hangs below the ear",
    "CasJewNeckShort": "close to the neck",
    "CasJewNeckLong": "down on the chest",
    "CasJewWide": "wide",
    "CasJewGold": "gold-coloured",
    "CasJewSilver": "silver-coloured",
    "CasJewStoneLabel": "stone:",
}
COLOURS = cc.COLOURS
COL = {c: "CasClothCol" + c for c in COLOURS}
LABELS = ("CasGlassFrameLabel", "CasGlassLensLabel", "CasJewStoneLabel")


# ---------------------------------------------------------------- reading

def prop(txmt, key):
    """A TXMT property's value (length-prefixed strings: name, then value)."""
    m = re.search(re.escape(key).encode() + rb".([\w.,+\-]+)", txmt, re.S)
    return m.group(1).decode() if m else None


def material(res, ref, textures):
    """dict(tex: RGBA array or None, diff: rgb 0..1, alpha: opacity) of a TXMT reference."""
    d = res.get(ref) if ref else None
    if not d:
        return None
    diff = prop(d, "stdMatDiffCoef")
    try:
        rgb = np.array([float(x) for x in diff.split(",")[:3]]) if diff else np.ones(3)
    except ValueError:
        rgb = np.ones(3)
    try:
        alpha = float(prop(d, "stdMatUntexturedDiffAlpha") or 1)
    except ValueError:
        alpha = 1.0
    name = cc.txmt_texture(d)
    tex = None
    if name:
        key = name.lower()
        if key not in textures:
            hit = res.txtr.get(key)
            textures[key] = cc.decode_txtr(hit[0].read(hit[1])) if hit else None
        tex = textures[key]
    return dict(tex=tex, diff=rgb, alpha=alpha, texname=name)


def load_sets():
    """The overlay sets of the kinds described, the latest pack's copy of each key, with refs."""
    sets, refs = {}, {}
    for pack in sorted(cc.packs(), key=cc.pack_order):
        for sub in ("Skins", "Bins"):
            d = os.path.join(cc.GAME, pack, "TSData", "Res", "Catalog", sub)
            if not os.path.isdir(d):
                continue
            for f in sorted(os.listdir(d)):
                if not f.endswith(".package"):
                    continue
                pk = cc.Pkg(os.path.join(d, f))
                for e in pk.entries:
                    if e[0] in (T_TEX, T_MESH):
                        c = parse_cpf(pk.read(e)) or {}
                        if (e[0], c.get("subtype")) in KINDS and c.get("species", 1) == 1 and c.get("family"):
                            c["_type"] = e[0]
                            sets[(e[0], e[1], e[2])] = c
                    elif e[0] == T_3IDR:
                        refs[(e[1], e[2])] = parse_3idr(pk.read(e))
    for (t, g, i), c in sets.items():
        c["_refs"] = refs.get((g, i), [])
    return sets


AGE_ORDER = ("uf", "um", "af", "am", "ef", "em", "tf", "tm", "cu", "cf", "cm", "pu", "pf", "pm")


def representative(members):
    def rank(c):
        n = str(c.get("name", "")).lower()
        return AGE_ORDER.index(n[:2]) if n[:2] in AGE_ORDER else len(AGE_ORDER)
    return min(members, key=rank)


# ---------------------------------------------------------------- colours

def hsv(rgb):
    x = np.asarray(rgb, float) / 255.0
    mx, mn = x.max(), x.min()
    s = (mx - mn) / mx if mx > 0 else 0.0
    d = max(mx - mn, 1e-6)
    r, g, b = x
    h = (((g - b) / d) % 6 if mx == r else (b - r) / d + 2 if mx == g else (r - g) / d + 4) * 60
    return h, s, mx


def colour_name(rgb):
    """A colour name for a pigment's colour (cas_clothes's names; pinks and plums read finer)."""
    h, s, v = hsv(rgb)
    name = COLOURS[cc.colour_names(np.asarray(rgb, float)[None])[0]]
    if s >= 0.25 and v >= 0.2:
        if 335 <= h < 352:
            name = "Pink" if v >= 0.5 else "Red"
        elif 300 <= h < 335:
            name = "Pink" if v >= 0.4 else "Purple"
    return name


def clusters(rgb, k=4):
    """[(name, share, mean rgb)] of the pixels, near shades folded, largest first, 15 %+ each."""
    if len(rgb) < 8:
        if not len(rgb):
            return []
        m = rgb.mean(0)
        return [(colour_name(m), 1.0, m)]
    rng = np.random.default_rng(0)
    if len(rgb) > 6000:
        rgb = rgb[rng.choice(len(rgb), 6000, replace=False)]
    lab = cc.to_lab(rgb)
    X = lab * np.array([0.5, 1, 1])
    C = X[rng.choice(len(X), min(k, len(X)), replace=False)]
    for _ in range(15):
        lbl = np.argmin(((X[:, None, :] - C[None]) ** 2).sum(2), 1)
        C = np.array([X[lbl == j].mean(0) if (lbl == j).any() else C[j] for j in range(len(C))])
    groups = {}
    for j in range(len(C)):
        mm = lbl == j
        if not mm.any():
            continue
        Ls = lab[mm, 0]
        rep = rgb[mm][np.argsort(Ls)[int(0.6 * (mm.sum() - 1))]]
        name = colour_name(rep)
        sh, acc = groups.get(name, (0.0, np.zeros(3)))
        groups[name] = (sh + mm.mean(), acc + rgb[mm].sum(0))
    out = []
    for name, (sh, acc) in sorted(groups.items(), key=lambda t: -t[1][0]):
        out.append((name, sh, acc / max(sh * len(rgb), 1)))
    kept = []
    for name, sh, m in out:
        for i, (k2, s2, m2) in enumerate(kept):
            if frozenset((k2, name)) in cc.NEAR:
                kept[i] = (k2, s2 + sh, m2)
                break
        else:
            kept.append((name, sh, m))
    kept.sort(key=lambda t: -t[1])
    return [t for t in kept if t[1] >= 0.15][:3]


def metal(rgb):
    """'gold' / 'silver' for a metal-like colour, else None."""
    h, s, v = hsv(rgb)
    if 28 <= h < 62 and 0.3 <= s <= 0.85 and v >= 0.45:
        return "gold"
    if s < 0.14 and v >= 0.4:
        return "silver"
    return None


def lightness(rgb):
    return float(cc.to_lab(np.asarray(rgb, float)[None])[0, 0])


# ---------------------------------------------------------------- makeup

ZONES = ("forehead", "eyes", "cheeks", "mouth", "chin", "neck")
ZONE_ID = {"forehead": "CasMakeForehead", "eyes": "CasMakeAroundEyes", "cheeks": "CasMakeCheeks",
           "mouth": "CasMakeMouth", "chin": "CasMakeChin", "neck": "CasMakeNeck"}


def zone_masks(n):
    y, x = np.mgrid[0:n, 0:n] * (128.0 / n)
    face = (x >= 16) & (x < 112)
    mouth = face & (y >= 80) & (y < 98) & (x >= 40) & (x < 88)
    return {
        "forehead": face & (y < 36),
        "eyes": face & (y >= 36) & (y < 54),
        "cheeks": face & (y >= 54) & (y < 80),
        "mouth": mouth,
        "chin": face & (((y >= 80) & (y < 98) & ~mouth) | (y >= 98)),
        "neck": ~face,
    }


def blobs(mask):
    """Sizes of the 4-connected patches of a boolean mask."""
    seen = np.zeros_like(mask, bool)
    h, w = mask.shape
    sizes = []
    for y0, x0 in zip(*np.nonzero(mask)):
        if seen[y0, x0]:
            continue
        stack, n = [(y0, x0)], 0
        seen[y0, x0] = True
        while stack:
            y, x = stack.pop()
            n += 1
            for yy, xx in ((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)):
                if 0 <= yy < h and 0 <= xx < w and mask[yy, xx] and not seen[yy, xx]:
                    seen[yy, xx] = True
                    stack.append((yy, xx))
        sizes.append(n)
    return sizes


def measure_makeup(c, res, textures):
    refs = c["_refs"]
    mi = int(c.get("materialkeyidx", -1))
    mat = material(res, refs[mi], textures) if 0 <= mi < len(refs) else None
    if not mat or mat["tex"] is None:
        return None
    img = mat["tex"].astype(float)
    a = img[:, :, 3] / 255.0
    peak = float(a.max())
    if peak < 0.05 or (a >= 0.06).sum() < 5:
        return None
    core = a >= max(0.3 * peak, 0.06)
    rgb = np.clip(img[core][:, :3] * mat["diff"] / max(mat["diff"].max(), 1e-6), 0, 255)
    cols = clusters(rgb)
    shown = a >= 0.12 * max(peak, 0.4)
    zm = zone_masks(a.shape[0])
    zones = {z: float((shown & m).sum()) / max(m.sum(), 1) for z, m in zm.items()}
    share = {z: float((shown & m).sum()) / max(shown.sum(), 1) for z, m in zm.items()}
    sizes = blobs(shown)
    # Glitter: fine-grained lightness contrast inside the covered texels.
    lum = img[:, :, :3].mean(2)
    pad = np.pad(lum, 1, mode="edge")
    box = sum(pad[1 + dy:1 + dy + lum.shape[0], 1 + dx:1 + dx + lum.shape[1]]
              for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9.0
    inner = core & (a >= 0.3)
    grain = float(np.abs(lum - box)[inner].mean()) if inner.sum() > 20 else 0.0
    return dict(cols=cols, peak=peak, zones=zones, share=share, blobs=sizes, area=int(shown.sum()),
                grain=grain, L=lightness(cols[0][2]) if cols else 50.0)


def describe_makeup(kind, m, rel):
    """The colours first ("dark red"), then where it lies and how it shows."""
    ids = []
    for i, (name, share, rgb) in enumerate(m["cols"]):
        if i and share < 0.25:
            continue
        if i == 0 and name not in ("Black", "White", "Navy", "Beige") and kind != "costume":
            if m["L"] <= rel["dark"]:
                ids.append("CasMakeShadeDark")
            elif m["L"] >= rel["light"]:
                ids.append("CasMakeShadeLight")
        ids.append(COL[name])
    z = m["zones"]
    if kind in ("costume", "blush", "eyes"):
        face = [x for x in ("forehead", "eyes", "cheeks", "chin") if z[x] >= 0.4]
        if len(face) == 4:
            ids.append("CasMakeWholeFace")
        else:
            home = {"blush": "cheeks", "eyes": "eyes"}.get(kind)
            for x in ZONES:
                if x != home and (m["share"][x] >= 0.2 or z[x] >= 0.25) and (z[x] >= 0.03 or m["share"][x] >= 0.5):
                    ids.append(ZONE_ID[x])
        if len(m["blobs"]) >= 4 and np.median(m["blobs"]) < 60:
            ids.append("CasMakeSpots")
    if kind == "eyes":
        if m["area"] <= rel["thin"]:
            ids.append("CasMakeThinLine")
        elif m["area"] >= rel["wide"]:
            ids.append("CasMakeWide")
    if m["peak"] < 0.55:
        ids.append("CasMakeSheer")
    if m["grain"] >= rel["glitter"]:
        ids.append("CasMakeGlitter")
    return ids


# ---------------------------------------------------------------- meshes

def mesh_of(c, res):
    refs = c["_refs"]
    si = int(c.get("shapekeyidx", -1))
    sh = res.get(refs[si]) if 0 <= si < len(refs) else None
    name = cc.parse_shpe(sh) if sh else None
    if not name:
        return None, {}
    hit = res.gmdc.get(name.lower())
    try:
        groups = cc.parse_gmdc(hit[0].read(hit[1])) if hit else {}
    except Exception:
        groups = {}
    return name, groups


def subset_materials(c, res, textures):
    out = {}
    refs = c["_refs"]
    for k in range(int(c.get("numoverrides", 0))):
        sub = str(c.get("override%dsubset" % k, "")).lower()
        ri = int(c.get("override%dresourcekeyidx" % k, -1))
        if 0 <= ri < len(refs) and refs[ri][0] == 0x49596978:
            m = material(res, refs[ri], textures)
            if m:
                out[sub] = m
    return out


def uv_mask(g, tex):
    """The texels a mesh group's triangles cover (the whole texture when they cover too few)."""
    from PIL import Image, ImageDraw
    h, w = tex.shape[:2]
    img = Image.new("L", (w, h), 0)
    dr = ImageDraw.Draw(img)
    F = g["faces"]
    F = F[(F < len(g["uv"])).all(1)]
    for t in F:
        uv = g["uv"][t]
        if np.ptp(uv[:, 0]) > 0.5 or np.ptp(uv[:, 1]) > 0.5:
            continue
        uv = uv % 1.0
        dr.polygon([(a * w, b * h) for a, b in uv], fill=255)
    mask = np.asarray(img) > 0
    return mask if mask.sum() >= 4 else np.ones((h, w), bool)


def group_colours(g, mat):
    """The colours a group shows: its texels under its UVs (tinted by the material), else the
    material's own colour. [(name, share, rgb)]."""
    if mat is None:
        return []
    tint = mat["diff"]
    if mat["tex"] is None:
        return [(colour_name(tint * 255), 1.0, tint * 255)]
    tex = mat["tex"]
    px = tex[uv_mask(g, tex)]
    px = px[px[:, 3] >= 100] if (px[:, 3] >= 100).sum() >= 4 else px
    rgb = np.clip(px[:, :3].astype(float) * tint, 0, 255)
    return clusters(rgb)


def outline(P):
    """(width, height, fill of the convex hull in its box, top width / bottom width) of x-z points."""
    if len(P) < 4:
        return None
    pts = P[:, [0, 2]]
    w, h = np.ptp(pts[:, 0]), np.ptp(pts[:, 1])
    if w <= 0 or h <= 0:
        return None
    pts = pts[np.lexsort((pts[:, 1], pts[:, 0]))]

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lower, upper = [], []
    for p in pts:
        while len(lower) >= 2 and cross(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(tuple(p))
    for p in pts[::-1]:
        while len(upper) >= 2 and cross(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(tuple(p))
    hull = np.array(lower[:-1] + upper[:-1])
    area = 0.5 * abs(np.dot(hull[:, 0], np.roll(hull[:, 1], 1)) - np.dot(hull[:, 1], np.roll(hull[:, 0], 1)))
    zc = (pts[:, 1] - pts[:, 1].min()) / h
    top = np.ptp(pts[zc > 0.75, 0]) if (zc > 0.75).sum() > 1 else 0.0
    bot = np.ptp(pts[zc < 0.25, 0]) if (zc < 0.25).sum() > 1 else 0.0
    return w, h, area / (w * h), (top / bot if bot > 0 else 9.0)


def words(mesh):
    """A mesh name's CamelCase words, lower case ("ufAccLEarRingHoopLarge" -> [..., hoop, large])."""
    return [x.lower() for x in re.findall(r"[A-Z][a-z]+|[a-z]+", mesh or "")]


def measure_glasses(c, res, textures):
    mesh, groups = mesh_of(c, res)
    mats = subset_materials(c, res, textures)
    name = str(c.get("name", "")).lower()
    w = words(mesh) + re.findall(r"[a-z]+", name)
    out = dict(mesh=mesh, kind=None, facts={})
    for key, kind in (("snorkel", "CasGlassSnorkel"), ("goggle", "CasGlassGoggles"), ("monocle", "CasGlassMonocle"),
                      ("eyepatch", "CasGlassEyePatch"), ("patch", "CasGlassEyePatch"), ("mask", "CasGlassMask"),
                      ("teeth", "CasGlassFangs"), ("nosering", "CasJewNose")):
        if any(key in x for x in w):
            out["kind"] = kind
            break
    lens_key = next((k for k in mats if "lens" in k), None)
    lens = groups.get(lens_key) if lens_key else None
    lm = mats.get(lens_key) if lens_key else None
    # The lenses' look: an untextured material's colour and opacity, or a texture's.
    if lm is not None:
        if lm["tex"] is not None:
            # A lens texture: the texels its UVs cover (a dark texture of middling opacity is
            # still a sunglass lens: the designer and retro lenses, alpha about 0.5).
            px = lm["tex"][uv_mask(lens, lm["tex"])] if lens is not None else lm["tex"].reshape(-1, 4)
            px = px.astype(float)
            opac = float(px[:, 3].mean() / 255.0)
            rgb = px[:, :3].mean(0) * lm["diff"]
        else:
            opac = lm["alpha"]
            rgb = lm["diff"] * 255
        out["facts"].update(lens_rgb=rgb.round(), lens_alpha=round(opac, 2))
        h, s, v = hsv(rgb)
        dark = opac >= 0.6 or (lm["tex"] is not None and v < 0.45 and opac >= 0.4)
        coloured = s >= 0.3 and v >= 0.12
        out["lens"] = ("sun" if dark else "tinted" if coloured else "clear", colour_name(rgb) if coloured else None)
    if lens is not None:
        P = lens["pos"]
        o = outline(P[P[:, 0] > 0.004])
        if o:
            out["facts"].update(lens_w=round(o[0] * 1000), lens_h=round(o[1] * 1000), fill=round(o[2], 2),
                                topbot=round(o[3], 2))
            out["outline"] = o
            # The frame round the lens: the frame groups' vertices in front, within the lens's x span.
            front = []
            for gname, g in groups.items():
                if gname == lens_key or "lens" in gname:
                    continue
                Q = g["pos"]
                sel = (Q[:, 1] >= P[:, 1].min() - 0.006) & (Q[:, 0] > 0.004) & (Q[:, 0] <= P[:, 0].max() + 0.004)
                if sel.any():
                    front.append(Q[sel])
            if front:
                F = np.concatenate(front)
                fh = np.ptp(F[:, 2])
                band = max(F[:, 2].max() - P[:, 2].max(), P[:, 2].min() - F[:, 2].min(), 0)
                out["facts"].update(front_h=round(fh * 1000), band=round(band * 1000, 1))
                out["frame"] = "rimless" if fh < 0.6 * o[1] else "thick" if band >= 0.004 else "thin"
            else:
                out["frame"] = "rimless"
    # The frame's colours: the largest textured group other than the lenses.
    best = None
    for gname, g in groups.items():
        if "lens" in gname:
            continue
        m = mats.get(gname)
        if m is None:
            continue
        if best is None or len(g["pos"]) > len(best[0]["pos"]):
            best = (g, m)
    if best:
        out["frame_cols"] = group_colours(*best)
    return out


def describe_glasses(m):
    ids = []
    lens = m.get("lens")
    kind = m.get("kind")
    if kind:
        ids.append(kind)
    elif lens:
        ids.append({"sun": "CasGlassSun", "tinted": "CasGlassTinted", "clear": "CasGlassClear"}[lens[0]])
    o = m.get("outline")
    if o and kind in (None, "CasGlassGoggles"):
        w, h, fill, tb = o
        if fill >= 0.86:
            ids.append("CasGlassRect")
        elif tb >= 1.25 and fill < 0.86:
            ids.append("CasGlassDrop")
        elif w / h >= 1.3:
            ids.append("CasGlassOval")
        else:
            ids.append("CasGlassRound")
        if w >= 0.055:
            ids.append("CasGlassBig")
        elif h <= 0.022:
            ids.append("CasGlassNarrow")
        fr = m.get("frame")
        if fr:
            ids.append({"rimless": "CasGlassRimless", "thin": "CasGlassThinFrame", "thick": "CasGlassThickFrame"}[fr])
    cols = m.get("frame_cols") or []
    if cols:
        names = [n for n, s, _ in cols]
        if kind is None or kind == "CasGlassGoggles":
            ids.append("CasGlassFrameLabel")
        if len(names) >= 2 and set(names[:2]) <= {"Brown", "Orange", "Black", "Beige", "Red"} and "Brown" in names[:2]:
            ids.append("CasGlassTortoise")
        ids += [COL[n] for n in names]
    if lens and lens[1] and (kind is None or kind in ("CasGlassGoggles", "CasGlassSnorkel")):
        ids += ["CasGlassLensLabel", COL[lens[1]]]
    return ids


STYLE_WORDS = (("hoop", "CasJewHoop"), ("stud", "CasJewStud"), ("chandelier", "CasJewChandelier"),
               ("fan", "CasJewFan"), ("shell", "CasJewShell"), ("puka", "CasJewShell"), ("bead", "CasJewBeads"),
               ("chain", "CasJewChain"), ("charm", "CasJewCharm"), ("tooth", "CasJewTooth"), ("glass", "CasJewGem"),
               ("plumeria", "CasJewFlower"), ("flower", "CasJewFlower"), ("gem", "CasJewGem"), ("stone", "CasJewGem"))


def measure_jewelry(c, res, textures):
    mesh, groups = mesh_of(c, res)
    mats = subset_materials(c, res, textures)
    out = dict(mesh=mesh, facts={})
    if not groups:
        return out
    P = np.concatenate([g["pos"] for g in groups.values()])
    J = np.concatenate([g["joint"] for g in groups.values()])
    J = J[J >= 0]
    joint = int(np.bincount(J).argmax()) if len(J) else -1
    x = float(P[:, 0].mean())
    ext = np.ptp(P, 0)
    out["facts"].update(joint=joint, x=round(x, 3), ext=(ext * 1000).round().tolist())
    w = words(mesh)
    if joint in (11, 12, 13, 26, 27, 28):
        part = "watch" if "watch" in w else "bracelet"
    elif 14 <= joint <= 23 or 29 <= joint <= 38:
        part = "thumb" if joint in (14, 15, 16, 29, 30, 31) else "ring"
    elif joint in (3, 4, 5, 6):
        part = "choker" if "choker" in w else "necklace"
    elif abs(x) > 0.055 or "ear" in w:
        part = "earring"
    elif "lip" in w:
        part = "lip"
    elif "brow" in w:
        part = "brow"
    else:
        part = "nose"
    out["part"] = part
    if part not in ("necklace", "choker"):
        out["side"] = "middle" if abs(x) < 0.004 else "left" if x < 0 else "right"
    out["styles"] = []
    for key, sid in STYLE_WORDS:
        if any(key in ww for ww in w) and sid not in out["styles"] and not (part == "watch" and sid == "CasJewGem"):
            out["styles"].append(sid)
    if part == "earring":
        out["length"] = float(ext[2])
    elif part in ("necklace", "choker"):
        out["length"] = float(ext[2])
    elif part in ("bracelet", "watch"):
        out["width"] = float(ext[0])
    # Colours: the stone's group ("color", "gem"...) apart from the metal's.
    stone_names = ("color", "colour", "gem", "stone", "plumeria")  # whole group names: "gemstonering" is the metal
    metal_cols, stone_cols = [], []
    for gname, g in groups.items():
        m = mats.get(gname) or (next(iter(mats.values())) if len(mats) == 1 else None)
        cols = group_colours(g, m)
        weight = len(g["pos"])
        (stone_cols if gname in stone_names and len(groups) > 1 else metal_cols).append((weight, cols))
    out["cols"] = merge_cols(metal_cols)
    out["stone"] = merge_cols(stone_cols)
    return out


def merge_cols(lists):
    acc = defaultdict(float)
    rgbs = {}
    total = sum(w for w, _ in lists) or 1
    for w, cols in lists:
        for n, s, rgb in cols:
            acc[n] += s * w / total
            rgbs.setdefault(n, rgb)
    return [(n, s, rgbs[n]) for n, s in sorted(acc.items(), key=lambda t: -t[1]) if s >= 0.15][:3]


def describe_jewelry(m):
    if "part" not in m:
        return []
    part = m["part"]
    ids = [{"earring": "CasJewEarring", "bracelet": "CasJewBracelet", "watch": "CasJewWatch", "necklace": "CasJewNecklace",
            "choker": "CasJewChoker", "ring": "CasJewRing", "thumb": "CasJewThumbRing", "nose": "CasJewNose",
            "lip": "CasJewLip", "brow": "CasJewBrow"}[part]]
    ids += m["styles"]
    side = m.get("side")
    if side:
        ids.append({"left": "CasJewLeft", "right": "CasJewRight", "middle": "CasJewMiddle"}[side])
    if part == "earring" and "length" in m:
        if m["length"] < 0.012:
            ids.append("CasJewShort")
        elif m["length"] > 0.025:
            ids.append("CasJewLong")
    if part == "necklace" and "length" in m:
        if m["length"] < 0.075:
            ids.append("CasJewNeckShort")
        elif m["length"] > 0.1:
            ids.append("CasJewNeckLong")
    if part in ("bracelet", "watch") and m.get("width", 0) > 0.04:
        ids.append("CasJewWide")
    said = set()
    for n, s, rgb in m["cols"]:
        mt = metal(rgb)
        sid = {"gold": "CasJewGold", "silver": "CasJewSilver"}.get(mt, COL[n])
        if sid not in said:
            ids.append(sid)
            said.add(sid)
    if m["stone"]:
        ids.append("CasJewStoneLabel")
        ids += [COL[n] for n, s, _ in m["stone"][:2]]
    return ids


# ---------------------------------------------------------------- main

def run(show=None):
    sets = load_sets()
    res = cc.Res()
    textures = {}
    fam = defaultdict(list)
    for key, c in sets.items():
        fam[str(c["family"]).lower()].append(c)
    measured = {}
    for f, members in fam.items():
        rep = representative(members)
        kind = KINDS[(rep["_type"], rep.get("subtype"))]
        if show and show.lower() not in str(rep.get("name", "")).lower():
            continue
        try:
            if kind == "glasses":
                m = measure_glasses(rep, res, textures)
            elif kind == "jewelry":
                m = measure_jewelry(rep, res, textures)
                # A family of several pieces on both sides (rare): no side.
                sides = {re.match(r"^[a-z]{2}acc([lrc])", str(x.get("name", "")).lower()) and
                         re.match(r"^[a-z]{2}acc([lrc])", str(x.get("name", "")).lower()).group(1) for x in members}
                if len(sides - {None}) > 1:
                    m.pop("side", None)
            else:
                m = measure_makeup(rep, res, textures)
        except Exception as e:  # one odd item must not stop the rest
            print("error:", rep.get("name"), repr(e), file=sys.stderr)
            m = None
        measured[f] = (kind, rep, m, members)
    # Relative measures per kind.
    rel = {}
    for kind in ("lipstick", "costume", "blush", "eyes"):
        ms = [m for k, _, m, _ in measured.values() if k == kind and m]
        Ls = [m["L"] for m in ms] or [50]
        areas = [m["area"] for m in ms] or [0]
        rel[kind] = dict(dark=np.percentile(Ls, 30), light=np.percentile(Ls, 70),
                         thin=np.percentile(areas, 25), wide=np.percentile(areas, 80), glitter=14.0)
    rows = []
    for f, (kind, rep, m, members) in sorted(measured.items()):
        if not m:
            ids = []
        elif kind == "glasses":
            ids = describe_glasses(m)
        elif kind == "jewelry":
            ids = describe_jewelry(m)
        else:
            ids = describe_makeup(kind, m, rel[kind])
        rows.append((f, kind, rep, ids, m))
        if show:
            facts = m if kind not in ("glasses", "jewelry") or not m else m.get("facts")
            if m and kind not in ("glasses", "jewelry"):
                facts = {k: (round(v, 2) if isinstance(v, float) else v) for k, v in m.items() if k not in ("blobs",)}
                facts["cols"] = [(n, round(s, 2), np.asarray(r).round().tolist()) for n, s, r in m["cols"]]
                facts["zones"] = {k: round(v, 2) for k, v in m["zones"].items()}
                facts["share"] = {k: round(v, 2) for k, v in m["share"].items()}
                facts["blobs"] = len(m["blobs"])
            print(kind, rep.get("name"), f, facts)
            print("    ", ", ".join(english(ids)))
    return rows


def english(ids):
    return [ENGLISH.get(i) or i.replace("CasClothCol", "").lower() for i in ids]


CHECK_WORDS = {"Red": "red|maroon|burgundy|wine|terracotta|classicred", "Pink": "pink|rose|blush",
               "Brown": "brown|umber|mocha|chestnut|amber|tortoise", "Black": "black|goth", "Green": "green|mint|jade",
               "Blue": "blue|ice|aqua", "Purple": "purple|heather|plum", "Orange": "orange", "Beige": "beige|pale",
               "Grey": "gray|grey|silver", "White": "white|silver|pearl", "Yellow": "yellow|gold"}


def check(rows):
    agree = total = 0
    sun = sunok = 0
    side = sideok = 0
    for f, kind, rep, ids, m in rows:
        name = str(rep.get("name", "")).lower()
        if kind in ("lipstick", "blush", "eyes"):
            want = {c for c, rx in CHECK_WORDS.items() if re.search(rx, name.split("_", 1)[-1])}
            got = {i.replace("CasClothCol", "") for i in ids if i.startswith("CasClothCol")}
            if want:
                total += 1
                ok = bool(want & got) or any(frozenset((a, b)) in cc.NEAR for a in want for b in got)
                agree += ok
                if not ok:
                    print("  colour?", name, sorted(got))
        if kind == "glasses" and ("sunglasses" in name or "eyeglasses" in name):
            sun += 1
            ok = ("CasGlassSun" in ids) == ("sunglasses" in name)
            sunok += ok
            if not ok:
                print("  lenses?", name, english(ids))
        if kind == "jewelry":
            s = re.match(r"^[a-z]{2}acc([lr])", name)
            if s:
                side += 1
                ok = ({"l": "CasJewLeft", "r": "CasJewRight"}[s.group(1)] in ids)
                sideok += ok
                if not ok:
                    print("  side?", name, english(ids))
    print("makeup colour against the name: %d of %d" % (agree, total))
    print("sunglasses / eyeglasses against the name: %d of %d" % (sunok, sun))
    print("jewelry side against the name: %d of %d" % (sideok, side))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--show")
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)
    rows = run(a.show)
    counts = defaultdict(lambda: [0, 0])
    for f, kind, rep, ids, m in rows:
        counts[kind][0] += 1
        counts[kind][1] += bool(ids)
    print(", ".join("%s %d of %d" % (k, v[1], v[0]) for k, v in sorted(counts.items())))
    if a.check:
        check(rows)
    if a.show:
        return 0
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("# Create a Sim's makeup, glasses and jewelry (texture overlays 0x2C1FD8A1 subtypes 2, 4, 6, 7;\n"
                 "# mesh overlays 0x0C1FE246 subtypes 5, 8) by family GUID: the kind, the phrase ids (Str::<Id>;\n"
                 "# CasGlassFrameLabel / CasGlassLensLabel / CasJewStoneLabel introduce the colours after them,\n"
                 "# CasMakeShadeLight / CasMakeShadeDark format the colour after them), the representative's name.\n"
                 "# Written by tools/cas_makeup.py. Lines \"#= Id English\" are this script's own phrases.\n")
        for ident, eng in ENGLISH.items():
            fh.write("#= %s\t%s\n" % (ident, eng))
        for f, kind, rep, ids, m in rows:
            if ids:
                fh.write("%s\t%s\t%s\t%s\n" % (f, kind, ",".join(ids), rep.get("name", "")))
    print("wrote", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
