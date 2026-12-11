"""Describe Create a Sim's face archetypes, region by region, from the game's face meshes.

  python tools/cas_archetypes.py             write tools/cas_archetypes.tsv (each archetype in sentence
                                             tokens, tools/cas_face_words.py)
  python tools/cas_archetypes.py --show KEY  print the fitted modifier scores of one archetype
  python tools/cas_archetypes.py --sentences print every archetype's sentences in English

Static analysis of the installed game only (reads the packages, never writes them).

Files (verified on the Legacy Collection, 2026-12-02):
- Archetype property sets 0x8C93E35C and face modifier property sets 0x0C93E3DE live in
  TSData/Res/Catalog/Skins/Skins.package of each pack (binary CPF, see STRUCTS.md); a later pack
  replaces an earlier one's set with the same key. Each has a 3IDR (0xAC506764, same group and
  instance): 0xDEADBEEF, u32 version (2: 16-byte refs type, group, instance, instance_hi; 1: 12-byte
  refs), u32 count. The first ref is a SHPE (0xFC6EB1F7).
- The SHPEs and their geometry are in Base/TSData/Res/Sims3D/CASFace.package (EP4's lycans and EP6's
  bigfoot: TSData/Res/3D/Sims05.package, geometry in Sims03.package). A SHPE names its GMND
  ("afArchCaus_tslocator_gmnd"); the GMDC (0xAC4F8687) has the same name with "_gmdc".
- GMDC (RCOL 0xFFFF0001, links, blocks, "cGeometryDataContainer", block id, version 4, cSGResource
  and the name): u32 element count, each element u32 vertex count, u32 identity, u32 repetition,
  u32 block format, u32 set format, u32 byte length, the data, u32 item count, u16 items; then
  u32 link count, each link u32 n + n u16 element indices, u32 vertex count, u32 active count,
  three alias lists (each u32 m + m u16; all empty in the face meshes). A link's elements make
  one vertex list; the mesh is the links' lists in order. Identities used: 0x5B830781 positions (3 floats), 0xBB8307AB UVs
  (2 floats, repetition 0). EP4's lycan and EP6's bigfoot meshes (463 vertices) link positions and
  normals only, with a different vertex layout: they cannot be matched and are left out.
  Axes: x left-right, y front (+y forward, the nose tip is the largest y), z up (adult face
  1.6..1.85).
- The deformable face is a 464-vertex skin; adult archetypes add 57 teeth vertices (521) in an order
  that varies between meshes, so vertices are matched by UV (40 UV pairs are shared by two
  vertices: those are told apart by position).
- Modifier meshes ("uuModNoseNarrWide", one per modifier, unisex, adult scale) are the whole face at
  one end of the slider: the per-vertex median of all of them is the unmodified face, and each
  modifier minus that median moves only its region (checked: nose ones only the nose, etc.). The
  stored end is the first word of the CamelCase name (NoseNarrWide moves the nose sides inward,
  EyesInOut the eyes toward the middle, FaceShortLong lifts the lower face, ...); the words in
  PHRASES below were each checked against the direction the delta moves the vertices (in, out,
  up, forward, spread), not taken from the names alone; NoseConcaveConvex (tip back and down) is
  the least certain.

Method: for each age/gender set (mesh prefix af am ef em tf tm cu pu bu), take the per-vertex median
of the set's archetypes as the reference; fit each archetype's difference from it as a ridge least
squares combination of the modifier deltas (the fit explains about 70-85 % of the variance); turn
each coefficient into a robust z-score within the set (median, 1.4826 * MAD). A region gets the
phrase of a modifier only if |z| >= 1.5, the archetype is in the set's top or bottom 25 % for it,
and the coefficient differs from the median by at least 0.15 of the modifier's full range; at most
3 phrases per region, strongest first, no two of a set in EXCLUSIVE, "average" when none. The "face" region (the full-face grid)
takes the 3 strongest phrases of all regions. Sets with fewer than 8 members (babies) use their
"base" archetype as the reference and the pooled MAD of the other sets.
"""

