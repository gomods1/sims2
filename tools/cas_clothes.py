"""Describe Create a Sim's clothes (tops, bottoms, full outfits) by their cut and colours, from the
game's meshes and textures.

  python -X utf8 tools/cas_clothes.py [--cache FILE]       write tools/cas_clothes.tsv
  python -X utf8 tools/cas_clothes.py --show NAME [--cache FILE]   print the measures of matching sets
  python -X utf8 tools/cas_clothes.py --check [--fast] [--cache FILE]   also the agreement with the
                                                                    internal names (--fast: cut only)
  python -X utf8 tools/cas_clothes.py --extract FILE              only build the cache

About 3 minutes (20 s of it reading the packages). Results on 2026-12-07: 3735 of 4204 sets get
phrases (the rest: 277 painted skins and nude sets, 10 without a mesh, 182 whose texture is only in
LIFOs or missing). Against the internal names (--check): sleeveless 100 %, short sleeves 79 %
(the misses are a child's "tshirt" that is sleeveless and shirts under sweater vests), long
sleeves 98 %, long trousers 99.8 %, knee shorts / capris 100 %, shorts 66 % (the misses are
"shorts" that reach the knee), skirts and dresses 96 %, mini skirts 100 %, long dresses 83 %,
turtlenecks 100 %; first colour against a name with one colour word 88 %.

Static analysis of the installed game only (reads the packages, never writes them). SIMS2_GAME
overrides the game folder. --cache keeps the extracted meshes and textures between runs (a pickle).

Files (verified on the Legacy Collection, 2026-12-07):
- Clothing sets are "skin" property sets (0xEBCF3E27, binary or XML CPF, STRUCTS.md "Create a Sim")
  in each pack's Catalog/Skins/Skins.package with `outfit` 4 top, 8 full body, 0x10 bottom (24 =
  8|0x10: a few full outfits). Their 3IDR (0xAC506764, same group and instance) lists refs:
  `shapekeyidx` the SHPE (0xFC6EB1F7), `override<k>resourcekeyidx` the TXMT (0x49596978) of the
  subset `override<k>subset` ("top", "bottom", "body"), `resourcekeyidx` the CRES.
- The geometry is in each pack's TSData/Res/Sims3D (Base) or 3D (packs) Sims*.package: SHPE in
  Sims05, GMDC in Sims03, TXMT in Sims02, TXTR in Sims07 (the largest mip levels are LIFOs in
  Sims08-13: not needed here, the TXTR's own levels up to 256 pixels suffice).
- A SHPE names its GMND "amTopShortSleeveCollar_tslocator_gmnd"; the GMDC has the same name with
  "_gmdc" (tools/cas_archetypes.py has the layout). Body meshes: one group per subset ("top",
  "bottom", "body"), elements 0x5B830781 positions, 0x3B83078B normals, 0xBB8307AB UVs,
  0xFBD70111 bone indices (4 bytes per vertex, indices into the group's bone list), 0x3BD70105
  weights (3 floats, the 4th is 1 - their sum). After the links: groups (u32 primitive, u32 link,
  u8-prefixed name, u32 n + n u16 indices, u32 opacity, u32 n + n u16 bones).
- Body space: x left-right, +y the front, z up, the Sim in a T pose (arms along x). The bone list's
  values are skeleton joints, the same numbers in every human mesh (checked on the nude meshes
  "amTopNaked", "amBottomNaked"...): 3 pelvis-waist, 4 spine, 5 chest, 6 neck, 9/24 clavicles,
  10/25 upper arms, 11/26 elbows, 12/27 forearms, 13/28 wrists, 14/29 hands, 15-23 / 30-38
  fingers, 40 hips, 41/45 thighs, 42/46 calves, 43/47 feet, 44/48 toes.
- The meshes always include the bare skin (a T-shirt's mesh has whole arms and hands): the
  clothing texture says where the skin shows. TXMT "SimSkin" materials blend the Sim's skin where
  the base texture's alpha is low (alpha 0 = skin, 255 = cloth), checked on a short-sleeved shirt.
  The TXMT's stdMatBaseTextureName names the TXTR ("<name>_txtr"; formats 4 DXT1, 5 DXT3, 8 DXT5,
  1 / 7 raw ARGB, 2 / 9 raw RGB).

Method:
- Landmarks per life stage (adults and elders share one body; teens, children, toddlers) from the
  nude meshes: shoulder, elbow, wrist (x), waist, crotch, knee, ankle, neck (z). A mesh's stage is
  the one whose hand reaches as far (bottoms: whose waist is as high).
- The mesh's main groups are sampled (4 points a triangle, area-weighted) and each point takes the
  texture's alpha at its UV: cloth or skin. Sleeves: the cloth's reach along the arm (0 shoulder,
  1 wrist); legs: along the leg (0 crotch, 1 ankle); neck: the neck joint's cloth; neckline and
  back: the front / back middle lines' cloth from the waist up; shoulders: upward-facing clavicle
  points. Skirts: cloth on triangles touching x = 0 below the crotch, with a front and a back (trousers
  never reach the middle line), or a flat downward "lid" across it (very short skirts); a skirt with
  the legs' cloth going on 0.2 further down is a long top layer over covered legs (coats, aprons,
  dresses over trousers). Hoods: cloth well behind the nude back (also collars, capes, backpacks).
- Colours: the region's triangles are drawn in UV space and the cloth texels (alpha >= 128) are
  clustered (k-means in Lab, lightness halved), each cluster named by its 70th lightness
  percentile; near shades fold into the larger colour; at most 3 colours of 15 %+. Said only when
  the internal name has no colour word or one of them agrees. Pattern: high-pass contrast of the
  largest region's texels (striped when the row or column means keep 70 %+ of it).
- Not said, because they did not match the names: trouser width, skirt flare, floral / checks /
  dots (stripes are found on few sets).
"""

import argparse
import glob
import io
import os
import pickle
import re
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from cas_archetypes import parse_cpf, parse_3idr  # noqa: E402

GAME = next((g for g in (os.environ.get("SIMS2_GAME", ""),
                          r"C:\Program Files (x86)\Steam\steamapps\common\The Sims 2 Legacy Collection",
                          r"S:\steam\steamapps\common\The Sims 2 Legacy Collection") if g and os.path.isdir(g)), "")
OUT = os.path.join(HERE, "cas_clothes.tsv")

T_SKIN, T_3IDR = 0xEBCF3E27, 0xAC506764
T_SHPE, T_GMDC, T_TXMT, T_TXTR = 0xFC6EB1F7, 0xAC4F8687, 0x49596978, 0x1C4A276C
T_DIR = 0xE86B1EEF
ID_POS, ID_NRM, ID_UV, ID_BIDX, ID_BW = 0x5B830781, 0x3B83078B, 0xBB8307AB, 0xFBD70111, 0x3BD70105


# ---------------------------------------------------------------- packages

def refpack(data, out_size, limit=None):
    """RefPack decompression; stops after `limit` bytes when given (enough to read a name)."""
    out = bytearray()
    i, n = 0, len(data)
    stop = limit or out_size
    while i < n and len(out) < stop:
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
            plain = c0 & 3
            copy = ((c0 & 0x0C) << 6) + c3 + 5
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
        if copy:
            if off >= copy:
                s = len(out) - off
                out += out[s:s + copy]
            else:
                for _ in range(copy):
                    out.append(out[-off])
        if c0 >= 0xFC:
            break
    return bytes(out)


