"""Describe Create a Sim's hair styles (and the headwear sold with them) from their meshes and textures.

  python tools/cas_hair.py            write tools/cas_hair.tsv (read by tools/cas_words.py)
  python tools/cas_hair.py --report   also print each mesh's measures and the agreement with the
                                      designers' names (calibration)

Static analysis of the installed game only (reads the packages, never writes them). The game folder
is $SIMS2_GAME, else the Steam Legacy Collection on C: or S: (tools/cas_archetypes.py).

Files (verified on the Legacy Collection, 2026-12-07):
- Hair styles are "skin" property sets 0xEBCF3E27 with `outfit` bit 1, in each pack's
  TSData/Res/Catalog/Skins/Skins.package (a later pack replaces an earlier one's set with the same
  group and instance). The game captions their grid cells "hair_0x<group>_0x<instance>". 8727 human
  sets share about 400 meshes (one per style and age, the colours are other textures).
- A set's 3IDR (0xAC506764, same group and instance) lists its resources; `shapekeyidx` is the SHPE's,
  `override<n>subset` / `override<n>resourcekeyidx` give each subset's TXMT (0x49596978): a hat set
  has a subset "hat" whose material is named after the mesh and the hat's material
  ("afhairhatclassicstrawup_blackribbon"; the name's last word is the hair's colour).
- The SHPE names its GMND; the GMDC (all in Base/TSData/Res/Sims3D) has groups named after the
  subsets: "hair", "hair_alpha3", "bangs_l3", "base", ... and, for headwear sold with the hair,
  "hat", "earmuff", "shield", "*_beanie", "mask", ... (many hats are in the "hair" group: those
  meshes are not measured as hair). Positions in metres: x left-right, +y forward, z up.
- A TXMT's stdMatBaseTextureName names its TXTR (0x1C4A276C); the TXTR's instance is
  0xFF000000 | CRC-24 (OpenPGP) of "<name>_txtr" in lower case. Its largest embedded mip (DXT) is
  enough for the colours.

Method: each age has a head frame from the game's own meshes: the bald scalp ("afHairBald": crown,
front, back), the face archetype meshes (chin, ear height) and the bare body ("afBodyNaked", T pose:
shoulder line, armpits). Rays are cast from the head's axis against the hair's triangles (front for a
fringe, sides at the ear lobes, behind and below); the length is where the lowest 0.5 % of the hair's
vertices end, against the body's landmarks. Hair far outside the scalp makes the volume and the
masses (tied back, two bunches). Thresholds were set on the designers' names ("long", "pony",
"bangs", ...): `--report` prints the agreement.
"""

import collections
import glob
import os
import re
import struct
import sys
import io

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cas_archetypes as ca  # noqa: E402
import dbpf  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "cas_hair.tsv")

T_SKIN, T_TXMT, T_TXTR = 0xEBCF3E27, 0x49596978, 0x1C4A276C
ID_POS = 0x5B830781

# Phrase ids: Str::<id>. Cas* are the vocabulary's words (tools/cas_words.tsv), CasHair* are this
# script's own (English here, written to tools/cas_hair.tsv's header for tools/cas_words.py).
ENGLISH = {
    "CasHairChinLength": "chin length",
    "CasHairShoulderLength": "shoulder length",
    "CasHairVeryLong": "very long, down the back",
    "CasHairShortFront": "short at the front",
    "CasHairLongerBack": "longer at the back",
    "CasHairOverEars": "over the ears",
    "CasHairEarsShowing": "ears showing",
    "CasHairTiedBack": "tied at the back",
    "CasHairTiedHigh": "tied up on top",
    "CasHairPiledHigh": "volume on top",
    "CasHairVoluminous": "voluminous",
    "CasHairTwoBunches": "two bunches",
    "CasHairLongStrip": "strip from front to back",
    "CasHairCloseToHead": "close to the head",
    "CasHairWideBrim": "wide brim",
    "CasHairPeakFront": "peak at the front",
    "CasHairTall": "tall",
    "CasHairRibbon": "ribbon",
    "CasHairFeather": "feather",
    "CasHairPompom": "pompom",
    "CasHairFlowers": "flowers",
    "CasHairTwoSideBuns": "two buns on the sides",
    "CasHairSeveralTones": "several shades",
    "CasHairLowBun": "low bun at the nape",
    "CasHairFramesFace": "framing the face",
    "CasHairNapeClear": "bare nape",
    "CasHairAsymmetric": "asymmetric, longer on one side",
    "CasHairClipBack": "hair clip at the back",
    "CasHairClipSide": "hair clip on the side",
    "CasHairClipTop": "hair clip on top",
    "CasHairDreads": "dreadlocks",
    "CasHairBraided": "braided",
    "CasHairFrizzy": "frizzy",
    "CasHairCurly": "curly",
    "CasHairWavy": "wavy",
}

HEADWEAR_GROUP = re.compile(r"hat|earmuff|shield|beanie|blade|bandana|mask|clip|^band$|feather|helmet|"
                            r"glass|shin|patch|netting|crown|beard|veil|tiara|flower|wreath")
# Names whose mesh is not hair (costumes, masks), whose headwear covers the hair, or carries an accessory.
COSTUME = re.compile(r"mascot|mask|lobot|gorilla|bunny|commercial|costume|statue|genie|clown|veil|wedding|"
                     r"towel|turban|villain|magician|leafy", re.I)
COVERING = re.compile(r"hat|beanie|bandana|helmet|cap|hood|bonnet", re.I)
ACCESSORY = re.compile(r"earmuff|headband|band|wreath|crown|tiara|leafy|flower|rosette|barret|clip", re.I)
# Headwear that itself hangs below the chin (hoods, ear flaps, scarves, fronds): no hair length.
HANGING_HEADWEAR = re.compile(r"hood|aviator|earhat|bonnet|turban|helmet|scarf|veil|fronds|snow|witch", re.I)

AGE_FRAME = {"af": "af", "yf": "af", "ef": "af", "uf": "af",
             "am": "am", "ym": "am", "em": "am", "um": "am", "au": "am", "uu": "am",
             "tf": "tf", "tm": "tm", "cf": "cu", "cm": "cu", "cu": "cu", "pf": "pu", "pm": "pu", "pu": "pu"}


# ---------------------------------------------------------------- reading the game files

def rstr(d, p):
    n = d[p]
    return d[p + 1:p + 1 + n].decode("latin1"), p + 1 + n


