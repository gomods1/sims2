"""Describe Create a Sim's ready-made heads (face templates 0xAC598EAC, step 2 "Changer de tête").

  python tools/cas_heads.py            write mod/core/nav/cas_heads_data.h
  python tools/cas_heads.py --check    fail when the header is out of date
  python tools/cas_heads.py --show     print each head's face in English, by age and gender

Static analysis of the installed game only (reads the packages, never writes them).

What a face template is (verified on the Legacy Collection, 2026-12-07): the heads grid's cells are
captioned "ac598eac-<group>-1". The templates live in TSData/Res/Catalog/Bins/globalcatbin.bundle.package
of Base, EP1 and EP2 (no later pack has any), each with everything of its own in its group:
- the property set (binary CPF): age, gender, haircolor, eyecolor, skincolor, then listcnt lists
  "lk<n>" (a part key: 0x10000 | outfit bit for the Sim's own parts, 1 hair, 2 face, 8 body;
  0x800000 | bit for the naked defaults), "ls<n>" (how many) and "le<n>_<k>" (an index into the
  template's 3IDR). There are no archetype or modifier references and no weights: the face is
  baked. The 3IDR's refs are 0xE519C933 resource nodes (0: the Sim, 2: the skeleton) and
  0xEBCF3E27 skin sets: the hair (group 0x2C17B74A, a catalogue hair style), the template's own
  face skin(s) (its own group, instance 1, and 2 when it wears a mesh accessory), the body, and
  the CASIE_ naked defaults.
- the face mesh: a GMDC "#0x<group>!age<n>_0_gmdc" (the same 464-vertex skin as the archetypes,
  521 with an adult's teeth; its GMND names the stock face "afFace_tslocator_gmnd", which gives
  the age and gender: af am ef em tf tm cu pu), and a LOD15 mesh (311 vertices, not used);
- mesh accessories of the second face skin: other GMNDs "amAccessoryEyeglassesThinRims",
  "amFaceMustacheHandlebar" (their name says what they are);
- the face material (TXMT 0x49596978): baseTexture0 the skin, then the eyes and the texture
  overlays, and "cafOverlay<n>%<family GUID>," for each: the eyebrows (always the first), eye
  colour, lipstick, blush, eyeshadow, beard or stubble (cas_families_data.h names those families).

Method for the face's shape: as tools/cas_archetypes.py (its modifier basis): each template's
face minus the per-vertex median of the templates of its age and gender, fitted as a ridge least
squares combination of the modifier deltas; each coefficient a robust z-score within the set.
tools/cas_face_words.py turns the scores into sentences, region by region (the player,
2026-12-08: "like a well-written novel"); the painted eyebrows' thickness joins the brows' shape.
Many templates share one face in several skin tones: those differ by their colours, makeup and hair.
"""

import os
import re
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cas_archetypes as ca  # noqa: E402
import cas_face_words as fw  # noqa: E402
import cas_families  # noqa: E402
import dbpf  # noqa: E402

OUT = os.path.join(HERE, "..", "mod", "core", "nav", "cas_heads_data.h")
T_TEMPLATE, T_SKIN, T_TXMT, T_GMND = 0xAC598EAC, 0xEBCF3E27, 0x49596978, 0x7BA3838C
PACKS = ("Base", "EP1", "EP2")
# The painted eyebrows' thickness (tools/cas_facehair.py's phrase) as the brows' adjective.
BROW_THICKNESS = {"CasBrowThin": "FwBrowsThin", "CasBrowThick": "FwBrowsThick", "CasBrowMedium": None}
# Eye colour families (said apart, from the template's eyecolor).
EYES = ("32dee745", "2d6839c5", "0758508c", "51c4a750", "e43f3360")