import glob
import os
import re
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dbpf  # noqa: E402

GAME = next((g for g in (os.environ.get("SIMS2_GAME", ""),
                          r"C:\Program Files (x86)\Steam\steamapps\common\The Sims 2 Legacy Collection",
                          r"S:\steam\steamapps\common\The Sims 2 Legacy Collection") if g and os.path.isdir(g)), "")
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "cas_archetypes.tsv")
OUT_PHRASES = os.path.join(HERE, "cas_archetype_phrases.tsv")

T_ARCH, T_MOD, T_3IDR, T_SHPE, T_GMDC = 0x8C93E35C, 0x0C93E3DE, 0xAC506764, 0xFC6EB1F7, 0xAC4F8687
ID_POS, ID_UV = 0x5B830781, 0xBB8307AB
SKIN = 464

# Modifier -> (phrase when the coefficient is positive, i.e. toward the stored mesh; phrase when
# negative; regions). Modifiers not listed still take part in the fit.
PHRASES = {
    "FaceShortLong": ("ShortFace", "LongFace", "face"),
    "FaceUNarrWide": ("NarrowFace", "WideFace", "face"),
    "FaceLNarrWide": ("NarrowFace", "WideFace", "face jaw"),
    "Fat": ("FullFace", "GauntFace", "face"),
    "ChkbonesUpDown": ("HighCheekbones", "LowCheekbones", "face eyes"),
    "ChkbonesWeakStrong": ("FlatCheekbones", "StrongCheekbones", "face eyes"),
    "ChkbonesFwdBack": ("StrongCheekbones", "FlatCheekbones", "face eyes"),
    "CheeksThinFat": ("HollowCheeks", "FullCheeks", "face mouth"),
    "BrowUpDown": ("HighBrows", "LowBrows", "brow"),
    "BrowBackFwd": ("FlatBrow", "HeavyBrow", "brow"),
    "BrowArchStraight": ("ArchedBrows", "StraightBrows", "brow"),
    "ForeheadInOut": ("SlopingForehead", "ProminentForehead", "brow"),
    "EyesInOut": ("CloseSetEyes", "WideSetEyes", "eyes"),
    "EyesBackFwd": ("DeepSetEyes", "ProminentEyes", "eyes"),
    "EyesSmallBig": ("SmallEyes", "LargeEyes", "eyes"),
    "EyesSquintWide": ("SquintingEyes", "WideOpenEyes", "eyes"),
    "EyesRollOutIn": ("DownturnedEyes", "UpturnedEyes", "eyes"),
    "NoseNarrWide": ("NarrowNose", "WideNose", "nose"),
    "NoseNostrilsNarrWide": ("NarrowNose", "WideNose", "nose"),
    "NoseLongShort": ("LongNose", "ShortNose", "nose"),
    "NoseSmallBig": ("SmallNose", "BigNose", "nose"),
    "NoseBackFwd": ("FlatNose", "ProminentNose", "nose"),
    "NoseTipUpDown": ("UpturnedNose", "DroopingNose", "nose"),
    "NoseConcaveConvex": ("ConcaveNose", "ConvexNose", "nose"),
    "MouthWidth": ("NarrowMouth", "WideMouth", "mouth"),
    "LipZscale": ("ThinLips", "FullLips", "mouth"),
    "MouthLipThickThinU": ("FullLips", "ThinLips", "mouth"),
    "MouthLipThickThinL": ("FullLips", "ThinLips", "mouth"),
    "MouthInOut": ("RecessedMouth", "ProtrudingMouth", "mouth"),
    "MouthCornersDownUp": ("DownturnedMouth", "UpturnedMouth", "mouth"),
    "JawNarrWide": ("NarrowJaw", "WideJaw", "jaw"),
    "JawSquareAngle": ("SquareJaw", "RoundedJaw", "jaw"),
    "ChinTaperFlare": ("TaperedChin", "BroadChin", "jaw"),
    "ChinPointFlat": ("PointedChin", "FlatChin", "jaw"),
    "ChinBackFwd": ("RecedingChin", "JuttingChin", "jaw"),
    "ChinUpDown": ("ShortChin", "LongChin", "jaw"),
}