def parse_gmdc_groups(d):
    """{group name (lower case): [(positions Nx3, triangles Mx3)]} of a GMDC."""
    p = 4
    links, = struct.unpack_from("<I", d, p); p += 4 + 16 * links
    blocks, = struct.unpack_from("<I", d, p); p += 4 + 4 * blocks
    _, p = rstr(d, p); p += 8
    _, p = rstr(d, p); p += 8
    _, p = rstr(d, p)
    count, = struct.unpack_from("<I", d, p); p += 4
    elements = []
    for _ in range(count):
        num, ident, rep, _bf, _sf, blen = struct.unpack_from("<6I", d, p); p += 24
        elements.append((num, ident, rep, d[p:p + blen])); p += blen
        items, = struct.unpack_from("<I", d, p); p += 4 + 2 * items
    nlinks, = struct.unpack_from("<I", d, p); p += 4
    link_pos = []
    for _ in range(nlinks):
        n, = struct.unpack_from("<I", d, p); p += 4
        used = struct.unpack_from("<%dH" % n, d, p); p += 2 * n
        p += 8
        for _ in range(3):              # alias lists (empty in every hair mesh)
            n, = struct.unpack_from("<I", d, p); p += 4 + 2 * n
        pos = None
        for k in used:
            e = elements[k]
            if e[1] == ID_POS and e[3]:
                pos = np.frombuffer(e[3], "<f4").reshape(e[0], 3).astype(float)
                break
        link_pos.append(pos)
    ngroups, = struct.unpack_from("<I", d, p); p += 4
    out = {}
    for _ in range(ngroups):
        _prim, li = struct.unpack_from("<Ii", d, p); p += 8
        gname, p = rstr(d, p)
        fc, = struct.unpack_from("<I", d, p); p += 4
        faces = np.frombuffer(d[p:p + 2 * fc], "<u2").astype(int); p += 2 * fc
        p += 4
        sc, = struct.unpack_from("<I", d, p); p += 4 + 2 * sc
        pos = link_pos[li] if 0 <= li < len(link_pos) else None
        if pos is None or not len(faces):
            continue
        tri = faces[:len(faces) // 3 * 3].reshape(-1, 3)
        tri = tri[(tri < len(pos)).all(1)]
        out.setdefault(gname.lower(), []).append((pos, tri))
    return out


def crc24(b):
    c = 0xB704CE
    for x in b:
        c ^= x << 16
        for _ in range(8):
            c <<= 1
            if c & 0x1000000:
                c ^= 0x864CFB
    return c & 0xFFFFFF


class Game:
    def __init__(self):
        self.files = []
        for pack in ca.packs():
            for sub in ("Sims3D", "3D"):
                self.files += sorted(glob.glob(os.path.join(ca.GAME, pack, "TSData", "Res", sub, "*.package")))
        self.at = {}          # (type, group, instance, hi) -> file, later packs win
        self.txtr_at = {}     # instance -> [(file, key)]
        for f in self.files:
            for k in ca.index_entries(f):
                if k[0] in (ca.T_SHPE, T_TXMT, ca.T_GMDC):
                    self.at[k] = f
                elif k[0] == T_TXTR:
                    self.txtr_at.setdefault(k[2], []).append((f, k))
        self.pk = {}
        self.gmdc = None

    def package(self, f):
        if f not in self.pk:
            self.pk[f] = dbpf.Package(f)
        return self.pk[f]

    def read(self, key):
        f = self.at.get(tuple(key))
        if not f:
            return None
        pk = self.package(f)
        for e in pk.entries:
            if e[:4] == tuple(key):
                return pk.read(e)
        return None

    def gmdc_named(self, name):
        if self.gmdc is None:
            self.gmdc = {}
            for k, f in self.at.items():
                if k[0] != ca.T_GMDC:
                    continue
                pk = self.package(f)
                for e in pk.entries:
                    if e[:4] == k:
                        d = pk.read(e)
                        m = re.search(rb"([A-Za-z0-9_~\-]+)_tslocator_gmdc", d[:400])
                        if m:
                            self.gmdc[m.group(1).decode().lower()] = d
        return self.gmdc.get(name.lower())

    def mesh_name(self, shpe):
        d = self.read((ca.T_SHPE,) + tuple(shpe))
        m = re.search(rb"([A-Za-z0-9_~\-]+)_tslocator_gmnd", d or b"")
        return m.group(1).decode() if m else None

    def txmt(self, key):
        """(material name, base texture name) of a TXMT."""
        d = self.read(key)
        if not d:
            return None, None
        m = re.search(rb"([\w\-~]+)_txmt", d[:300])
        name = m.group(1).decode().lower() if m else None
        tex = None
        i = d.find(b"stdMatBaseTextureName")
        if i >= 0:
            # The value: a 7-bit length prefixed string, else a u32 length prefixed one; a
            # "##0x1c050000!" group prefix goes.
            k = i + len("stdMatBaseTextureName")
            n = d[k]
            val = d[k + 1:k + 1 + n]
            if not re.fullmatch(rb"[\w\-~!#]+", val or b"-"):
                n, = struct.unpack_from("<I", d, k)
                val = d[k + 4:k + 4 + n]
            tex = val.decode("latin1").lower()
            if "!" in tex:
                tex = tex.split("!", 1)[1]
        return name, tex

    def texture(self, name):
        """RGBA array (largest embedded mip) of a TXTR by name, or None."""
        from PIL import Image
        inst = 0xFF000000 | crc24((name + "_txtr").encode())
        for f, k in self.txtr_at.get(inst, []):
            pk = self.package(f)
            for e in pk.entries:
                if e[:4] != k:
                    continue
                d = pk.read(e)
                m = re.search(rb"[\w\-~]+_txtr", d[:300])
                if not m or name not in m.group(0).decode("latin1").lower():
                    continue
                i = m.end()
                w, h, fmt, _mips = struct.unpack_from("<4I", d, i)
                i += 28
                i += 1 + d[i]
                cnt, = struct.unpack_from("<I", d, i); i += 4
                best = None
                for lvl in range(cnt):
                    t = d[i]; i += 1
                    lw, lh = max(1, w >> (cnt - 1 - lvl)), max(1, h >> (cnt - 1 - lvl))
                    if t == 0:
                        sz, = struct.unpack_from("<I", d, i); i += 4
                        best = (lw, lh, d[i:i + sz]); i += sz
                    else:
                        i += 1 + d[i]
                if not best or best[0] < 8:
                    return None
                four = {4: b"DXT1", 5: b"DXT3", 6: b"DXT5"}.get(fmt)
                if not four:
                    return None
                lw, lh, data = best
                head = struct.pack("<4sIIIIIII44sII4sIIIIIIIIII", b"DDS ", 124, 0x81007, lh, lw, len(data), 0, 1,
                                   b"\0" * 44, 32, 4, four, 0, 0, 0, 0, 0, 0x1000, 0, 0, 0, 0)
                try:
                    img = Image.open(io.BytesIO(head + data)).convert("RGBA")
                except Exception:
                    return None
                return np.asarray(img).astype(float)
        return None


def load_sets():
    sets, refs = {}, {}
    for pack in ca.packs():
        pk = dbpf.Package(os.path.join(ca.GAME, pack, "TSData", "Res", "Catalog", "Skins", "Skins.package"))
        for e in pk.entries:
            if e[0] == T_SKIN:
                c = ca.parse_cpf(pk.read(e))
                if c and c.get("type") == "skin" and int(c.get("outfit", 0)) & 1 and c.get("species", 1) == 1:
                    sets[(e[1], e[2])] = c
                else:
                    sets.pop((e[1], e[2]), None)
            elif e[0] == ca.T_3IDR:
                refs[(e[1], e[2])] = ca.parse_3idr(pk.read(e))
    for k, c in sets.items():
        r = refs.get(k, [])
        si = int(c.get("shapekeyidx", 1))
        c["_shpe"] = r[si][1:] if si < len(r) and r[si][0] == ca.T_SHPE else None
        subs = {}
        for j in range(int(c.get("numoverrides", 0))):
            sub = str(c.get("override%dsubset" % j, "")).lower()
            ri = int(c.get("override%dresourcekeyidx" % j, -1))
            if 0 <= ri < len(r) and r[ri][0] == T_TXMT:
                subs[sub] = r[ri]
        c["_subsets"] = subs
    return sets


# ---------------------------------------------------------------- head frames

def merged(groups, keep):
    V, T, o = [], [], 0
    for g, lst in groups.items():
        if keep(g):
            for P, t in lst:
                V.append(P)
                T.append(t + o)
                o += len(P)
    if not V:
        return None, None
    return np.vstack(V), np.vstack(T)


def head_frames(game, hair_meshes):
    """Per age: chin, crown, head centre y, half width, ear height, shoulder line, armpits."""
    sets = ca.load_catalog()
    M = ca.Meshes()
    faces = {}
    for (t, g, i), c in sets.items():
        if t != ca.T_ARCH or not c["_shpe"]:
            continue
        name, P, U = M.mesh(c["_shpe"])
        if P is None or len(P) < 464 or name[:2] in faces:
            continue
        faces[name[:2]] = P
    bodies = {}
    for pfx in ("af", "am", "tf", "tm", "cu", "pu"):
        for nm in (pfx + "BodyNaked", pfx + "BodyNakedLOD15"):
            d = game.gmdc_named(nm)
            if d:
                V, _ = merged(parse_gmdc_groups(d), lambda g: True)
                bodies[pfx] = V
                break
    frames = {}
    for pfx in ("af", "am", "tf", "tm", "cu", "pu"):
        cap = hair_meshes.get(pfx + "hairbald")
        F, B = faces.get(pfx), bodies.get(pfx)
        if cap is None or F is None or B is None:
            continue
        C, _ = merged(cap, lambda g: True)
        side = F[np.abs(F[:, 0]) > 0.85 * np.abs(F[:, 0]).max()]
        neck = np.abs(B[B[:, 2] > B[:, 2].max() - 0.02][:, 0]).max()
        top = B[:, 2].max()
        zs = np.arange(top, top - 0.6, -0.005)
        width = np.array([np.abs(B[np.abs(B[:, 2] - z) < 0.0125][:, 0]).max(initial=0) for z in zs])
        arms = zs[width > 4 * neck]
        frames[pfx] = dict(
            chin=F[:, 2].min(), crown=C[:, 2].max(), yc=(C[:, 1].max() + C[:, 1].min()) / 2,
            xw=np.abs(F[:, 0]).max(), front=C[:, 1].max(), back=C[:, 1].min(), ear=np.median(side[:, 2]),
            shoulder=zs[width > 2.5 * neck].max(), armpit=arms.min())
    return frames


# ---------------------------------------------------------------- measures

def ray_hits(V, T, origins, d, maxd):
    a = V[T[:, 0]]
    e1, e2 = V[T[:, 1]] - a, V[T[:, 2]] - a
    p = np.cross(d, e2)
    det = (e1 * p).sum(1)
    ok = np.abs(det) > 1e-12
    inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
    out = np.full(len(origins), np.inf)
    for i, o in enumerate(origins):
        s = o - a
        u = (s * p).sum(1) * inv
        q = np.cross(s, e1)
        v = (q @ d) * inv
        t = (e2 * q).sum(1) * inv
        m = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6) & (t < maxd)
        if m.any():
            out[i] = t[m].min()
    return out