def modifier_basis(meshes):
    """(modifier names, their deltas as columns A, A'A ridge, vertex matcher), as cas_archetypes.build."""
    sets = ca.load_catalog()
    mod_mesh = {}
    for (t, g, i), c in sets.items():
        if t == ca.T_MOD and c["_shpe"]:
            name, P, U = meshes.mesh(c["_shpe"])
            if P is not None and name.startswith("uuMod"):
                mod_mesh[name] = (P, U)
    skin = sorted(n for n, (P, U) in mod_mesh.items() if len(P) == ca.SKIN)
    U0, P0 = mod_mesh[skin[0]][1], mod_mesh[skin[0]][0]
    match = ca.matcher(U0, P0)
    names, mods = [], []
    for n in sorted(mod_mesh):
        P, U = mod_mesh[n]
        ix = match(P, U)
        if ix is not None:
            names.append(ca.short_mod(n))
            mods.append(P[ix])
    mods = np.stack(mods)
    base = np.median(mods, axis=0)
    A = (mods - base).reshape(len(mods), -1).T
    G = A.T @ A
    G += 1e-3 * np.trace(G) / len(G) * np.eye(len(G))
    return names, A, G, match


def templates(match):
    """Every human face template: dict with group, instance, prefix, face (matched), overlays,
    accessories, hair (group, instance)."""
    out = []
    for pack in PACKS:
        path = os.path.join(ca.GAME, pack, "TSData", "Res", "Catalog", "Bins", "globalcatbin.bundle.package")
        if not os.path.exists(path):
            continue
        pk = dbpf.Package(path)
        by_group = {}
        for e in pk.entries:
            by_group.setdefault(e[1], []).append(e)
        for e in pk.entries:
            if e[0] != T_TEMPLATE:
                continue
            c = ca.parse_cpf(pk.read(e)) or {}
            if c.get("species", 1) != 1:
                continue
            own = by_group[e[1]]
            idr = [x for x in own if x[0] == ca.T_3IDR and x[2] == e[2]]
            refs = ca.parse_3idr(pk.read(idr[0])) if idr else []
            hair = None
            for k in range(int(c.get("listcnt", 0))):
                if int(c.get("lk%d" % k, 0)) == 0x10001 and int(c.get("ls%d" % k, 0)) >= 1:
                    r = refs[int(c["le%d_0" % k])]
                    if r[0] == T_SKIN:
                        hair = (r[1], r[2])
            prefix, accessories = None, []
            for x in own:
                if x[0] != T_GMND:
                    continue
                m = re.search(rb"([A-Za-z]+)_tslocator_gmnd", pk.read(x))
                if not m:
                    continue
                n = m.group(1).decode()
                if re.fullmatch(r"[a-z]{2}Face", n):
                    prefix = n[:2]
                elif not n.endswith("LOD15") and not re.fullmatch(r"[a-z]{2}FaceLOD\d*", n):
                    accessories.append(n.lower())
            face = None
            for x in own:
                if x[0] != ca.T_GMDC:
                    continue
                try:
                    _, P, U = ca.parse_gmdc(pk.read(x))
                except (IndexError, ValueError, struct.error):
                    continue  # an accessory's mesh laid out otherwise: not a face
                if P is None:
                    continue
                ix = match(P, U)
                if ix is not None:
                    face = P[ix]
                    break
            overlays = []
            for x in own:
                if x[0] == T_TXMT:
                    for fam in re.findall(rb"cafOverlay\d+.([0-9a-fA-F\-]{36}),", pk.read(x)):
                        fam = fam.decode().lower()
                        if not fam.startswith(EYES) and fam not in overlays:
                            overlays.append(fam)
            out.append(dict(group=e[1], instance=e[2], prefix=prefix, face=face, overlays=overlays,
                            accessories=sorted(set(accessories)), hair=hair, cpf=c, pack=pack))
    return out