ENGLISH = {
    "Average": "average",
    "ShortFace": "short face", "LongFace": "long face",
    "NarrowFace": "narrow face", "WideFace": "wide face",
    "FullFace": "full face", "GauntFace": "gaunt face",
    "HighCheekbones": "high cheekbones", "LowCheekbones": "low cheekbones",
    "StrongCheekbones": "prominent cheekbones", "FlatCheekbones": "flat cheekbones",
    "HollowCheeks": "hollow cheeks", "FullCheeks": "full cheeks",
    "HighBrows": "high brows", "LowBrows": "low brows",
    "FlatBrow": "flat brow ridge", "HeavyBrow": "heavy brow ridge",
    "ArchedBrows": "arched brows", "StraightBrows": "straight brows",
    "SlopingForehead": "sloping forehead", "ProminentForehead": "prominent forehead",
    "CloseSetEyes": "close-set eyes", "WideSetEyes": "wide-set eyes",
    "DeepSetEyes": "deep-set eyes", "ProminentEyes": "prominent eyes",
    "SmallEyes": "small eyes", "LargeEyes": "large eyes",
    "SquintingEyes": "narrow eye opening", "WideOpenEyes": "wide-open eyes",
    "DownturnedEyes": "downturned eyes", "UpturnedEyes": "upturned eyes",
    "NarrowNose": "narrow nose", "WideNose": "wide nose",
    "LongNose": "long nose", "ShortNose": "short nose",
    "SmallNose": "small nose", "BigNose": "big nose",
    "FlatNose": "flat nose", "ProminentNose": "prominent nose",
    "UpturnedNose": "upturned nose tip", "DroopingNose": "drooping nose tip",
    "ConcaveNose": "concave nose bridge", "ConvexNose": "convex nose bridge",
    "NarrowMouth": "narrow mouth", "WideMouth": "wide mouth",
    "ThinLips": "thin lips", "FullLips": "full lips",
    "RecessedMouth": "recessed mouth", "ProtrudingMouth": "protruding mouth",
    "DownturnedMouth": "downturned mouth corners", "UpturnedMouth": "upturned mouth corners",
    "NarrowJaw": "narrow jaw", "WideJaw": "wide jaw",
    "SquareJaw": "square jaw", "RoundedJaw": "rounded jaw",
    "TaperedChin": "tapered chin", "BroadChin": "broad chin",
    "PointedChin": "pointed chin", "FlatChin": "flat chin",
    "RecedingChin": "receding chin", "JuttingChin": "jutting chin",
    "ShortChin": "short chin", "LongChin": "long chin",
}

REGIONS = ("face", "brow", "eyes", "nose", "mouth", "jaw")
# Phrases that would read as a contradiction side by side: only the strongest of a set is said.
EXCLUSIVE = [{"TaperedChin", "BroadChin", "PointedChin", "FlatChin"},
             {"SmallNose", "BigNose", "ProminentNose", "FlatNose"}]
MIN_Z, MIN_DELTA, TAIL, MAX_PHRASES = 1.5, 0.15, 0.25, 3


# ---------------------------------------------------------------- reading the game files