class Pkg:
    """A package's index; resources are read with seeks (some packages are 150 MB)."""

    def __init__(self, path):
        self.path = path
        with open(path, "rb") as fh:
            h = fh.read(0x60)
            count, off, size = struct.unpack_from("<III", h, 0x24)
            minor, = struct.unpack_from("<I", h, 0x3C)
            fh.seek(off)
            idx = fh.read(size)
        esz = 24 if minor == 2 else 20
        self.entries = []
        for k in range(count):
            if esz == 24:
                t, g, i, hi, o, s = struct.unpack_from("<6I", idx, k * esz)
            else:
                t, g, i, o, s = struct.unpack_from("<5I", idx, k * esz)
                hi = 0
            self.entries.append((t, g, i, hi, o, s))
        self.compressed = set()
        for e in self.entries:
            if e[0] == T_DIR:
                d = self.raw(e)
                step = 20 if minor == 2 else 16
                for q in range(0, len(d) - step + 1, step):
                    if step == 20:
                        self.compressed.add(struct.unpack_from("<4I", d, q))
                    else:
                        self.compressed.add(struct.unpack_from("<3I", d, q) + (0,))

    def raw(self, e):
        with open(self.path, "rb") as fh:
            fh.seek(e[4])
            return fh.read(e[5])

    def read(self, e, limit=None):
        raw = self.raw(e)
        if tuple(e[:4]) in self.compressed and len(raw) > 9 and raw[4:6] == b"\x10\xfb":
            usz = (raw[6] << 16) | (raw[7] << 8) | raw[8]
            return refpack(raw[9:], usz, limit)
        return raw[:limit] if limit else raw


def packs():
    return [p for p in sorted(os.listdir(GAME))
            if os.path.isfile(os.path.join(GAME, p, "TSData", "Res", "Catalog", "Skins", "Skins.package"))]


def pack_order(p):
    return (0 if p == "Base" else 1 if p.startswith("EP") else 2, int(re.sub(r"\D", "", p) or 0))


def load_sets():
    """Human clothing sets (top, full body, bottom), the latest pack's copy of each key."""
    sets, refs = {}, {}
    for pack in sorted(packs(), key=pack_order):
        pk = Pkg(os.path.join(GAME, pack, "TSData", "Res", "Catalog", "Skins", "Skins.package"))
        for e in pk.entries:
            if e[0] == T_SKIN:
                c = parse_cpf(pk.read(e))
                if c and c.get("type") == "skin" and c.get("species", 1) == 1 and int(c.get("outfit", 0)) & 0x1C:
                    c["_pack"] = pack
                    sets[(e[1], e[2])] = c
            elif e[0] == T_3IDR:
                refs[(e[1], e[2])] = parse_3idr(pk.read(e))
    for k, c in sets.items():
        c["_refs"] = refs.get(k, [])
    return sets


class Res:
    """Finds SHPEs, TXMTs by key, GMDCs and TXTRs by name, across every pack's 3D packages."""

    def __init__(self):
        self.files = []
        for pack in sorted(packs(), key=pack_order):
            for sub in ("Sims3D", "3D"):
                self.files += sorted(glob.glob(os.path.join(GAME, pack, "TSData", "Res", sub, "Sims*.package")))
        self.by_key = {}
        self.gmdc, self.txtr = {}, {}
        for f in self.files:
            pk = Pkg(f)
            for e in pk.entries:
                if e[0] in (T_SHPE, T_TXMT):
                    self.by_key[e[:4]] = (pk, e)
                elif e[0] in (T_GMDC, T_TXTR):
                    head = pk.read(e, 300)
                    m = re.search(rb"([\w\-~]+)_(tslocator_gmdc|txtr)", head)
                    if m:
                        (self.gmdc if e[0] == T_GMDC else self.txtr)[m.group(1).decode().lower()] = (pk, e)

    def get(self, ref):
        k = tuple(ref) if len(ref) == 4 else tuple(ref) + (0,)
        hit = self.by_key.get(k)
        return hit[0].read(hit[1]) if hit else None


def parse_shpe(d):
    m = re.search(rb"([\w\-~]+)_tslocator_gmnd", d)
    return m.group(1).decode() if m else None


def txmt_texture(d):
    m = re.search(rb"stdMatBaseTextureName.([\w\-~]+)", d)
    return m.group(1).decode() if m else None


def parse_gmdc(d):
    """{group name: dict(pos, nrm, uv, joint (dominant skeleton joint per vertex), faces)}."""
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
        els.append((ident, rep, d[p:p + blen], num)); p += blen
        items, = struct.unpack_from("<I", d, p); p += 4 + 2 * items
    nl, = struct.unpack_from("<I", d, p); p += 4
    lks = []
    for _ in range(nl):
        n, = struct.unpack_from("<I", d, p); p += 4
        used = struct.unpack_from("<%dH" % n, d, p); p += 2 * n
        p += 8
        alias = False
        for _ in range(3):
            m, = struct.unpack_from("<I", d, p); p += 4 + 2 * m
            alias |= m > 0
        lks.append((used, alias))
    ng, = struct.unpack_from("<I", d, p); p += 4
    out = {}
    for _ in range(ng):
        _prim, link = struct.unpack_from("<2I", d, p); p += 8
        gname = d[p + 1:p + 1 + d[p]].decode("latin1").lower(); p += 1 + d[p]
        nf, = struct.unpack_from("<I", d, p); p += 4
        faces = np.frombuffer(d[p:p + 2 * nf], "<u2").astype(int).reshape(-1, 3); p += 2 * nf
        p += 4
        nb, = struct.unpack_from("<I", d, p); p += 4
        bones = np.array(struct.unpack_from("<%dH" % nb, d, p), int); p += 2 * nb
        used, alias = lks[link]
        if alias:
            continue
        a = {}
        for k in used:
            ident, rep, data, num = els[k]
            if not data or not num:
                continue
            if ident == ID_POS and "pos" not in a:
                a["pos"] = np.frombuffer(data, "<f4").reshape(-1, 3).astype(float)
            elif ident == ID_NRM and "nrm" not in a:
                a["nrm"] = np.frombuffer(data, "<f4").reshape(-1, 3).astype(float)
            elif ident == ID_UV and rep == 0 and "uv" not in a:
                a["uv"] = np.frombuffer(data, "<f4").reshape(-1, 2).astype(float)
            elif ident == ID_BIDX:
                a["bidx"] = np.frombuffer(data, "u1").reshape(-1, 4).astype(int)
            elif ident == ID_BW:
                w = np.frombuffer(data, "<f4").reshape(num, -1).astype(float)
                a["bw"] = w[:, :3]
        if not {"pos", "uv", "bidx", "bw"} <= set(a) or len(a["uv"]) != len(a["pos"]):
            continue
        w4 = np.c_[a["bw"], 1 - a["bw"].sum(1)]       # n stored weights, the last is the rest
        loc = a["bidx"][np.arange(len(w4)), np.minimum(w4.argmax(1), 3)]
        joint = np.where(loc < len(bones), bones[np.minimum(loc, len(bones) - 1)], -1)
        out[gname] = dict(pos=a["pos"], nrm=a.get("nrm"), uv=a["uv"], joint=joint, faces=faces)
    return out


def decode_txtr(d, want=256):
    """RGBA uint8 array of the largest level stored in the TXTR itself (at most `want` wide)."""
    from PIL import Image
    m = re.search(rb"[\w\-~]+_txtr", d[:300])
    i = m.end()
    w, h, fmt, mips = struct.unpack_from("<4I", d, i)
    i += 28
    i += 1 + d[i]
    cnt, = struct.unpack_from("<I", d, i); i += 4
    best = None
    for k in range(cnt):
        t = d[i]; i += 1
        lw, lh = max(1, w >> (cnt - 1 - k)), max(1, h >> (cnt - 1 - k))
        if t == 0:
            sz, = struct.unpack_from("<I", d, i); i += 4
            if lw <= want:
                best = (lw, lh, d[i:i + sz])
            i += sz
        else:
            i += 1 + d[i]
    if not best:
        return None
    lw, lh, data = best
    if fmt in (4, 5, 8):
        four = {4: b"DXT1", 5: b"DXT3", 8: b"DXT5"}[fmt]
        head = struct.pack("<4sIIIIIII44sII4sIIIIIIIIII", b"DDS ", 124, 0x81007, lh, lw, len(data), 0, 1,
                           b"\0" * 44, 32, 4, four, 0, 0, 0, 0, 0, 0x1000, 0, 0, 0, 0)
        img = Image.open(io.BytesIO(head + data)).convert("RGBA")
        return np.asarray(img).copy()
    if fmt in (1, 7) and len(data) >= lw * lh * 4:
        a = np.frombuffer(data[:lw * lh * 4], "u1").reshape(lh, lw, 4)
        return a[:, :, [2, 1, 0, 3]].copy()
    if fmt in (2, 9) and len(data) >= lw * lh * 3:
        a = np.frombuffer(data[:lw * lh * 3], "u1").reshape(lh, lw, 3)
        return np.dstack([a[:, :, ::-1], np.full((lh, lw), 255, "u1")])
    return None