def shapes(heads, names, A, G):
    """Each head's face in tokens (tools/cas_face_words.py): h["tokens"]."""
    fams = cas_families.families(ca.GAME)
    sets = {}
    for h in heads:
        if h["face"] is not None and h["prefix"]:
            sets.setdefault(h["prefix"], []).append(h)
    for prefix, members in sets.items():
        ref = np.median(np.stack([h["face"] for h in members]), axis=0)
        for h in members:
            d = (h["face"] - ref).ravel()
            h["coef"] = np.linalg.solve(G, A.T @ d)
        C = np.stack([h["coef"] for h in members])
        med = np.median(C, axis=0)
        mad = 1.4826 * np.median(np.abs(C - med), axis=0)
        for h in members:
            h["z"] = {mod: float((h["coef"][j] - med[j]) / max(mad[j], 1e-6)) for j, mod in enumerate(names)}
    for h in heads:
        # The painted eyebrows: their thickness joins the brows' shape; the family is not said again.
        brows, kept = None, []
        for fam in h["overlays"]:
            phrases = fams.get(fam, ("", []))[1]
            thick = [BROW_THICKNESS[p] for p in phrases if p in BROW_THICKNESS]
            if thick:
                brows = brows or thick[0]
            else:
                kept.append(fam)
        h["overlays"] = kept
        h["tokens"] = fw.tokens(fw.clauses(h.get("z", {}), brows))


def render(heads):
    rows = sorted(heads, key=lambda h: (h["group"], h["instance"]))
    token_lines, spans = fw.header_lines("kHeadTokens", [h["tokens"] for h in rows])
    lines = [
        "// Written by tools/cas_heads.py from the game's face templates: do not edit.",
        "// Create a Sim's ready-made heads (0xAC598EAC): the face told in sentences (from its mesh,",
        "// tools/cas_face_words.py), its texture overlays, mesh accessories and hair style.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        '#include "../util/strings.h"',
        '#include "cas_face_token.h"',
        "",
        "namespace cas {",
    ] + token_lines + [
        "",
        "struct Head {",
        "    uint32_t group, instance;",
        "    uint16_t start, count;    // its face in kHeadTokens",
        "    const char* overlays;     // family GUIDs, space separated: makeup, beard (the eyebrows are in the face)",
        "    const char* accessories;  // mesh names, space separated (\"amaccessoryeyeglassesthinrims\")",
        "    uint32_t hairGroup, hairInstance;  // the hair style's skin set (0xEBCF3E27), 0 when none",
        "};",
        "",
        "// By group, then instance (sorted: binary search).",
        "inline const Head kHeads[] = {",
    ]
    for h, (start, count) in zip(rows, spans):
        hg, hi = h["hair"] or (0, 0)
        lines.append('    {0x%08x, 0x%08x, %d, %d, "%s", "%s", 0x%08x, 0x%08x},' % (
            h["group"], h["instance"], start, count, " ".join(h["overlays"]), " ".join(h["accessories"]), hg, hi))
    lines += ["};", "}  // namespace cas", ""]
    return "\n".join(lines)


def build():
    meshes = ca.Meshes()
    names, A, G, match = modifier_basis(meshes)
    heads = templates(match)
    shapes(heads, names, A, G)
    return heads


def main(argv):
    heads = build()
    text = render(heads)
    if argv[:1] == ["--show"]:
        for h in sorted(heads, key=lambda h: (str(h["prefix"]), h["cpf"].get("skincolor", ""), h["group"])):
            print("%s %08x skin %s  %s" % (h["prefix"], h["group"], h["cpf"].get("skincolor", "")[7],
                                         fw.english(h["tokens"])))
        return 0
    old = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
    if argv[:1] == ["--check"]:
        if old != text:
            print("cas_heads_data.h is out of date: run python tools/cas_heads.py")
            return 1
        print("cas_heads_data.h up to date")
        return 0
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    missing = sum(1 for h in heads if h["face"] is None)
    print("%d heads written to %s (%d without a matched face mesh)" % (len(heads), os.path.normpath(OUT), missing))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