def parse_cpf(d):
    if d.lstrip()[:5] == b"<?xml":
        out = {}
        for k, v in re.findall(rb'<Any\w+ key="([^"]+)"[^>]*>([^<]*)</', d):
            v = v.decode("utf-8", "replace")
            out[k.decode()] = int(v, 0) if re.fullmatch(r"0x[0-9a-fA-F]+|\d+", v) else v
        return out
    if d[:4] != b"\xe0\x50\xe7\xcb":
        return None
    p = 6
    n, = struct.unpack_from("<I", d, p); p += 4
    out = {}
    for _ in range(n):
        t, ln = struct.unpack_from("<II", d, p); p += 8
        name = d[p:p + ln].decode("latin1"); p += ln
        if t == 0x0B8BEA18:
            ln, = struct.unpack_from("<I", d, p); p += 4
            v = d[p:p + ln].decode("utf-8", "replace"); p += ln
        elif t == 0xCBA908E1:
            v = d[p]; p += 1
        elif t == 0xABC78708:
            v, = struct.unpack_from("<f", d, p); p += 4
        else:
            v, = struct.unpack_from("<I", d, p); p += 4
        out[name] = v
    return out


def parse_3idr(d):
    ver, n = struct.unpack_from("<II", d, 4)
    if ver == 2:
        return [struct.unpack_from("<4I", d, 12 + 16 * i) for i in range(n)]
    return [struct.unpack_from("<3I", d, 12 + 12 * i) + (0,) for i in range(n)]


def parse_gmdc(d):
    """(name, positions Nx3, uvs Nx2) of a GMDC resource."""
    p = 4
    links, = struct.unpack_from("<I", d, p); p += 4 + 16 * links
    blocks, = struct.unpack_from("<I", d, p); p += 4 + 4 * blocks
    p += 1 + d[p]                      # "cGeometryDataContainer"
    p += 8                             # block id, version
    p += 1 + d[p]; p += 8              # "cSGResource", id, version
    name = d[p + 1:p + 1 + d[p]].decode("latin1"); p += 1 + d[p]
    count, = struct.unpack_from("<I", d, p); p += 4
    elements = []
    for _ in range(count):
        num, ident, rep, _bf, _sf, blen = struct.unpack_from("<6I", d, p); p += 24
        elements.append((num, ident, rep, d[p:p + blen])); p += blen
        items, = struct.unpack_from("<I", d, p); p += 4 + 2 * items
    # Links: which elements make one vertex list (a lycan's leftover UV element is in none).
    nlinks, = struct.unpack_from("<I", d, p); p += 4
    pos, uv = [], []
    for _ in range(nlinks):
        n, = struct.unpack_from("<I", d, p); p += 4
        used = struct.unpack_from("<%dH" % n, d, p); p += 2 * n
        _ref, active = struct.unpack_from("<2I", d, p); p += 8
        for _ in range(3):                 # three alias lists (all empty in the face meshes)
            n, = struct.unpack_from("<I", d, p); p += 4 + 2 * n
            if n:
                return name, None, None    # indexed through aliases: not handled
        lp = [e for e in (elements[k] for k in used) if e[1] == ID_POS and e[3]]
        lu = [e for e in (elements[k] for k in used) if e[1] == ID_UV and e[2] == 0 and e[3]]
        if not lp:
            continue
        if not lu or lu[0][0] != lp[0][0]:
            return name, None, None       # no UVs: no way to match the vertices
        pos.append(np.frombuffer(lp[0][3], "<f4").reshape(lp[0][0], 3))
        uv.append(np.frombuffer(lu[0][3], "<f4").reshape(lu[0][0], 2))
    if not pos:
        return name, None, None
    return name, np.vstack(pos).astype(float), np.vstack(uv).astype(float)


def packs():
    return [p for p in sorted(os.listdir(GAME))
            if os.path.isfile(os.path.join(GAME, p, "TSData", "Res", "Catalog", "Skins", "Skins.package"))]


def index_entries(path):
    """The index only (type, group, instance, instance_hi), without reading the whole file."""
    with open(path, "rb") as fh:
        h = fh.read(0x60)
        if h[:4] != b"DBPF":
            return []
        count, off, size = struct.unpack_from("<III", h, 0x24)
        minor, = struct.unpack_from("<I", h, 0x3C)
        fh.seek(off)
        idx = fh.read(size)
    esz = 24 if minor == 2 else 20
    out = []
    for k in range(count):
        if esz == 24:
            out.append(struct.unpack_from("<4I", idx, k * esz))
        else:
            out.append(struct.unpack_from("<3I", idx, k * esz) + (0,))
    return out