def extract(cache=None):
    if cache and os.path.isfile(cache):
        with open(cache, "rb") as fh:
            return pickle.load(fh)
    sets = load_sets()
    res = Res()
    meshes, textures, items = {}, {}, {}
    for key, c in sets.items():
        refs = c["_refs"]
        si = int(c.get("shapekeyidx", -1))
        item = dict(name=c.get("name", ""), outfit=int(c.get("outfit", 0)), age=int(c.get("age", 0)),
                    gender=int(c.get("gender", 0)), category=int(c.get("category", 0)), pack=c["_pack"],
                    mesh=None, subsets={})
        items[key] = item
        if not (0 <= si < len(refs)):
            continue
        shpe = res.get(refs[si])
        mesh = parse_shpe(shpe) if shpe else None
        if not mesh:
            continue
        item["mesh"] = mesh
        if mesh.lower() not in meshes:
            hit = res.gmdc.get(mesh.lower())
            meshes[mesh.lower()] = parse_gmdc(hit[0].read(hit[1])) if hit else None
        for k in range(int(c.get("numoverrides", 0))):
            sub = str(c.get("override%dsubset" % k, "")).lower()
            ri = int(c.get("override%dresourcekeyidx" % k, -1))
            if not (0 <= ri < len(refs)) or refs[ri][0] != T_TXMT:
                continue
            txmt = res.get(refs[ri])
            tex = txmt_texture(txmt) if txmt else None
            if not tex:
                continue
            item["subsets"][sub] = tex
            if tex.lower() not in textures:
                hit = res.txtr.get(tex.lower())
                textures[tex.lower()] = decode_txtr(hit[0].read(hit[1])) if hit else None
    # The nude bodies give each life stage's landmarks.
    for st in NUDE:
        for part in ("body", "top", "bottom"):
            n = "%s%snaked" % (st, part)
            if n not in meshes and n in res.gmdc:
                hit = res.gmdc[n]
                meshes[n] = parse_gmdc(hit[0].read(hit[1]))
    data = dict(items=items, meshes=meshes, textures=textures)
    if cache:
        with open(cache, "wb") as fh:
            pickle.dump(data, fh)
    return data


# ---------------------------------------------------------------- measures

NUDE = ("af", "am", "ef", "em", "tf", "tm", "cu", "pu")
STAGE_OF = {"af": "A", "am": "A", "ef": "A", "em": "A", "tf": "T", "tm": "T", "cu": "C", "pu": "P"}
ARM = (10, 11, 12, 13, 14, 25, 26, 27, 28, 29)
LEG = (41, 42, 45, 46)
TORSO = (3, 4, 5, 6, 9, 24, 40)
MAIN_GROUPS = ("top", "bottom", "body")


def jpos(g, *js):
    return g["pos"][np.isin(g["joint"], js)]


def landmarks(meshes):
    """Per life stage (A adults and elders, T teens, C children, P toddlers): body landmarks from
    the nude meshes, averaged over their genders."""
    out = {}
    for st in sorted(set(STAGE_OF.values())):
        vals = []
        for pre in [p for p, s in STAGE_OF.items() if s == st]:
            body = (meshes.get(pre + "bodynaked") or {}).get("body")
            top = (meshes.get(pre + "topnaked") or {}).get("top") or body
            bot = (meshes.get(pre + "bottomnaked") or {}).get("bottom") or body
            if top is None or bot is None:
                continue
            v = dict(hand=np.abs(top["pos"][:, 0]).max(),
                     sh=np.abs(jpos(top, 9, 24)[:, 0]).max(),
                     elb=np.abs(jpos(top, 11, 26)[:, 0]).mean(),
                     wr=np.abs(jpos(top, 13, 28)[:, 0]).mean(),
                     neck=jpos(top, 6)[:, 2].mean(),
                     chest=jpos(top, 5)[:, 2].mean(),
                     crotch=jpos(bot, 40)[:, 2].min(),
                     knee=(jpos(bot, 42, 46)[:, 2].max() + jpos(bot, 41, 45)[:, 2].min()) / 2,
                     ankle=jpos(bot, 42, 46)[:, 2].min())
            v["waist"] = bot["pos"][:, 2].max() if bot is not body else jpos(body, 3)[:, 2].mean()
            # Half the leg's horizontal size, per height band from the crotch (0) to the ankle (1).
            P = bot["pos"]
            u = (v["crotch"] - P[:, 2]) / (v["crotch"] - v["ankle"])
            v["leg_w"] = np.array([np.ptp(P[(u >= a) & (u < a + 0.1) & (P[:, 0] > 0)][:, 0])
                                   if np.any((u >= a) & (u < a + 0.1) & (P[:, 0] > 0)) else np.nan
                                   for a in np.arange(0, 1.0, 0.1)])
            T = top["pos"]
            band = (T[:, 2] > v["waist"] + 0.02 * v["neck"]) & (T[:, 2] < v["chest"]) & (np.abs(T[:, 0]) < v["sh"])
            v["belly_w"] = np.ptp(T[band][:, 0]) if band.any() else np.nan
            up = (T[:, 2] > v["chest"]) & (T[:, 2] < v["neck"]) & (np.abs(T[:, 0]) < v["sh"])
            v["back_y"] = T[up][:, 1].min()
            vals.append(v)
        if vals:
            out[st] = {k: np.mean([v[k] for v in vals], axis=0) for k in vals[0]}
    return out


def stage_of(mesh_groups, lm, name):
    """The life stage of a mesh: by its hand's reach (arms are always in tops and bodies), else
    by its waist's height (bottoms), else by its name."""
    hands = [np.abs(g["pos"][:, 0]).max() for g in mesh_groups.values() if np.isin(g["joint"], ARM).any()]
    if hands:
        return min(lm, key=lambda s: abs(lm[s]["hand"] - max(hands)))
    zs = [g["pos"][:, 2].max() for g in mesh_groups.values()]
    if zs:
        return min(lm, key=lambda s: abs(lm[s]["waist"] - max(zs)))
    return STAGE_OF.get(name[:2].lower(), "A")


BARY = np.array([[1 / 3, 1 / 3, 1 / 3], [2 / 3, 1 / 6, 1 / 6], [1 / 6, 2 / 3, 1 / 6], [1 / 6, 1 / 6, 2 / 3]])