def ray_crossings(V, T, o, d, maxd):
    """Every surface a ray crosses, nearest first (distances)."""
    a = V[T[:, 0]]
    e1, e2 = V[T[:, 1]] - a, V[T[:, 2]] - a
    p = np.cross(d, e2)
    det = (e1 * p).sum(1)
    ok = np.abs(det) > 1e-12
    inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
    s = o - a
    u = (s * p).sum(1) * inv
    q = np.cross(s, e1)
    v = (q @ d) * inv
    t = (e2 * q).sum(1) * inv
    return np.sort(t[ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6) & (t < maxd)])


def low_bun(V, T, fr):
    """A bun at the nape (checked on renders: afhairlowbun, tfhairlowbun and the styles made on
    them). Rays from behind at the hair's lowest rows: they cross a closed mass standing out behind
    the skull (three surfaces or more, a hollow between), and that lowest band is narrow, where a
    flipped or permed bob flares wider than the head and a short cut tucks in toward the neck."""
    H = fr["crown"] - fr["chin"]
    rows = []
    for h in np.arange(0.0, (fr["ear"] - fr["chin"]) / H + 0.01, 0.04):
        for x in (-0.15, 0.0, 0.15):
            o = np.array([x * fr["xw"], fr["back"] - 2 * H, fr["chin"] + h * H])
            t = ray_crossings(V, T, o, np.array([0.0, 1.0, 0.0]), 2 * H + fr["yc"] - fr["back"])
            if len(t):
                y = o[1] + t
                gap = np.diff(y).max() / H if len(t) >= 3 else 0
                rows.append((h, len(t) >= 3 and gap >= 0.12 and (fr["back"] - y[0]) / H >= 0.03))
    if not rows:
        return False
    bottom = min(h for h, _ in rows)
    low = [ok for h, ok in rows if h <= bottom + 0.12]
    back = V[V[:, 1] < fr["yc"] - 0.2 * H]
    if bottom < 0.1 or not len(back):
        return False
    band = back[back[:, 2] < back[:, 2].min() + 0.12 * H]
    wide = (band[:, 0].max() - band[:, 0].min()) / fr["xw"]
    if np.mean(low) < 0.75 or wide > 1.4 or (fr["back"] - band[:, 1].min()) / H < 0.04:
        return None
    # Narrower than the head: a short tail hanging at the nape (tmhairponytail), not a bun.
    return "tail" if wide < 0.9 else "bun"