def load_catalog():
    """Human archetype and modifier property sets, each with its SHPE key."""
    sets, refs = {}, {}
    for pack in packs():
        pk = dbpf.Package(os.path.join(GAME, pack, "TSData", "Res", "Catalog", "Skins", "Skins.package"))
        for e in pk.entries:
            if e[0] in (T_ARCH, T_MOD):
                c = parse_cpf(pk.read(e))
                if c and c.get("species") == 1:
                    c["_pack"] = pack
                    sets[(e[0], e[1], e[2])] = c
            elif e[0] == T_3IDR:
                refs[(e[1], e[2])] = parse_3idr(pk.read(e))
    for (t, g, i), c in sets.items():
        shpe = [r for r in refs.get((g, i), []) if r[0] == T_SHPE]
        c["_shpe"] = shpe[0][1:] if shpe else None
    return sets


class Meshes:
    """SHPE key -> GMDC name -> (positions, uvs), searching the packs' Sims3D and 3D packages."""

    def __init__(self):
        self.files = []
        for pack in packs():
            for sub in ("Sims3D", "3D"):
                self.files += glob.glob(os.path.join(GAME, pack, "TSData", "Res", sub, "*.package"))
        self.shpe_at = {}
        for f in self.files:
            for t, g, i, hi in index_entries(f):
                if t == T_SHPE:
                    self.shpe_at[(g, i, hi)] = f
        self.pk = {}
        self.gmdc = {}
        self.scanned = set()

    def package(self, f):
        if f not in self.pk:
            self.pk[f] = dbpf.Package(f)
        return self.pk[f]

    def scan(self, f):
        if f in self.scanned:
            return
        self.scanned.add(f)
        pk = self.package(f)
        for e in pk.of_type(T_GMDC):
            d = pk.read(e)
            m = re.search(rb"([A-Za-z0-9_]+_tslocator_gmdc)", d[:400])
            if m:
                self.gmdc.setdefault(m.group(1).decode(), (pk, e))

    def name_of(self, shpe):
        f = self.shpe_at.get(tuple(shpe))
        if not f:
            return None
        pk = self.package(f)
        for e in pk.of_type(T_SHPE):
            if (e[1], e[2], e[3]) == tuple(shpe):
                m = re.search(rb"([A-Za-z0-9_]+)_tslocator_gmnd", pk.read(e))
                return (m.group(1).decode() + "_tslocator_gmdc", f) if m else None
        return None

    def mesh(self, shpe):
        r = self.name_of(shpe)
        if not r:
            return None, None, None
        name, f = r
        if name not in self.gmdc:
            self.scan(f)
        if name not in self.gmdc:   # geometry in another package of the same folder
            for g in sorted(glob.glob(os.path.join(os.path.dirname(f), "*.package"))):
                self.scan(g)
                if name in self.gmdc:
                    break
        if name not in self.gmdc:
            return name, None, None
        pk, e = self.gmdc[name]
        _, P, U = parse_gmdc(pk.read(e))
        return name, P, U


# ---------------------------------------------------------------- geometry