def samples(mesh_groups, subsets, textures):
    """Points spread over the mesh's main groups' triangles: position, normal, joint, area, colour
    (RGBA from the group's texture), and whether the triangle crosses the body's middle (x = 0)."""
    cols = {k: [] for k in ("pos", "nrm", "joint", "area", "rgba", "cross", "tri")}
    for gname, g in mesh_groups.items():
        if gname not in MAIN_GROUPS:
            continue
        tex = textures.get(subsets.get(gname, "").lower())
        if tex is None:
            continue
        F = g["faces"]
        F = F[(F < len(g["pos"])).all(1)]
        if not len(F):
            continue
        P, U = g["pos"][F], g["uv"][F]                  # (t, 3, 3), (t, 3, 2)
        N = g["nrm"][F] if g["nrm"] is not None and len(g["nrm"]) == len(g["pos"]) else np.zeros_like(P)
        area = 0.5 * np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
        x = P[:, :, 0]
        # On the middle line or across it (a skirt's halves meet at x = 0; legs never reach it).
        cross = ((x.min(1) < -0.004) & (x.max(1) > 0.004)) | (np.abs(x) < 0.001).any(1)
        h, w = tex.shape[:2]
        for b in BARY:
            p = np.einsum("k,tkd->td", b, P)
            uv = np.einsum("k,tkd->td", b, U) % 1.0
            n = np.einsum("k,tkd->td", b, N)
            cols["pos"].append(p)
            cols["nrm"].append(n)
            cols["joint"].append(g["joint"][F[np.arange(len(F)), np.argmax(b)]])
            cols["area"].append(area / len(BARY))
            cols["rgba"].append(tex[np.clip((uv[:, 1] * h).astype(int), 0, h - 1),
                                    np.clip((uv[:, 0] * w).astype(int), 0, w - 1)].astype(float))
            cols["cross"].append(cross)
            cols["tri"].append(P)
    if not cols["pos"]:
        return None
    s = {k: np.concatenate(v) for k, v in cols.items()}
    s["cloth"] = s["rgba"][:, 3] >= 128
    return s


def profile(t, wgt, cloth, edges):
    """Cloth share of the area in each band of t (nan where there is no surface)."""
    out = []
    for a, b in zip(edges[:-1], edges[1:]):
        m = (t >= a) & (t < b)
        tot = wgt[m].sum()
        out.append(wgt[m & cloth].sum() / tot if tot > 0 else np.nan)
    return np.array(out)


def reach(prof, edges, start=0.0, thr=0.5):
    """Where the cloth stops, going outward from `start`: the lower edge of the first band below
    `thr` (bands without surface are skipped)."""
    for a, c in zip(edges[:-1], prof):
        if a < start - 1e-9 or np.isnan(c):
            continue
        if c < thr:
            return a
    return edges[-1]


def measure(item, data, lm):
    mesh = data["meshes"].get((item["mesh"] or "").lower())
    if not mesh:
        return None
    s = samples(mesh, item["subsets"], data["textures"])
    if s is None:
        return None
    st = stage_of(mesh, lm, item["mesh"])
    L = lm[st]
    m = dict(stage=st)
    P, N, J, A, C = s["pos"], s["nrm"], s["joint"], s["area"], s["cloth"]
    H = L["neck"] - L["ankle"]                           # body scale
    # Arms: 0 at the shoulder, 1 at the wrist.
    arm = np.isin(J, ARM)
    if arm.sum() > 20:
        t = (np.abs(P[arm, 0]) - L["sh"]) / (L["wr"] - L["sh"])
        e = np.arange(-0.1, 1.31, 0.05)
        pr = profile(t, A[arm], C[arm], e)
        m["arm_prof"] = pr
        m["sleeve"] = reach(pr, e, 0.0)
        m["shoulder"] = np.nanmean(pr[(e[:-1] >= -0.1) & (e[:-1] < 0.1)])
        m["hand"] = np.nanmean(pr[e[:-1] >= 1.1])
    # Torso: the front and back middle lines, from the waist up.
    up = (P[:, 2] > L["waist"] - 0.02 * H) & (np.abs(P[:, 0]) < 0.35 * L["sh"]) & np.isin(J, TORSO)
    for side, sg in (("front", 1), ("back", -1)):
        mm = up & (N[:, 1] * sg > 0.4)
        if mm.sum() > 10:
            z = (P[mm, 2] - L["waist"]) / (L["neck"] - L["waist"])     # 0 waist, 1 neck
            e = np.arange(0.0, 1.21, 0.05)
            pr = profile(z, A[mm], C[mm], e)
            m[side + "_prof"] = pr
            m[side + "_top"] = reach(pr, e, 0.2)
            m[side + "_chest"] = np.nanmean(pr[(e[:-1] >= 0.55) & (e[:-1] < 0.75)])
            m[side + "_belly"] = np.nanmean(pr[(e[:-1] >= 0.1) & (e[:-1] < 0.45)])
    sh = (np.isin(J, (9, 24)) | (np.isin(J, (10, 25)) & (np.abs(P[:, 0]) < L["sh"] + 0.1 * (L["wr"] - L["sh"])))) \
        & (N[:, 2] > 0.5)
    if sh.sum() > 5:
        m["shoulder_top"] = A[sh & C].sum() / A[sh].sum()
    neck = J == 6
    if neck.sum() > 5:
        m["neck"] = A[neck & C].sum() / A[neck].sum()
    # A hood (worn down) or a big collar: cloth well behind the nude back, between chest and neck.
    behind = (P[:, 2] > L["chest"]) & (P[:, 2] < L["neck"] + 0.08 * H) & (P[:, 1] < L["back_y"] - 0.03 * H)
    m["hood"] = A[behind & C].sum() / (H * H)
    above = (P[:, 2] > L["neck"] + 0.06 * H)
    m["hood_up"] = A[above & C].sum() / (H * H)
    # Legs: 0 at the crotch, 1 at the ankle.
    u_all = (L["crotch"] - P[:, 2]) / (L["crotch"] - L["ankle"])
    leg = np.isin(J, LEG) & ~s["cross"]
    if leg.sum() > 20:
        e = np.arange(-0.1, 1.11, 0.05)
        pr = profile(u_all[leg], A[leg], C[leg], e)
        m["leg_prof"] = pr
        m["leg"] = reach(pr, e, 0.05)
        # Width of the leg's surface against the nude leg, band by band (above and below the knee).
        V = np.concatenate([g["pos"] for k, g in mesh.items() if k in MAIN_GROUPS])
        VJ = np.concatenate([g["joint"] for k, g in mesh.items() if k in MAIN_GROUPS])
        uv_ = (L["crotch"] - V[:, 2]) / (L["crotch"] - L["ankle"])
        ws = []
        for i, a in enumerate(np.arange(0, 1.0, 0.1)):
            b = (uv_ >= a) & (uv_ < a + 0.1) & (V[:, 0] > 0.004) & np.isin(VJ, LEG + (40,))
            ws.append(np.ptp(V[b][:, 0]) / L["leg_w"][i] if b.sum() > 3 and L["leg_w"][i] > 0 else np.nan)
        m["leg_w"] = np.array(ws)
    # Skirts: cloth surfaces crossing the middle below the crotch.
    # Trousers and shorts close the crotch down to u 0.05 at most (checked on knee shorts); a
    # mini skirt's middle line goes down to 0.15-0.2.
    # A very short skirt is closed at its hem by a flat surface facing down across the middle
    # line (measured: 0.005-0.008 of H^2 on mini skirts, under 0.001 on shorts, whose crotch
    # surfaces slope).
    mv = s["cross"] & C & (u_all > -0.05) & (u_all < 0.25) & (N[:, 2] < -0.7)
    m["mid_vert"] = A[mv].sum() / (H * H)
    sk = s["cross"] & C & (u_all > 0.08)
    m["skirt_area"] = A[sk].sum() / (H * H)
    if m["skirt_area"] > 0.002:
        tri = s["tri"][sk]
        for side, sg in (("front", 1), ("back", -1)):
            q = sk & (N[:, 1] * sg > 0.2)
            if A[q].sum() / (H * H) > 0.0008:
                m["hem_" + side] = (L["crotch"] - s["tri"][q][:, :, 2].min()) / (L["crotch"] - L["ankle"])
        m["hem"] = (L["crotch"] - tri[:, :, 2].min()) / (L["crotch"] - L["ankle"])
        # The skirt's width just above its hem (its ring surrounds the legs) against the hips'.
        V = np.concatenate([g["pos"] for k, g in mesh.items() if k in MAIN_GROUPS])
        zh = tri[:, :, 2].min()
        ring = (V[:, 2] > zh + 0.01 * H) & (V[:, 2] < zh + 0.06 * H)
        hips = (V[:, 2] > L["crotch"]) & (V[:, 2] < L["crotch"] + 0.08 * H)
        if ring.sum() > 3 and hips.sum() > 3:
            m["skirt_flare"] = np.ptp(V[ring][:, 0]) / np.ptp(V[hips][:, 0])
    # Belly width against the nude (loose tops).
    T = np.concatenate([g["pos"] for k, g in mesh.items() if k in MAIN_GROUPS])
    band = (T[:, 2] > L["waist"] + 0.02 * H) & (T[:, 2] < L["chest"]) & (np.abs(T[:, 0]) < L["sh"])
    m["belly_w"] = np.ptp(T[band][:, 0]) / L["belly_w"] if band.sum() > 3 else np.nan
    m["lowest_top"] = (L["waist"] - T[:, 2].min()) / (L["waist"] - L["crotch"]) if item["outfit"] == 4 else np.nan
    m["_s"] = s
    m["_L"] = L
    return m