BARRETTE_STEP = 0.03


def clip_place(groups, fr):
    """Where a hair clip of its own group sits: at the back, on top or on a side."""
    pts = [P for g, l in groups.items() if re.search(r"clip|barret", g) for P, _ in l]
    if not pts:
        return None
    c = np.vstack(pts).mean(0)
    H = fr["crown"] - fr["chin"]
    if abs(c[0]) > 0.5 * fr["xw"]:
        return "CasHairClipSide"
    if c[1] < fr["yc"] - 0.1 * H:
        return "CasHairClipBack"
    return "CasHairClipTop"


def measure(groups, fr, hair=True):
    """Measures of the hair groups (hair=True) or of the headwear groups, in head heights from the chin."""
    keep = (lambda g: not is_headwear(g)) if hair else is_headwear
    V, T = merged(groups, keep)
    if V is None or len(T) == 0:
        return None
    H = fr["crown"] - fr["chin"]
    u = lambda z: (z - fr["chin"]) / H  # noqa: E731
    m = {"n": len(V)}

    def rays(direction, heights, xoffs, yoff=0.0):
        hit = []
        for h in heights:
            z = fr["chin"] + h * H
            O = np.array([[x * fr["xw"], fr["yc"] + yoff * H, z] for x in xoffs])
            hit.append(np.isfinite(ray_hits(V, T, O, np.array(direction, float), 2 * H)))
        return np.array(hit)

    m["low"] = u(np.percentile(V[:, 2], 0.5))
    front = V[V[:, 1] > fr["yc"] + 0.15 * H]
    backv = V[V[:, 1] < fr["yc"] - 0.1 * H]
    m["low_front"] = u(np.percentile(front[:, 2], 1)) if len(front) >= 8 else None
    m["low_back"] = u(np.percentile(backv[:, 2], 0.5)) if len(backv) >= 8 else None
    m["top"] = u(V[:, 2].max())
    m["width"] = np.abs(V[:, 0]).max() / fr["xw"]
    m["behind"] = (fr["back"] - V[:, 1].min()) / H
    m["ahead"] = (V[:, 1].max() - fr["front"]) / H
    m["fringe"] = rays([0, 1, 0], np.arange(0.6, 0.79, 0.04), [-0.4, -0.2, 0, 0.2, 0.4]).mean()
    ear_u = u(fr["ear"])
    band = np.arange(ear_u - 0.17, ear_u - 0.07, 0.03)   # the ear lobes
    left = rays([1, 0, 0], band, [0]).mean()
    right = rays([-1, 0, 0], band, [0]).mean()
    m["ears"] = min(left, right)
    # Hair far from the scalp: an ellipsoid around the bald cap, by region.
    c = np.array([0, fr["yc"], fr["ear"]])
    rad = np.array([fr["xw"], (fr["front"] - fr["back"]) / 2, fr["crown"] - fr["ear"]])
    q = (V - c) / rad
    r = np.linalg.norm(q, axis=1)
    # Far points (well outside the scalp, above the chin): where they are and how big they are.
    far = V[(r > 1.5) & (V[:, 2] > fr["chin"])]
    m["far_n"] = len(far)
    m["far_all"] = int((r > 1.5).sum())
    if len(far) >= 3:
        m["far_u"] = u(far[:, 2].mean())
        m["far_y"] = (far[:, 1].mean() - fr["yc"]) / H
        m["far_x"] = abs(far[:, 0].mean()) / fr["xw"]
        m["far_ext"] = (far.max(0) - far.min(0)).max() / H
        m["far_left"] = int((far[:, 0] > 0.6 * fr["xw"]).sum())
        m["far_right"] = int((far[:, 0] < -0.6 * fr["xw"]).sum())
        m["far_mid"] = int((np.abs(far[:, 0]) <= 0.6 * fr["xw"]).sum())
    else:
        m.update(far_u=0, far_y=0, far_x=0, far_ext=0, far_left=0, far_right=0, far_mid=0)
    top = V[V[:, 2] > fr["crown"] + 0.12 * H]
    m["top_len"] = (top[:, 1].max() - top[:, 1].min()) / H if len(top) >= 3 else 0
    m["top_wid"] = (top[:, 0].max() - top[:, 0].min()) / H if len(top) >= 3 else 0
    # Below the chin: how wide, and whether it splits into two at the sides.
    below = V[V[:, 2] < fr["chin"] - 0.05 * H]
    if len(below) >= 8:
        ax = np.abs(below[:, 0]) / fr["xw"]
        m["below_wid"] = np.percentile(ax, 95)
        m["below_centre"] = float((ax < 0.35).mean())
        m["below_sides"] = min(float((below[:, 0] > 0.5 * fr["xw"]).mean()), float((below[:, 0] < -0.5 * fr["xw"]).mean()))
        m["below_back"] = float((below[:, 1] < fr["yc"]).mean())
    else:
        m["below_wid"] = m["below_centre"] = m["below_sides"] = m["below_back"] = 0.0
    # Two buns on the sides (Poofs): a compact mass out from each side, all of it well above the
    # ears, while the top and the back stay close to the scalp.
    side = V[(r > 1.25) & (np.abs(V[:, 0]) > fr["xw"])]
    m["side_buns"] = False
    if min((side[:, 0] > 0).sum(), (side[:, 0] < 0).sum()) >= 30:
        q_dir = q / np.maximum(r[:, None], 1e-9)
        reach = lambda sel: np.percentile(r[sel], 95) if sel.sum() > 3 else 0  # noqa: E731
        m["side_buns"] = bool(
            u(side[:, 2].min()) >= ear_u + 0.15 and (side[:, 2].max() - side[:, 2].min()) / H <= 0.3
            and (side[:, 1].max() - side[:, 1].min()) / H <= 0.35
            and reach(q_dir[:, 2] > 0.8) <= 1.25 and reach(q_dir[:, 1] < -0.8) <= 1.25)
    m["low_bun"] = hair and low_bun(V, T, fr)
    # A step in the back's outline above the ears: hair gathered there (a clip, a half-up style).
    prof = []
    for h in np.arange(0.55, 0.91, 0.02):
        o = np.array([[0.0, fr["back"] - 2 * H, fr["chin"] + h * H]])
        t = ray_hits(V, T, o, np.array([0.0, 1.0, 0.0]), 2 * H + fr["yc"] - fr["back"])[0]
        prof.append((2 * H - t) / H if np.isfinite(t) else np.nan)
    prof = np.array(prof)
    m["back_step"] = float(np.nanmax(prof[:-2] - prof[2:])) if np.isfinite(prof[:-2] - prof[2:]).any() else 0.0
    # Each side's lowest hair (an asymmetric cut hangs lower on one side).
    sl, sr = V[V[:, 0] > 0.5 * fr["xw"]], V[V[:, 0] < -0.5 * fr["xw"]]
    m["side_low"] = (u(np.percentile(sl[:, 2], 1)) if len(sl) >= 8 else None,
                     u(np.percentile(sr[:, 2], 1)) if len(sr) >= 8 else None)
    # Hair beside the cheeks, in front of the ears: it frames the face.
    cheeks = np.arange(ear_u - 0.35, ear_u - 0.09, 0.05)
    m["frame"] = min(rays([1, 0, 0], cheeks, [0], 0.2).mean(), rays([-1, 0, 0], cheeks, [0], 0.2).mean())
    # Scalp-hugging: how far the hair stands off the scalp at most (above the ears).
    above = r[V[:, 2] > fr["ear"]]
    m["standoff"] = np.percentile(above, 98) if len(above) else 0
    return m