def matcher(U0, P0):
    """A function giving, for a mesh, the index of each canonical skin vertex (or None)."""
    import itertools

    def match(P, U):
        d = np.linalg.norm(U[None, :, :] - U0[:, None, :], axis=2)
        cand = [np.nonzero(d[i] < 1e-4)[0] for i in range(len(U0))]
        if any(len(c) == 0 for c in cand):
            return None
        idx = -np.ones(len(U0), int)
        single = [i for i in range(len(U0)) if len(cand[i]) == 1]
        for i in single:
            idx[i] = cand[i][0]
        a, b = P0[single], P[idx[single]]
        s = b.std(0) / a.std(0)
        q = P0 * s + (b.mean(0) - a.mean(0) * s)     # canonical positions in this mesh's frame
        groups = {}
        for i in range(len(U0)):
            if len(cand[i]) > 1:
                groups.setdefault(tuple(cand[i]), []).append(i)
        for c, mem in groups.items():
            if len(c) >= len(mem):
                # Extra candidates (a mesh with more vertices on that UV, e.g. a lycan's): the
                # nearest distinct ones.
                best = min(itertools.permutations(c, len(mem)),
                           key=lambda pm: sum(np.linalg.norm(P[x] - q[i]) for x, i in zip(pm, mem)))
            else:
                # Fewer: this mesh merged seam duplicates, so two canonical vertices share one.
                best = [c[np.argmin(np.linalg.norm(P[c] - q[i], axis=1))] for i in mem]
            for x, i in zip(best, mem):
                idx[i] = x
        # Every canonical vertex must have its own mesh vertex, unless both sit at one place.
        used = {}
        for i, x in enumerate(idx.tolist()):
            if x in used and np.linalg.norm(P0[used[x]] - P0[i]) > 1e-4:
                return None
            used.setdefault(x, i)
        return idx
    return match


def short_mod(mesh_name):
    return mesh_name[5:-len("_tslocator_gmdc")]          # "uuModNoseNarrWide..." -> "NoseNarrWide"


def build():
    sets = load_catalog()
    meshes = Meshes()

    # Modifiers: unique meshes, skin-only ones define the canonical vertex order.
    mod_mesh = {}
    for (t, g, i), c in sets.items():
        if t == T_MOD and c["_shpe"]:
            name, P, U = meshes.mesh(c["_shpe"])
            if P is not None and name.startswith("uuMod"):
                mod_mesh[name] = (P, U)
    skin = sorted(n for n, (P, U) in mod_mesh.items() if len(P) == SKIN)
    U0, P0 = mod_mesh[skin[0]][1], mod_mesh[skin[0]][0]
    match = matcher(U0, P0)
    names, mods = [], []
    for n in sorted(mod_mesh):
        P, U = mod_mesh[n]
        ix = match(P, U)
        if ix is not None:
            names.append(short_mod(n))
            mods.append(P[ix])
    mods = np.stack(mods)
    base = np.median(mods, axis=0)
    A = (mods - base).reshape(len(mods), -1).T
    G = A.T @ A
    G += 1e-3 * np.trace(G) / len(G) * np.eye(len(G))

    # Archetypes, by mesh prefix (age and gender).
    groups = {}
    for (t, g, i), c in sets.items():
        if t != T_ARCH or not c["_shpe"]:
            continue
        name, P, U = meshes.mesh(c["_shpe"])
        if P is None:
            print("no geometry or no UVs:", c.get("name"), name)
            continue
        ix = match(P, U)
        if ix is None:
            print("vertices not matched:", c.get("name"), name)
            continue
        key = "%08x-%08x-%08x" % (t, g, i)
        standard = "CASFace" in meshes.name_of(c["_shpe"])[1]
        groups.setdefault(name[:2], []).append((key, c.get("name", ""), P[ix], standard))

    coef = {}
    stats = {}
    for prefix, members in groups.items():
        ref_members = [m for m in members if m[3]]
        X = np.stack([m[2] for m in ref_members])
        if len(ref_members) >= 8:
            ref = np.median(X, axis=0)
        else:
            basem = [m for m in ref_members if "base" in m[1]]
            ref = basem[0][2] if basem else np.median(X, axis=0)
        for key, cname, x, std in members:
            d = (x - ref).ravel()
            c = np.linalg.solve(G, A.T @ d)
            r2 = 1 - np.sum((d - A @ c) ** 2) / max(np.sum(d ** 2), 1e-12)
            coef[key] = (prefix, cname, c, r2, std)
        C = np.stack([coef[m[0]][2] for m in ref_members])
        med = np.median(C, axis=0)
        mad = 1.4826 * np.median(np.abs(C - med), axis=0)
        stats[prefix] = (med, mad, C, len(ref_members))
    big = [s for s in stats.values() if s[3] >= 8]
    pooled = np.median(np.stack([s[1] for s in big]), axis=0)
    for prefix, (med, mad, C, n) in list(stats.items()):
        if n < 8:
            stats[prefix] = (np.zeros_like(med), pooled, None, n)
    return names, coef, stats