# ---------------------------------------------------------------- colours and patterns

COLOURS = ("Black", "White", "Grey", "Brown", "Beige", "Red", "Orange", "Yellow", "Green", "Turquoise",
           "Blue", "Navy", "Purple", "Pink")


def colour_names(rgb):
    """A colour name index (into COLOURS) per RGB row (0..255)."""
    x = rgb / 255.0
    mx, mn = x.max(1), x.min(1)
    v = mx
    s = np.where(mx > 0, (mx - mn) / np.maximum(mx, 1e-6), 0)
    r, g, b = x[:, 0], x[:, 1], x[:, 2]
    d = np.maximum(mx - mn, 1e-6)
    h = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    out = np.full(len(x), COLOURS.index("Grey"))
    chroma = s * v
    grey = (s < 0.18) | (chroma < 0.08)
    # The game's textures are dim (shading is painted in): a "white" shirt is about v 0.7, a
    # "black" one 0.25-0.3 (measured on sets named so).
    out[grey & (v >= 0.66)] = COLOURS.index("White")
    out[(v < 0.16) | (grey & (v < 0.34))] = COLOURS.index("Black")
    c = ~grey & (v >= 0.16)

    def put(mask, name):
        out[c & mask] = COLOURS.index(name)
    put((h < 15) | (h >= 345), "Red")
    put((h >= 15) & (h < 42), "Orange")
    put((h >= 42) & (h < 70), "Yellow")
    put((h >= 70) & (h < 165), "Green")
    put((h >= 165) & (h < 200), "Turquoise")
    put((h >= 200) & (h < 255), "Blue")
    put((h >= 255) & (h < 312), "Purple")
    put((h >= 312) & (h < 345), "Pink")
    put((h >= 312) & (h < 345) & (v < 0.55), "Purple")
    # Light reds are pink; dark oranges and yellows are browns; pale ones beige; dark blues navy.
    put(((h < 15) | (h >= 345)) & (s < 0.5) & (v > 0.7), "Pink")
    put((h >= 10) & (h < 50) & (v < 0.6) & ~((h < 15) & (s > 0.75)), "Brown")
    put((h >= 15) & (h < 60) & (s < 0.45) & (v >= 0.6), "Beige")
    put((h >= 200) & (h < 255) & (v < 0.42), "Navy")
    return out


def raster_regions(item, data, mesh, L, which):
    """Texels of each region's cloth, as (rgb array, weights) per region name, by drawing the
    region's triangles in UV space (the texture's own pixels, not the mesh's sparse samples)."""
    from PIL import Image, ImageDraw
    out = {}
    for gname, g in mesh.items():
        if gname not in MAIN_GROUPS:
            continue
        tex = data["textures"].get(item["subsets"].get(gname, "").lower())
        if tex is None:
            continue
        h, w = tex.shape[:2]
        F = g["faces"]
        F = F[(F < len(g["pos"])).all(1)]
        P = g["pos"][F]
        Nn = g["nrm"][F].mean(1) if g["nrm"] is not None and len(g["nrm"]) == len(g["pos"]) else np.zeros((len(F), 3))
        U = g["uv"][F]
        Jt = g["joint"][F]
        reg = which(P, Nn, Jt, L)
        for rname in set(reg) - {None}:
            img = Image.new("L", (w, h), 0)
            dr = ImageDraw.Draw(img)
            for t in np.nonzero(np.array([r == rname for r in reg]))[0]:
                uv = U[t]
                if np.ptp(uv[:, 0]) > 0.5 or np.ptp(uv[:, 1]) > 0.5:
                    continue                      # wraps around the texture's edge
                uv = uv % 1.0
                dr.polygon([(a * w, b * h) for a, b in uv], fill=255)
            mask = np.asarray(img) > 0
            if not mask.any():
                continue
            px = tex[mask]
            cloth = px[:, 3] >= 128
            out.setdefault(rname, []).append((px[cloth][:, :3].astype(float), tex, mask & (tex[:, :, 3] >= 128)))
    return out


def region_of(P, N, J, L):
    """Each triangle's region: torso front / back, arms, legs, or None (hands, feet, sides)."""
    out = []
    for p, n, j in zip(P, N, J):
        j = j[j >= 0]
        if not len(j):
            out.append(None)
            continue
        jj = np.bincount(j).argmax()
        if jj in ARM[:3] + ARM[5:8]:
            out.append("arms")
        elif jj in LEG or (jj == 40 and p[:, 2].mean() < L["crotch"]):
            out.append("legs")
        elif jj in TORSO:
            out.append("front" if n[1] > 0.35 else "back" if n[1] < -0.35 else None)
        else:
            out.append(None)
    return out


def to_lab(rgb):
    x = rgb / 255.0
    x = np.where(x > 0.04045, ((x + 0.055) / 1.055) ** 2.4, x / 12.92)
    M = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]])
    xyz = x @ M.T / np.array([0.9505, 1.0, 1.089])
    f = np.where(xyz > 0.008856, np.cbrt(xyz), 7.787 * xyz + 16 / 116)
    return np.c_[116 * f[:, 1] - 16, 500 * (f[:, 0] - f[:, 1]), 200 * (f[:, 1] - f[:, 2])]


def colour_stats(rgb, k=5, seed=0):
    """The cloth's colours: k-means in Lab with lightness halved (folds and shading change
    lightness, not hue); each cluster is named by a fairly bright member (the 70th lightness
    percentile, since the textures have shadows painted in); clusters of one name are merged.
    [(name, share)], largest first."""
    if len(rgb) < 20:
        return []
    rng = np.random.default_rng(seed)
    if len(rgb) > 6000:
        rgb = rgb[rng.choice(len(rgb), 6000, replace=False)]
    lab = to_lab(rgb)
    X = lab * np.array([0.5, 1, 1])
    C = X[rng.choice(len(X), min(k, len(X)), replace=False)]
    for _ in range(15):
        lbl = np.argmin(((X[:, None, :] - C[None]) ** 2).sum(2), 1)
        C = np.array([X[lbl == j].mean(0) if (lbl == j).any() else C[j] for j in range(len(C))])
    shares = {}
    for j in range(len(C)):
        mm = lbl == j
        if not mm.any():
            continue
        Ls = lab[mm, 0]
        rep = rgb[mm][np.argsort(Ls)[int(0.7 * (mm.sum() - 1))]]
        name = COLOURS[colour_names(rep[None].astype(float))[0]]
        shares[name] = shares.get(name, 0) + mm.mean()
    return sorted(shares.items(), key=lambda t: -t[1])