def length_class(low, fr):
    """0 short, 1 chin, 2 shoulders, 3 long, 4 very long."""
    H = fr["crown"] - fr["chin"]
    sh, ap = (fr["shoulder"] - fr["chin"]) / H, (fr["armpit"] - fr["chin"]) / H
    d = sh - ap
    if low > 0.15:
        return 0
    if low > sh + 0.05:
        return 1
    if low > ap + 0.3 * d:
        return 2
    if low > ap - 0.6 * d:
        return 3
    return 4


LENGTH_IDS = ["CasShort", "CasHairChinLength", "CasHairShoulderLength", "CasLong", "CasHairVeryLong"]


def hair_phrases(m, fr, name):
    """Phrase ids for a hair mesh's measures, most telling first; and a dict of the decisions."""
    if m is None:
        return [], {}
    dec = {}
    L = length_class(m["low"], fr)
    dec["length"] = L
    # A single narrow lock hanging behind: a ponytail (or one braid).
    tail = m["below_wid"] > 0 and m["below_wid"] < 0.65 and m["below_centre"] > 0.5 and m["below_back"] > 0.7
    # Far masses: a compact one in the middle (tied at the back or on top), one on each side.
    sides = min(m["far_left"], m["far_right"]) >= 3 and m["far_mid"] < 0.5 * (m["far_left"] + m["far_right"])         and m["width"] > 1.9
    vol = m["width"] > 1.55 and m["top"] > 1.25 and m["top_wid"] > 0.45
    strip = m["top"] > 1.2 and m["top_wid"] < 0.12 and m["top_len"] > 0.5
    knot = not vol and not sides and not strip and (L <= 1 or tail) and m["far_n"] >= 8         and m["far_mid"] >= 0.75 * m["far_n"] and m["far_y"] < -0.3 and m["far_u"] > 0.35 and m["far_ext"] < KNOT_EXT
    knot_high = knot and m["far_u"] > 0.85
    # Two locks hanging in front of the shoulders, nothing in the middle: bunches or braids.
    sides = sides or (L >= 3 and m["below_centre"] < 0.05 and m["below_back"] < 0.2 and m["below_wid"] > 0.6)
    high = not vol and not strip and not knot and m["top"] > 1.15 and m["top_wid"] > 0.2
    out = []
    lf = length_class(m["low_front"], fr) if m["low_front"] is not None else L
    lb = length_class(m["low_back"], fr) if m["low_back"] is not None else L
    if tail:
        out.append("CasPonytail")
        dec["tail"] = True
        if L >= 2:
            out.append(LENGTH_IDS[L])
    elif m.get("low_bun") == "tail" and L <= 1 and not knot:
        out.append("CasPonytail")
        dec["tail"] = dec["tied"] = True
    elif m.get("low_bun") == "bun" and L <= 1 and not knot:
        # Gathered into a bun at the nape: its length is the bun's, not a short cut's.
        out.append("CasHairLowBun")
        dec["tied"] = dec["lowbun"] = True
    elif lf == 0 and lb >= 2 and m["ears"] <= 0.0:
        out += ["CasHairShortFront", "CasHairLongerBack"]
        dec["mullet"] = True
    elif L == 0 and m["top"] < 1.03 and m["width"] < 1.0 and m["far_all"] < 3:
        out.append("CasHairCloseToHead")
        dec["close"] = True
    else:
        out.append(LENGTH_IDS[L])
    dec["length_said"] = not tail and not dec.get("close") and not dec.get("lowbun")
    if m["fringe"] >= 0.8:
        out.append("CasBangs")
        dec["fringe"] = True
    if knot and not tail:
        out.append("CasHairTiedHigh" if knot_high else "CasHairTiedBack")
        dec["tied"] = True
    if m.get("side_buns") and not sides and not tail:
        out.append("CasHairTwoSideBuns")
        dec["two"] = True
    elif sides:
        out.append("CasHairTwoBunches")
        dec["two"] = True
    if strip:
        out.append("CasHairLongStrip")
        dec["strip"] = True
    elif high:
        out.append("CasHairPiledHigh")
        dec["high"] = True
    if vol:
        out.append("CasHairVoluminous")
        dec["vol"] = True
    # The front: locks beside the cheeks frame the face. The back: a nape left bare under longer
    # front hair. The sides: one hanging clearly lower than the other.
    if m["frame"] >= 0.8 and not sides and not dec.get("two"):
        out.append("CasHairFramesFace")
        dec["frame"] = True
    if lb == 0 and lf >= 1 and not dec.get("tied") and not knot and not re.search(r"braid", name):
        out.append("CasHairNapeClear")
        dec["nape"] = True
    left, right = m["side_low"]
    if left is not None and right is not None and abs(left - right) >= 0.3 \
            and length_class(left, fr) != length_class(right, fr):
        out.append("CasHairAsymmetric")
        dec["asym"] = True
    if not knot and not tail and not sides and not strip and not dec.get("two") and not dec.get("lowbun"):
        if L == 0 and m["ears"] >= 0.75:
            out.append("CasHairOverEars")
            dec["ears"] = True
        elif L >= 1 and m["ears"] <= 0.0:
            out.append("CasHairEarsShowing")
            dec["earsfree"] = True
    # The hair's texture cannot be measured on the mesh (its strands are painted): the designer's
    # name says it.
    for rx, tid in TEXTURE_WORDS:
        if rx.search(name[2:]):
            out.append(tid)
            break
    return out, dec