def describe(names, coef, stats):
    rows = {}
    for key, (prefix, cname, c, r2, std) in coef.items():
        med, mad, C, n = stats[prefix]
        cand = []
        for j, mod in enumerate(names):
            if mod not in PHRASES:
                continue
            delta = c[j] - med[j]
            scale = max(mad[j], 1e-6)
            z = delta / scale
            if abs(z) < MIN_Z or abs(delta) < MIN_DELTA:
                continue
            if C is not None:
                rank = np.mean(C[:, j] < c[j])
                if TAIL < rank < 1 - TAIL:
                    continue
            pos, neg, regs = PHRASES[mod]
            cand.append((abs(z), pos if delta > 0 else neg, neg if delta > 0 else pos, regs.split()))
        cand.sort(key=lambda t: -t[0])
        out = {}
        for region in REGIONS:
            chosen = []
            for z, ph, opp, regs in cand:
                if region != "face" and region not in regs:
                    continue
                if ph in chosen or opp in chosen or any(
                        ph in ex and ex & set(chosen) for ex in EXCLUSIVE):
                    continue
                chosen.append(ph)
                if len(chosen) == MAX_PHRASES:
                    break
            out[region] = chosen or ["Average"]
        rows[key] = (cname, out, r2)
    return rows


def describe_sentences(names, coef, stats):
    """{key: (name, {region: tokens})}: each archetype told in sentences (tools/cas_face_words.py),
    the whole face for the full-face grid, its region's clause for the region grids."""
    import cas_face_words as fw
    rows = {}
    for key, (prefix, cname, c, r2, std) in coef.items():
        med, mad, C, n = stats[prefix]
        z = {mod: float((c[j] - med[j]) / max(mad[j], 1e-6)) for j, mod in enumerate(names)}
        cl = fw.clauses(z)
        out = {}
        for region in REGIONS:
            out[region] = fw.tokens(cl, None if region == "face" else region)
        rows[key] = (cname, out)
    return rows


def main(argv):
    names, coef, stats = build()
    if argv[:1] == ["--show"]:
        key = argv[1].lower()
        prefix, cname, c, r2, std = coef[key]
        med, mad, C, n = stats[prefix]
        z = (c - med) / np.maximum(mad, 1e-6)
        print(cname, prefix, "fit r2 %.2f" % r2)
        for j in np.argsort(-np.abs(z)):
            print("  %-22s coef %+.2f  z %+.1f" % (names[j], c[j] - med[j], z[j]))
        return 0
    if argv[:1] == ["--sentences"]:
        import cas_face_words as fw
        for key, (cname, out) in sorted(describe_sentences(names, coef, stats).items(), key=lambda kv: kv[1][0]):
            print(cname, key)
            for region in REGIONS:
                print("   %-5s %s" % (region, fw.english(out[region])))
        return 0
    # Each archetype told in sentences (tools/cas_face_words.py tokens): cas_words.py makes
    # kArchetypes of them. The phrase ids of describe() (tools/cas_archetype_phrases.tsv, the
    # CasArch* strings) are no longer said.
    rows = describe_sentences(names, coef, stats)
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("# Create a Sim face archetypes (0x8C93E35C): key, region, the face told in tokens "
                "(tools/cas_face_words.py). Written by tools/cas_archetypes.py.\n")
        f.write("# Key\tRegion\tTokens\n")
        for key in sorted(rows):
            cname, out = rows[key]
            for region in REGIONS:
                f.write("%s\t%s\t%s\n" % (key, region, " ".join(out[region]) or "-"))
    r2s = [v[3] for v in coef.values()]
    print("%d archetypes, fit r2 median %.2f (min %.2f)" % (len(rows), np.median(r2s), min(r2s)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