def pattern_stats(tex, mask):
    """Measures of the cloth texels' pattern: high-frequency contrast, and how much of it lies
    along one direction (stripes) or two (checks), from the masked region's spectrum."""
    ys, xs = np.nonzero(mask)
    if len(ys) < 200:
        return None
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    sub = tex[y0:y1, x0:x1, :3].astype(float).mean(2)
    mk = mask[y0:y1, x0:x1]
    # Largest axis-aligned rectangle fully inside the mask, roughly: shrink the box until 97 % inside.
    for _ in range(40):
        if mk.mean() >= 0.97 or min(mk.shape) < 16:
            break
        rows, cols = mk.mean(1), mk.mean(0)
        if rows.min() <= cols.min():
            k = 0 if rows[0] <= rows[-1] else -1
            sub, mk = (sub[1:], mk[1:]) if k == 0 else (sub[:-1], mk[:-1])
        else:
            k = 0 if cols[0] <= cols[-1] else -1
            sub, mk = (sub[:, 1:], mk[:, 1:]) if k == 0 else (sub[:, :-1], mk[:, :-1])
    if min(sub.shape) < 16:
        return None
    a = sub - sub.mean()
    # Shading is smooth; patterns are not: remove a blurred copy.
    from PIL import Image, ImageFilter
    blur = np.asarray(Image.fromarray(np.clip(sub, 0, 255).astype("u1")).filter(ImageFilter.GaussianBlur(4)), float)
    hp = sub - blur
    contrast = float(np.abs(hp).mean())
    win = np.outer(np.hanning(hp.shape[0]), np.hanning(hp.shape[1]))
    f = np.abs(np.fft.fftshift(np.fft.fft2(hp * win))) ** 2
    cy, cx = f.shape[0] // 2, f.shape[1] // 2
    f[cy, cx] = 0
    tot = f.sum() + 1e-9
    rowline = f[cy - 1:cy + 2, :].sum() / tot      # energy along kx: vertical stripes
    colline = f[:, cx - 1:cx + 2].sum() / tot      # along ky: horizontal stripes
    # Stripes: the high-pass image is nearly constant along them, so the row (or column) means
    # keep most of its variance; noise, prints and seams keep little.
    var = hp.var() + 1e-9
    rows = float(hp.mean(1).var() / var)
    cols = float(hp.mean(0).var() / var)
    return dict(contrast=contrast, hline=float(colline), vline=float(rowline), rows=rows, cols=cols)


# ---------------------------------------------------------------- phrases

# Id -> English. Translations: clothes_phrases.json (the integrator's file, all 19 languages).
ENGLISH = {
    "CasClothSleeveless": "sleeveless",
    "CasClothSleevesShort": "short sleeves",
    "CasClothSleevesElbow": "elbow-length sleeves",
    "CasClothSleevesThreeQuarter": "three-quarter sleeves",
    "CasClothSleevesLong": "long sleeves",
    "CasClothGloves": "gloves",
    "CasClothHighNeck": "high neck",
    "CasClothLowNeckline": "low neckline",
    "CasClothStraps": "thin straps",
    "CasClothBareShoulders": "bare shoulders",
    "CasClothBareMidriff": "bare midriff",
    "CasClothOpenBack": "open back",
    "CasClothBackBulk": "hood or big collar at the back",
    "CasClothTopHips": "falls over the hips",
    "CasClothTopThighs": "falls to mid-thigh",
    "CasClothVeryShort": "very short bottom, high on the thighs",
    "CasClothBareLegs": "bare legs",
    "CasClothShorts": "shorts",
    "CasClothShortsKnee": "knee-length shorts",
    "CasClothTrousersCalf": "calf-length trousers",
    "CasClothTrousersLong": "long trousers",
    "CasClothSkirtMini": "mini skirt",
    "CasClothSkirtAboveKnee": "skirt above the knee",
    "CasClothSkirtKnee": "knee-length skirt",
    "CasClothSkirtCalf": "calf-length skirt",
    "CasClothSkirtLong": "long skirt, to the ankles",
    "CasClothDressMini": "mini dress",
    "CasClothDressAboveKnee": "dress above the knee",
    "CasClothDressKnee": "knee-length dress",
    "CasClothDressCalf": "calf-length dress",
    "CasClothDressLong": "long dress, to the ankles",
    "CasClothOuterThigh": "long top layer down to mid-thigh",
    "CasClothOuterKnee": "long top layer down to the knee",
    "CasClothOuterCalf": "long top layer down to the calf",
    "CasClothOuterAnkle": "long top layer down to the ankles",
    "CasClothLegsCovered": "legs covered underneath",
    "CasClothLongerBack": "longer at the back",
    "CasClothPlain": "plain",
    "CasClothPatterned": "patterned",
    "CasClothStriped": "striped",
    "CasClothTopPart": "top:",
    "CasClothBottomPart": "bottom:",
    "CasClothFront": "front:",
    "CasClothBack": "back:",
}
for _c in COLOURS:
    ENGLISH["CasClothCol" + _c] = {"Navy": "navy blue", "Turquoise": "turquoise"}.get(_c, _c.lower())

# Colours close enough that shading alone moves a texel from one to the other: the smaller is
# folded into the larger (a black shirt's grey highlights are not a second colour).
NEAR = {frozenset(p) for p in (("Black", "Grey"), ("Grey", "White"), ("Brown", "Beige"), ("Brown", "Orange"),
                               ("Blue", "Navy"), ("Blue", "Turquoise"), ("Pink", "Purple"), ("Pink", "Red"),
                               ("Red", "Orange"), ("Yellow", "Beige"), ("Green", "Turquoise"), ("Black", "Navy"),
                               ("Black", "Brown"), ("Yellow", "Orange"), ("Beige", "White"), ("Purple", "Blue"),
                               ("Red", "Purple"), ("Grey", "Beige"))}

# Near enough for the name's colour word to confirm the texture's (stricter than NEAR: a dark
# denim measured black does not confirm "blue").
AGREE = NEAR - {frozenset(p) for p in (("Black", "Navy"), ("Black", "Brown"), ("Beige", "White"), ("Grey", "Beige"),
                                       ("Purple", "Blue"), ("Red", "Purple"))}

# Colour words of the internal names (their last part, "afbodydress_redfloral"), for the check.
NAME_COLOURS = {"Black": "black|blk", "White": "white|wht|ivory", "Grey": "grey|gray|charcoal|silver",
                "Brown": "brown|chocolate|coffee|mocha|camel|tan", "Beige": "beige|cream|khaki|sand|tan|camel",
                "Red": "red|maroon|burgundy|burgandy|crimson|cherry|wine", "Orange": "orange|rust",
                "Yellow": "yellow|lemon|gold|mustard", "Green": "green|olive|lime|sage|forest|celadon|mint",
                "Turquoise": "aqua|teal|turq|cyan", "Blue": "blue|denim|jean", "Navy": "navy|denim",
                "Purple": "purple|violet|lavender|plum|grape|lilac", "Pink": "pink|rose|fuchsia|magenta|salmon"}


def name_colours(name):
    tail = name.lower().split("_", 1)[1] if "_" in name else ""
    return {c for c, rx in NAME_COLOURS.items() if re.search(rx, tail)}


def merged_colours(cs):
    """[(name, share)] after folding near shades into the larger colour; at most 3, each 15 %+."""
    kept = []
    for name, sh in cs:
        for i, (k, ks) in enumerate(kept):
            if frozenset((k, name)) in NEAR:
                kept[i] = (k, ks + sh)
                break
        else:
            kept.append((name, sh))
    kept.sort(key=lambda t: -t[1])
    return [(n, s) for n, s in kept if s >= 0.15][:3]