TEXTURE_WORDS = ((re.compile(r"dread"), "CasHairDreads"), (re.compile(r"braid|cornrow"), "CasHairBraided"),
                 (re.compile(r"afro|fro$|frizz|shocked"), "CasHairFrizzy"),
                 (re.compile(r"curl|perm|ringlet"), "CasHairCurly"), (re.compile(r"wav"), "CasHairWavy"))


KNOT_EXT = 1.1


def headwear_phrases(m, fr):
    """A headwear's shape from its own groups: a wide brim all round, a peak at the front, tall."""
    if m is None:
        return []
    out = []
    if m["width"] >= 1.7 and m["behind"] >= 0.22 and m["ahead"] >= 0.22:
        out.append("CasHairWideBrim")
    elif m["ahead"] >= 0.22 and m["behind"] <= 0.12 and m["width"] < 1.4:
        out.append("CasHairPeakFront")
    if m["top"] >= 1.6:
        out.append("CasHairTall")
    return out


# ---------------------------------------------------------------- headwear words

COLOUR_IDS = {"CasBlack", "CasWhite", "CasGrey", "CasBrown", "CasBeige", "CasRed", "CasPink", "CasOrange",
              "CasYellow", "CasGreen", "CasAqua", "CasBlue", "CasNavy", "CasPurple", "CasGold", "CasSilver",
              "CasDark", "CasLight"}
# Words of a headwear's material worth saying (the vocabulary's ids, then this script's own).
DETAIL_IDS = {"CasStriped", "CasFloral", "CasPlaid", "CasCamo", "CasLogo", "CasPattern", "CasLeather", "CasTweed",
              "CasStraw"}
DETAILS = (("ribbon", "CasHairRibbon"), ("feather", "CasHairFeather"), ("pompom", "CasHairPompom"),
           ("flower", "CasHairFlowers"))


def vocabulary():
    """cas_words.tsv as {key: Str id}, whole-piece keys apart (as the mod's NameWords cuts names)."""
    words, pieces = {}, {}
    for line in open(os.path.join(HERE, "cas_words.tsv"), encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        ident, _, keys = line.split("\t")
        for k in keys.split():
            (pieces if k.startswith("=") else words)[k.lstrip("=")] = "Cas" + ident
    return words, pieces


def segment(piece, words):
    """The vocabulary's words covering most letters of piece, then the fewest (nav/cas_words.cpp's Segment)."""
    best = [None] * (len(piece) + 1)
    best[0] = (0, 0, [])
    for i in range(len(piece)):
        if best[i] is None:
            continue
        unc, cnt, ids = best[i]
        cand = (unc + 1, cnt, ids)
        if best[i + 1] is None or cand[:2] < best[i + 1][:2]:
            best[i + 1] = cand
        for j in range(i + 2, len(piece) + 1):
            w = words.get(piece[i:j])
            if w:
                cand = (unc, cnt + 1, ids + [w])
                if best[j] is None or cand[:2] < best[j][:2]:
                    best[j] = cand
    return best[len(piece)][2]


def hue_colours(img):
    """A texture's dominant saturated colour (at least 30 % of its opaque pixels), else nothing: the
    textures carry shading, so whites, greys and blacks cannot be told apart from their pixels."""
    if img is None:
        return []
    import colorsys
    px = img.reshape(-1, 4)
    px = px[px[:, 3] > 128][:, :3] / 255
    if len(px) < 50:
        return []
    px = px[:: max(1, len(px) // 4000)]
    hsv = np.array([colorsys.rgb_to_hsv(*p) for p in px])
    h, sat, v = hsv[:, 0], hsv[:, 1], hsv[:, 2]
    bins = [("CasRed", (h < 0.04) | (h >= 0.94)), ("CasOrange", (h >= 0.04) & (h < 0.11)),
            ("CasYellow", (h >= 0.11) & (h < 0.18)), ("CasGreen", (h >= 0.18) & (h < 0.45)),
            ("CasAqua", (h >= 0.45) & (h < 0.53)), ("CasBlue", (h >= 0.53) & (h < 0.72)),
            ("CasPurple", (h >= 0.72) & (h < 0.83)), ("CasPink", (h >= 0.83) & (h < 0.94))]
    vivid = (sat > 0.4) & (v > 0.3)
    out = []
    for cid, m in bins:
        share = (vivid & m).mean()
        if share >= 0.3:
            if cid == "CasOrange" and np.median(v[vivid & m]) < 0.5:
                cid = "CasBrown"
            out.append((share, cid))
    return [cid for _, cid in sorted(out, reverse=True)]


def lab(rgb):
    """sRGB (0..255) rows to CIE Lab."""
    c = rgb / 255.0
    c = np.where(c > 0.04045, ((c + 0.055) / 1.055) ** 2.4, c / 12.92)
    M = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]])
    xyz = c @ M.T / np.array([0.9505, 1.0, 1.089])
    f = np.where(xyz > 0.008856, np.cbrt(xyz), 7.787 * xyz + 16 / 116)
    return np.stack([116 * f[:, 1] - 16, 500 * (f[:, 0] - f[:, 1]), 200 * (f[:, 1] - f[:, 2])], 1)


def tone_split(img):
    """How far apart the two main hues of a hair texture are, and the smaller one's share. The
    hue is taken relative to lightness (a, b over L), so the painted shading of one colour stays
    one colour; very dark pixels carry no hue and are left out."""
    if img is None:
        return None
    px = img.reshape(-1, 4)
    px = px[px[:, 3] > 128][:, :3]
    if len(px) < 200:
        return None
    P = lab(px[:: max(1, len(px) // 6000)].astype(float))
    keep = P[:, 0] > 12
    v = P[keep, 1:] / (P[keep, 0:1] + 20) * 50
    if len(v) < 100:
        return None
    med = np.median(v, 0)
    c1, c2 = med, v[np.argmax(np.linalg.norm(v - med, axis=1))]
    cut = np.zeros(len(v), bool)
    for _ in range(20):
        cut = np.linalg.norm(v - c1, axis=1) > np.linalg.norm(v - c2, axis=1)
        if cut.all() or (~cut).all():
            break
        c1, c2 = v[~cut].mean(0), v[cut].mean(0)
    return float(np.linalg.norm(c1 - c2)), float(min(cut.mean(), 1 - cut.mean()))


NATURAL_TONES = {"black", "brown", "blond", "blonde", "red", "auburn", "grey", "gray", "white"}
# Several hair colours: a texture's two hues are this much further apart than in any natural-tone
# texture of the same mesh (whose painting is the same), and the second one is not a speck.
SEVERAL_TONES_SEP, SEVERAL_TONES_SHARE = 15, 0.15


def several_tones(game, sets, mesh_of):
    """The sets whose hair texture shows several colours (streaks, tips, two tones), by comparing
    each non-natural texture with the same mesh's natural ones."""
    by_mesh = collections.defaultdict(lambda: ([], []))
    for k, c in sets.items():
        n = mesh_of.get(k)
        subs = c["_subsets"]
        sub = next((s for s in subs if s.lower().endswith("hair")), None) or \
            next((s for s in subs if not is_headwear(part_name(s, n or ""))), None)
        if not n or not sub:
            continue
        tex = game.txmt(subs[sub])[1]
        if not tex:
            continue
        words = c.get("name", "").lower().strip().split("_")
        last = words[-2] if words[-1] == "clone" and len(words) > 1 else words[-1]
        by_mesh[n][0 if last in NATURAL_TONES else 1].append((k, tex))
    cache, out = {}, set()

    def split(tex):
        if tex not in cache:
            cache[tex] = tone_split(game.texture(tex))
        return cache[tex]
    for n, (natural, other) in by_mesh.items():
        if not natural or not other:
            continue
        base = [split(t) for _, t in natural]
        base = max((s for s, sh in filter(None, base) if sh >= 0.1), default=0)
        naturals = {t for _, t in natural}
        for k, tex in other:
            m = split(tex) if tex not in naturals else None
            if m and m[0] - base >= SEVERAL_TONES_SEP and m[1] >= SEVERAL_TONES_SHARE:
                out.add(k)
    return out


HAIR_TONE_WORDS = {1: ("black",), 2: ("brown",), 3: ("blond", "blonde"), 4: ("red", "auburn"),
                   5: ("grey", "gray", "white"), 6: ()}


def part_name(group, mesh):
    """A group or subset's own part of its name: "afhairbandana_in_bandana" -> "in_bandana"."""
    g, mesh = group.lower(), mesh.lower()
    if mesh and g.startswith(mesh):
        g = g[len(mesh):].lstrip("_")
    return g


def is_headwear(part):
    return bool(HEADWEAR_GROUP.search(part)) and not part.startswith("hair")


# ---------------------------------------------------------------- names (calibration only)

TOKENS = {
    "long": re.compile(r"long|halo|vampire|fuzzylong"),
    "short": re.compile(r"short|crop|crew|buzz|pixie|caesar|gibs|spike|pompo|fauxhawk|combover|bald"),
    "bangs": re.compile(r"bang|fringe|ricebowl|bowl"),
    "pony": re.compile(r"pony"),
    "bun": re.compile(r"bun|updo|knot"),
    "pig": re.compile(r"pigtail|poofs|braids"),
    "lowbun": re.compile(r"lowbun"),
    "mohawk": re.compile(r"mohawk"),
    # Curlsup is an updo of curls, fuzzy a texture: neither is a voluminous shape.
    "volume": re.compile(r"shocked|afro|fro\b|frizz"),
}


def main(argv):
    report = argv[:1] == ["--report"]
    game = Game()
    sets = load_sets()
    words, pieces = vocabulary()
    mesh_of = {}
    for k, c in sets.items():
        if c["_shpe"]:
            n = game.mesh_name(c["_shpe"])
            if n:
                mesh_of[k] = n.lower()
    groups = {}
    for n in sorted(set(mesh_of.values())):
        d = game.gmdc_named(n)
        if d:
            groups[n] = {part_name(g, n): v for g, v in parse_gmdc_groups(d).items()}
    frames = head_frames(game, groups)
    phrases, decisions, hat_shape, clip = {}, {}, {}, {}
    for n, G in groups.items():
        fr = frames.get(AGE_FRAME.get(n[:2]))
        if not fr:
            continue
        hat_shape[n] = headwear_phrases(measure(G, fr, hair=False), fr)
        style = n[2:].replace("hair", "", 1)
        m = measure(G, fr)
        if m is None or COSTUME.search(style):
            continue
        separate = any(is_headwear(g) for g in G)
        clip[n] = clip_place(G, fr)
        if not clip[n] and re.search(r"barrett", style) and not COVERING.search(style) \
                and m["back_step"] >= BARRETTE_STEP:
            # A clip made in one piece with the hair (no group of its own): the name says it and the
            # back's outline shows the step where the hair is gathered (checked on the renders).
            clip[n] = "CasHairClipBack"
            if not separate:
                phrases[n], decisions[n] = hair_phrases(m, fr, n)
                continue
        if COVERING.search(style) or ACCESSORY.search(style) and not separate:
            # Under a hat (or an accessory not apart from the hair): only the hair hanging below the
            # chin, a ponytail or the length, and only where nothing but hair hangs there (no
            # hood, flaps or scarf) and, for a hat in one piece with the hair, the hair hangs behind.
            if not HANGING_HEADWEAR.search(style):
                L = length_class(m["low"], fr)
                tail = 0 < m["below_wid"] < 0.65 and m["below_centre"] > 0.5 and m["below_back"] > 0.7
                if tail:
                    phrases[n] = ["CasPonytail"] + ([LENGTH_IDS[L]] if L >= 2 else [])
                elif L >= 2 and (separate or m["below_back"] >= 0.5):
                    phrases[n] = [LENGTH_IDS[L]]
            continue
        phrases[n], decisions[n] = hair_phrases(m, fr, n)
        if report:
            print("%-28s %s" % (n[:28], " ".join(p.replace("CasHair", "").replace("Cas", "") for p in phrases[n])))

    # The headwear sold with the hair: its shape, then its colours and details. A set's name is the
    # mesh, the headwear's material, then the hair's colour ("afhairhatclassicstrawup_blackribbon_red").
    tex_cache, txmt_cache = {}, {}

    def material(key):
        if key not in txmt_cache:
            txmt_cache[key] = game.txmt(key)
        return txmt_cache[key]

    multi = several_tones(game, sets, mesh_of)
    rows = []
    for k in sorted(sets):
        c = sets[k]
        n = mesh_of.get(k, "")
        ids = list(phrases.get(n, []))[:7]
        if k in multi:
            ids.append("CasHairSeveralTones")
        hw = []
        subs = {part_name(s, n): key for s, key in c["_subsets"].items()}
        hat_sub = [s for s in subs if is_headwear(s)]
        style = n[2:].replace("hair", "", 1)
        if clip.get(n) and not COVERING.search(style):
            hw.append(clip[n])
        if (hat_sub or COVERING.search(style)) and not COSTUME.search(style):
            hw += hat_shape.get(n, [])
            name = c.get("name", "").lower()
            if name.startswith("casie_"):
                name = name[6:]
            parts = name.split("_")
            # The first piece past the mesh's name ("afhairdreadsbandmaroon": "maroon"), then the rest.
            head = parts[0][len(n):] if parts[0].startswith(n) else ""
            parts = [x for x in parts[1:] if x and not re.fullmatch(r"ep\d+|\d+|clone", x)]
            # The hair's own colour word goes (where it is: "amhairhatbellhop_blond_grayhat"), else the last.
            tone = int(str(c.get("hairtone", "0")).split("-")[0] or "0", 16)
            mine = [j for j, x in enumerate(parts) if x in HAIR_TONE_WORDS.get(tone, ())]
            if mine:
                del parts[mine[-1]]
            elif parts:
                del parts[-1]
            materials, texs = [], []
            for s in hat_sub:
                mname, tex = material(subs[s])
                materials.append(part_name(mname or "", n))
                texs.append(tex)

            def cut(texts):
                found = []
                for t in texts:
                    for piece in re.split(r"[_\-\s]+", t):
                        if piece in pieces:
                            found.append(pieces[piece])
                        elif piece:
                            found += segment(piece, words)
                        found += [i for w, i in DETAILS if w in piece]
                return found

            # The set's name first (its words are the designer's), then the materials' names, then the
            # texture's dominant saturated colour.
            found = cut([head] + parts)
            cols = [i for i in found if i in COLOUR_IDS]
            if not cols:
                more = cut(materials)
                found += more
                cols = [i for i in more if i in COLOUR_IDS]
            if not cols:
                for tex in texs:
                    if tex and tex not in tex_cache:
                        tex_cache[tex] = hue_colours(game.texture(tex))
                    cols += tex_cache.get(tex, []) if tex else []
            for i in cols + [i for i in found if i in DETAIL_IDS or i.startswith("CasHair")]:
                if i not in hw:
                    hw.append(i)
        if not ids and not hw:
            continue
        rows.append((k[0], k[1], c.get("name", ""), hw[:5], ids[:8]))

    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("# Create a Sim's hair styles (skin sets 0xEBCF3E27, outfit 1): group, instance, the headwear's\n"
                "# phrase ids (shape, colours, details), the hair's phrase ids (Str::<id>), the set's name.\n"
                "# Written by tools/cas_hair.py. Lines \"#= Id English\" are this script's own phrases.\n")
        for i, e in ENGLISH.items():
            f.write("#= %s\t%s\n" % (i, e))
        f.write("# Group\tInstance\tHeadwear\tHair\tName\n")
        for g, i, name, hw, ids in rows:
            f.write("%08x\t%08x\t%s\t%s\t%s\n" % (g, i, " ".join(hw) or "-", " ".join(ids) or "-", name))

    total = len(sets)
    with_shape = sum(1 for r in rows if r[4])
    print("%d hair sets, %d with a hair shape phrase, %d with headwear words; %d of %d meshes described"
          % (total, with_shape, sum(1 for r in rows if r[3]), len(phrases), len(groups)))
    if report:
        agreement(sets, mesh_of, decisions)
        streak = re.compile(r"streak|stripe|frost|tipped|blend|rainbow|flame|highlight|onblack")
        said = sorted(sets[k].get("name", "") for k in multi)
        print("several shades: %d sets, %d with a two-colour word in the name: %s"
              % (len(said), sum(bool(streak.search(s.lower())) for s in said), " ".join(said)))
    return 0


def agreement(sets, mesh_of, decisions):
    """Each name token against the decision that should go with it, per mesh."""
    names = collections.defaultdict(set)
    for k, c in sets.items():
        n = mesh_of.get(k, "").lower()
        if n in decisions:
            names[n].add(n[2:])
    checks = {
        "long": lambda d: d.get("length", 0) >= 3 or d.get("mullet"),
        "short": lambda d: d.get("length", 9) == 0 or d.get("close"),
        "bangs": lambda d: d.get("fringe"),
        "pony": lambda d: d.get("tied") or d.get("length", 0) >= 2,
        "bun": lambda d: d.get("tied") or d.get("high"),
        "pig": lambda d: d.get("two"),
        "lowbun": lambda d: d.get("lowbun"),
        "mohawk": lambda d: d.get("strip") or d.get("high"),
        "volume": lambda d: d.get("vol"),
    }
    for tok, rx in TOKENS.items():
        have = [n for n in decisions if rx.search(n[2:])]
        ok = [n for n in have if checks[tok](decisions[n])]
        print("%-7s %d/%d agree; disagree: %s" % (tok, len(ok), len(have), " ".join(sorted(set(have) - set(ok)))))
    # The other way: a decision said where no name supports it (for review by ear).
    for key, label in (("fringe", "bangs"), ("tied", "pony|bun"), ("two", "pig"), ("lowbun", "lowbun"), ("vol", "volume"), ("high", "bun|mohawk")):
        rxs = [TOKENS[t] for t in label.split("|")]
        extra = [n for n, d in decisions.items() if d.get(key) and not any(rx.search(n[2:]) for rx in rxs)]
        print("said %-6s without the name's word: %s" % (key, " ".join(sorted(extra))))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