def part_look(regs, names, pattern_from):
    """Colours and pattern of a part (regions `names`): (colour list, pattern id or None)."""
    chunks = [a for r in names for a in regs.get(r, [])]
    if not chunks:
        return None
    rgb = np.concatenate([a[0] for a in chunks])
    if len(rgb) < 100:
        return None
    cols = merged_colours(colour_stats(rgb))
    pat = None
    for r in pattern_from:
        big = max(regs.get(r, []), key=lambda a: a[2].sum(), default=None)
        ps = pattern_stats(big[1], big[2]) if big is not None else None
        if ps:
            second = cols[1][1] if len(cols) > 1 else 0.0
            if max(ps["rows"], ps["cols"]) > 0.7 and ps["contrast"] > 14:
                pat = "CasClothStriped"
            elif ps["contrast"] > 14 and second >= 0.2:
                pat = "CasClothPatterned"
            elif ps["contrast"] < 7.5 and cols and cols[0][1] >= 0.9:
                pat = "CasClothPlain"
            break
    return cols, pat


def look_ids(look):
    cols, pat = look
    return ([pat] if pat else []) + ["CasClothCol" + c for c, _ in cols]


def same_look(a, b):
    if not a or not b or not a[0] or not b[0]:
        return True
    ma, mb = a[0][0][0], b[0][0][0]
    return (ma == mb or frozenset((ma, mb)) in NEAR) and (a[1] == b[1] or None in (a[1], b[1]))


def length_id(r, kinds):
    """r: 0 at the crotch, 1 at the ankle."""
    for lim, k in zip((0.2, 0.42, 0.62, 0.88, 9), kinds):
        if r < lim:
            return k


def describe(item, data, lm, colours=True):
    """(phrase ids, facts) of one clothing set, or (None, None) without geometry."""
    m = measure(item, data, lm)
    if m is None:
        return None, None
    mesh = data["meshes"][item["mesh"].lower()]
    s = m["_s"]
    if s["area"][s["cloth"]].sum() < 0.03 * s["area"].sum():
        return None, None                    # bare skin
    # A painted skin on the nude mesh (skin tones, mannequins, aliens, zombies, sunburn) has an
    # opaque texture: its alpha is no garment's edge. (Opaque costumes on their own meshes, the
    # gorilla suit, are whole-body coverings and stay.)
    if "naked" in item["mesh"].lower() or item["category"] & 128:
        texs = [data["textures"].get(t.lower()) for t in item["subsets"].values()]
        if all(t is None or (t[:, :, 3] < 128).mean() < 0.005 for t in texs):
            return None, None
    out = item["outfit"]
    has_top, has_bottom = bool(out & 0x0C), bool(out & 0x18)
    f = {}
    ids = []
    # A painted skin (tattoos, sunburn, "fried") leaves the alpha half-way in many bands: such a
    # profile is no clean edge, so that limb's length is not said.
    def clean(prof):
        p = prof[~np.isnan(prof)]
        return len(p) > 0 and np.mean((p > 0.25) & (p < 0.75)) < 0.2
    if "arm_prof" in m and not clean(m["arm_prof"]):
        m.pop("sleeve", None)
    if "leg_prof" in m and not clean(m["leg_prof"]):
        m.pop("leg", None)
    # ---- the top part
    if has_top and "sleeve" in m:
        other_arms = any(k not in MAIN_GROUPS and np.isin(g["joint"], ARM).any() for k, g in mesh.items())
        sl = m["sleeve"]
        f["sleeve"] = sl
        if sl < 0.08:
            sid = "CasClothSleeveless"
        elif sl < 0.5:
            sid = "CasClothSleevesShort"
        elif sl < 0.65:
            sid = "CasClothSleevesElbow"
        elif sl < 0.9:
            sid = "CasClothSleevesThreeQuarter"
        else:
            sid = "CasClothSleevesLong"
        if other_arms and sid in ("CasClothSleeveless", "CasClothSleevesShort"):
            sid = None                       # sheer or separate sleeves in another material
        chest = m.get("front_chest", 0)
        if sid:
            ids.append(sid)
        if m.get("hand", 0) > 0.6:
            ids.append("CasClothGloves")
        if chest >= 0.4:
            if m.get("neck", 0) >= 0.6:
                ids.append("CasClothHighNeck")
            elif m.get("front_top", 1) <= 0.6 and chest >= 0.8:
                ids.append("CasClothLowNeckline")
            if sid == "CasClothSleeveless":
                st = m.get("shoulder_top", 1)
                if st < 0.15:
                    ids.append("CasClothBareShoulders")
                elif st < 0.4:
                    ids.append("CasClothStraps")
            if m.get("front_belly", 1) < 0.4:
                ids.append("CasClothBareMidriff")
            if m.get("back_top", 1) <= min(0.55, m.get("front_top", 1) - 0.3):
                ids.append("CasClothOpenBack")
        if m.get("hood", 0) > 0.002:
            ids.append("CasClothBackBulk")
        lt = m.get("lowest_top", np.nan)
        if out == 4 and not np.isnan(lt):
            f["lowest_top"] = lt
            if lt >= 0.7:
                ids.append("CasClothTopThighs")
            elif lt >= 0.3:
                ids.append("CasClothTopHips")
    # ---- the bottom part
    skirt = has_bottom and m.get("skirt_area", 0) > 0.002 and "hem_front" in m and "hem_back" in m
    leg = m.get("leg", None)
    kind = None
    if has_bottom:
        if skirt:
            hem = m["hem"]
            f["hem"] = hem
            if leg is not None and leg > hem + 0.2:
                kind = "outer"
                ids.append(length_id(hem, ("CasClothOuterThigh", "CasClothOuterThigh", "CasClothOuterKnee",
                                           "CasClothOuterCalf", "CasClothOuterAnkle")))
                ids.append("CasClothLegsCovered")
            else:
                kind = "skirt"
                ids.append(length_id(hem, ("CasClothSkirtMini", "CasClothSkirtAboveKnee", "CasClothSkirtKnee",
                                           "CasClothSkirtCalf", "CasClothSkirtLong")))
            # (The skirt's width at its hem against the hips, m["skirt_flare"], did not tell flared
            # skirts from straight ones by their names: a poodle skirt measured 0.74. Not said.)
            if m["hem_back"] - m["hem_front"] > 0.25:
                ids.append("CasClothLongerBack")
        elif leg is not None and leg < 0.25 and m.get("mid_vert", 0) > 0.004:
            kind = "skirt"
            f["leg"] = leg
            ids.append("CasClothSkirtMini")
        elif leg is not None and leg < 0.25 and m.get("mid_vert", 0) > 0.0025:
            f["leg"] = leg                   # a very short skirt or shorts: not said
        elif leg is not None:
            f["leg"] = leg
            if leg < 0.1 and out & 8 and np.nanmax(m["leg_prof"][:4]) < 0.5:
                ids.append("CasClothBareLegs")
            elif leg < 0.1:
                ids.append("CasClothVeryShort")
            elif leg < 0.35:
                ids.append("CasClothShorts")
            elif leg < 0.62:
                ids.append("CasClothShortsKnee")
            elif leg < 0.95:
                ids.append("CasClothTrousersCalf")
            else:
                ids.append("CasClothTrousersLong")
    # ---- colours and patterns (from the texture's cloth texels)
    L = m["_L"]
    regs = raster_regions(item, data, mesh, L, region_of) if colours else {}
    top = part_look(regs, ("front", "back", "arms"), ("front", "back")) if has_top else None
    # A bottom alone has its hips and waistband in the torso regions; a full outfit's belong to its top.
    bot = (part_look(regs, ("legs",) if has_top else ("legs", "front", "back"), ("legs", "front"))
           if has_bottom else None)
    front = part_look(regs, ("front",), ("front",)) if has_top else None
    back = part_look(regs, ("back",), ("back",)) if has_top else None
    looks = [x for x in (top, bot) if x and x[0]]
    # Colours said only when they agree with the name's colour words, if it has any.
    nc = name_colours(item["name"])
    said = {c for x in looks for c, _ in x[0]}
    agree = not nc or any(a == b or frozenset((a, b)) in AGREE for a in nc for b in said)
    f["colours"] = [c for x in looks for c, _ in x[0]]
    f["agree"] = agree
    if kind == "skirt" and out & 8 and top and bot and same_look(top, bot):
        ids = [i.replace("CasClothSkirt", "CasClothDress") for i in ids]
    if looks and agree:
        def with_sides(look):
            if front and back and front[0] and back[0] and not same_look(front, back) \
                    and front[0][0][1] >= 0.5 and back[0][0][1] >= 0.5:
                return ["CasClothFront"] + look_ids(front) + ["CasClothBack"] + look_ids(back)
            return look_ids(look)
        if top and bot and not same_look(top, bot):
            ids += ["CasClothTopPart"] + with_sides(top) + ["CasClothBottomPart"] + look_ids(bot)
        elif top:
            ids += with_sides(top)
        else:
            ids += look_ids(looks[0])
    return [i for i in ids if i], f


# ---------------------------------------------------------------- the check against the names

CHECKS = [
    # (feature, label, name regex, accepted ids)
    ("sleeves", "none", r"sleeveless|tanktop|halter|tube|strapless|camisole|bikini",
     {"CasClothSleeveless"}),
    ("sleeves", "short", r"shortsleeve|tshirt|teeshirt",
     {"CasClothSleevesShort", "CasClothSleevesElbow"}),
    ("sleeves", "long", r"longsleeve|turtleneck|sweater(?!vest)|longcoat|trench",
     {"CasClothSleevesLong", "CasClothSleevesThreeQuarter"}),
    ("legs", "shorts", r"(?<!long)(?<!knee)(?<!board)(?<!big)shorts(?!kirt|leeve)|minishort|hotpant",
     {"CasClothShorts", "CasClothVeryShort"}),
    ("legs", "knee", r"longshorts|kneeshorts|boardshorts|bigshorts|bermuda|capri|clamdigger",
     {"CasClothShortsKnee", "CasClothTrousersCalf"}),
    ("legs", "long", r"pants|jeans|slacks|trouser",
     {"CasClothTrousersLong", "CasClothTrousersCalf", "CasClothLegsCovered"}),
    ("skirt", "skirt", r"skirt|dress(?!pants|shirt)|gown|kilt",
     {i for i in ENGLISH if i.startswith(("CasClothSkirt", "CasClothDress", "CasClothOuter"))}),
    ("skirt", "mini", r"miniskirt|microminiskirt|minidress",
     {"CasClothSkirtMini", "CasClothSkirtAboveKnee", "CasClothDressMini", "CasClothDressAboveKnee"}),
    ("skirt", "long", r"dresslong|longdress|gown|longskirt|skirtlong",
     {"CasClothSkirtLong", "CasClothSkirtCalf", "CasClothDressLong", "CasClothDressCalf", "CasClothOuterAnkle",
      "CasClothOuterCalf"}),
    ("neck", "turtleneck", r"turtleneck|mockneck", {"CasClothHighNeck"}),
]


def check(rows):
    """Agreement with the internal names: per check, how many named sets got an accepted phrase
    of that feature, a wrong phrase of that feature, or none."""
    feats = {"sleeves": {i for i in ENGLISH if i.startswith(("CasClothSleeve",))},
             "legs": {"CasClothShorts", "CasClothVeryShort", "CasClothShortsKnee", "CasClothTrousersCalf",
                      "CasClothTrousersLong", "CasClothBareLegs", "CasClothLegsCovered"}
             | {i for i in ENGLISH if i.startswith(("CasClothSkirt", "CasClothDress", "CasClothOuter"))},
             "skirt": {i for i in ENGLISH if i.startswith(("CasClothSkirt", "CasClothDress", "CasClothOuter",
                                                            "CasClothShorts", "CasClothTrousers"))}
             | {"CasClothVeryShort", "CasClothBareLegs"},
             "neck": {"CasClothHighNeck", "CasClothLowNeckline"}}
    for feat, label, rx, ok in CHECKS:
        good = bad = none = 0
        wrong = []
        for item, ids in rows:
            text = (item["name"] + " " + (item["mesh"] or "")).lower()
            if not re.search(rx, text):
                continue
            if feat == "neck" and not item["outfit"] & 0x0C:
                continue
            got = [i for i in ids if i in feats[feat]]
            if not got:
                none += 1
            elif set(got) & ok:
                good += 1
            else:
                bad += 1
                wrong.append("%s (%s)" % (item["name"], ",".join(got)))
        said = good + bad
        print("%-8s %-10s named %4d  said %4d  right %5.1f %%  (unsaid %d)%s" % (
            feat, label, good + bad + none, said, 100.0 * good / said if said else 0, none,
            ("  e.g. " + "; ".join(wrong[:3])) if wrong else ""))
    # Colours: the first colour said against the name's colour words (sets naming one colour).
    good = n = 0
    for item, ids in rows:
        nc = name_colours(item["name"])
        cols = [i[len("CasClothCol"):] for i in ids if i.startswith("CasClothCol")]
        if len(nc) != 1 or not cols:
            continue
        n += 1
        c = next(iter(nc))
        good += cols[0] == c or frozenset((c, cols[0])) in NEAR
    print("colours  first said agrees with the name's one colour word (or a near shade): %d / %d" % (good, n))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--cache")
    ap.add_argument("--show")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--fast", action="store_true", help="with --check: the cut only, no colours")
    a = ap.parse_args(argv)
    data = extract(a.cache)
    lm = landmarks(data["meshes"])
    rows, lines = [], []
    stats = dict(total=0, phrased=0, colours=0, cut=0)
    for key in sorted(data["items"]):
        item = data["items"][key]
        if a.show and a.show.lower() not in item["name"].lower():
            continue
        stats["total"] += 1
        try:
            ids, facts = describe(item, data, lm, colours=not a.fast)
        except Exception as e:                    # one odd mesh must not stop the rest
            print("error:", item["name"], repr(e), file=sys.stderr)
            ids, facts = None, None
        if not ids:
            if a.show:
                print(item["name"], item["mesh"], "-> nothing")
            continue
        stats["phrased"] += 1
        stats["colours"] += any(i.startswith("CasClothCol") for i in ids)
        stats["cut"] += any(not i.startswith(("CasClothCol", "CasClothPlain", "CasClothPatterned", "CasClothStriped",
                                              "CasClothTopPart", "CasClothBottomPart", "CasClothFront",
                                              "CasClothBack")) for i in ids)
        rows.append((item, ids))
        lines.append("%08x\t%08x\t%s" % (key[0], key[1], ",".join(ids)))
        if a.show:
            print(item["name"], item["mesh"], {k: (round(float(v), 2) if isinstance(v, (float, np.floating)) else v)
                                               for k, v in facts.items()})
            print("   ", ", ".join(ENGLISH[i] for i in ids))
    print("%(total)d sets, %(phrased)d with a phrase (%(cut)d a cut, %(colours)d colours)" % stats)
    if a.check:
        check(rows)
    if not a.show and not a.fast:
        with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("# Create a Sim clothes (skin sets 0xEBCF3E27, outfit top / body / bottom): group, instance (hex),\n"
                     "# phrase ids (Str::<Id>, English in tools/cas_clothes.py ENGLISH). Written by tools/cas_clothes.py.\n"
                     "# Order: the top's cut, the bottom's cut, then pattern and colours (CasClothTopPart / CasClothBottomPart\n"
                     "# and CasClothFront / CasClothBack introduce what follows them).\n")
            fh.write("\n".join(lines) + "\n")
        print("wrote", OUT)
    return 0


if __name__ == "__main__" and sys.argv[1:2] == ["--extract"]:
    import time
    t0 = time.time()
    d = extract(sys.argv[2])
    print(len(d["items"]), "sets", len(d["meshes"]), "meshes", len(d["textures"]), "textures",
          "%.0f s" % (time.time() - t0))
elif __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
