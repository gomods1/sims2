"""Create a Pet's thumbnails in words: each pet family GUID (the grids' captions) and what it shows.

Create a Pet's grids (coat colours, markings, eye colours, collars, ready-made shapes, ear and tail
shapes, fine adjustments) caption their cells with the "family" GUID the property sets of one
choice share (as Create a Sim's makeup grids do), or with one of its keys. The game's internal
names are explicit for pets ("dubodyfl_cdkbrown", "mbootpawlf", "ducollarsmooth_heartsnavy",
"Dog Spitz Brush Tail"), so each kind of choice is read by its own rule below and said in the
mod's words (Str ids; checked against the textures where a name was unclear: "cgoofy" is purple
and pink, "ctargetred" a bright red).

Kinds (property set type, subtype):
- 0x2C1FD8A1 subtype 10: coat colours ("c<colour>"), subtype 3: eye colours, subtype 12: markings
  ("m<part><side|size|edge>"), the coat painting tool's layer patterns.
- 0x0C1FE246 subtype 5: collars ("<pattern><colour>").
- 0x8C93E35C (species 2 large dog, 4 small dog, 8 cat): ready-made shapes by type (wolf, hound...).
- 0xD1954460: body options, the ears' and tails' shapes ("Dog Up Ear", "Cat Long Brush Tail").
- 0x0C93E3DE "...modfur<breed>": a breed's fur (the other pet adjustments are in cas_modifiers.tsv).

    python tools/cas_pets.py [--game DIR] [--check] [--show]

writes mod/core/nav/cas_pets_data.h (--check: fails if out of date or a string id is missing;
--show: prints every family's English words).
"""
import argparse
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cas_archetypes as ca  # noqa: E402
import dbpf  # noqa: E402

GAME = r"C:\Program Files (x86)\Steam\steamapps\common\The Sims 2 Legacy Collection"
OUT = os.path.join(HERE, "..", "mod", "core", "nav", "cas_pets_data.h")
TABLE = os.path.join(HERE, "..", "mod", "core", "util", "strings_table.h")
T_OVERLAY, T_MESH, T_ARCH, T_MOD, T_BODYOPT = 0x2C1FD8A1, 0x0C1FE246, 0x8C93E35C, 0x0C93E3DE, 0xD1954460

COLOURS = {
    "white": "CasClothColWhite", "black": "CasClothColBlack", "beige": "CasClothColBeige",
    "cream": "PetColCream", "orange": "CasClothColOrange", "silver": "PetColSilver",
    "golden": "PetColGolden", "yellow": "CasClothColYellow", "bluegrey": "PetColBlueGrey",
    "dkgrey": "PetColDarkGrey", "medbrown": "CasPetMediumBrown", "dkbrown": "PetColDarkBrown",
    "ltbrown": "PetColLightBrown", "grey": "CasClothColGrey", "blue": "CasClothColBlue",
    "green": "CasClothColGreen", "purple": "CasClothColPurple", "violet": "CasClothColPurple",
    "pink": "CasClothColPink", "ltgreen": "PetColLightGreen", "targetred": "CasPetBrightRed",
    "yellowneon": "PetColNeonYellow", "greenneon": "PetColNeonGreen", "goofy": "PetColGoofy",
    "dkblue": "PetColDarkBlue", "dkgreen": "PetColDarkGreen", "ltblue": "PetColLightBlue",
    "browngreen": "PetColHazel", "brown": "CasClothColBrown", "navy": "CasClothColNavy",
    "teal": "CasClothColTurquoise",
}
# A coat's "red" is a ginger coat; an eye's or a collar's is red.
COAT_COLOURS = dict(COLOURS, red="PetColGinger")
OTHER_COLOURS = dict(COLOURS, red="CasClothColRed")

MARK_BASES = [  # longest first where one starts another
    ("allbody", "CasPetWholeBody"), ("backrump", "CasPetBackRump"), ("back", "PetMarkBack"),
    ("banditmask", "PetMarkBanditMask"), ("bellychest", "PetMarkBellyChest"),
    ("bellylegs", "PetMarkBellyLegs"), ("belly", "PetMarkBelly"), ("underbelly", "PetMarkUnderside"),
    ("bootpaw", "PetMarkBootPaw"), ("boot", "PetMarkBoot"), ("sock", "PetMarkSock"),
    ("paw", "PetMarkPaw"), ("leg", "PetMarkLeg"), ("brindle", "CasPetBrindle"), ("chin", "PetMarkChin"),
    ("dobermanspots", "CasPetDoberman"), ("dalmation", "CasPetDalmatian"), ("dalmatian", "CasPetDalmatian"),
    ("earmask", "PetMarkEars"), ("eartip", "PetMarkEarTip"), ("ear", "PetMarkEar"),
    ("elder", "PetMarkElder"), ("face", "PetMarkFace"), ("gshepherd", "PetMarkGShepherd"),
    ("headhelmet", "PetMarkHeadCap"), ("head", "CasPetHead"), ("innerear", "CasPetInnerEars"),
    ("muzzletip", "CasPetMuzzleTip"), ("muzzle", "PetMarkMuzzle"), ("neck", "PetMarkNeck"),
    ("ocicat", "CasPetOcicat"), ("panda", "PetMarkPanda"), ("rottweiler", "PetMarkRottweiler"),
    ("sidepatch", "PetMarkSidePatch"), ("speckles", "CasPetSpeckles"), ("stars", "CasPetStars"),
    ("tabbystripes", "PetMarkTabbyStripes"), ("tailtip", "PetMarkTailTip"), ("tail", "CasPetTail"),
    ("throat", "PetMarkThroat"), ("topblend", "PetMarkTopBlend"), ("wolf", "PetMarkWolf"),
    ("zebra", "CasPetZebra"),
]
LEG_SIDES = {"lf": "PetSideFrontLeft", "rf": "PetSideFrontRight", "lr": "PetSideHindLeft", "rr": "PetSideHindRight"}
SIDES = {"lf": "PetSideLeft", "lt": "PetSideLeft", "l": "PetSideLeft", "rt": "PetSideRight", "r": "PetSideRight"}
LEG_BASES = {"PetMarkBootPaw", "PetMarkBoot", "PetMarkSock", "PetMarkPaw", "PetMarkLeg"}
EDGES = {"crisp": "PetEdgeSharp", "soft": "PetEdgeSoft", "blurry": "PetEdgeBlurred"}
SIZES = {"lg": "PetSizeLarge", "md": "PetSizeMedium", "sm": "PetSizeSmall"}
VARIANTS = {"1": "PetVariant1", "2": "PetVariant2", "3": "PetVariant3"}

COLLAR_PATTERNS = [
    ("bones", "CasPetBones"), ("camo", "CasCamo"), ("diag", "CasPetDiagonal"), ("dot", "PetCollarDots"),
    ("flower", "CasFloral"), ("hearts", "CasPetHearts"), ("leather", "CasLeather"), ("learther", "CasLeather"),
    ("nylon", "PetCollarNylon"), ("paws", "CasPetPaws"), ("smiley", "PetCollarSmiley"), ("star", "CasPetStars"),
    ("vert", "PetCollarVertical"), ("ver", "PetCollarVertical"), ("zebra", "CasPetZebra"),
    ("buckle", "PetCollarBuckle"),
]

ARCHETYPES = {
    "sprinter": ["CasPetSprinterType"], "fighter": ["CasPetMuscular"], "wolf": ["CasPetWolfType"],
    "hound": ["CasPetHound"], "heavyblock": ["CasPetHeavy", "CasPetBlocky"], "base": ["CasPetStandard"],
    "heavy": ["CasPetHeavy"], "pushedin": ["CasPetPushedIn"], "tapered": ["CasPetTapered"],
}

BODY_OPTIONS = {
    "up ear": "PetEarsUp", "flop ear": "PetEarsFloppy", "long tail": "PetTailLong",
    "short tail": "PetTailShort", "long brush tail": "PetTailLongBushy",
    "short brush tail": "PetTailShortBushy", "spitz tail": "PetTailCurled",
    "spitz brush tail": "PetTailCurledBushy", "long flowing tail": "PetTailLongFlowing",
}

FURS = {
    "airedale": "PetFurAiredale", "akitamalamute": "PetFurAkita", "bernese": "PetFurBernese",
    "chow": "PetFurChow", "collie": "PetFurCollie", "gretriever": "PetFurRetriever",
    "gshepherd": "PetFurShepherd",
}


def colour_of(piece, table):
    return table.get(piece[1:] if piece.startswith("c") and piece[1:] in table else piece)


def coat_colour(names):
    for n in names:
        c = COAT_COLOURS.get(re.split(r"[_ ]", n)[-1][1:])
        if c:
            return [], [c]
    return None


def eye_colour(names):
    for n in names:
        last = n.split("_")[-1]
        c = OTHER_COLOURS.get(last) or (OTHER_COLOURS.get(last[1:]) if last.startswith("c") else None)
        if c:
            return [], [c]
    return None


def marking(names, variants):
    for n in names:
        pieces = [p for p in n.split("_") if p]
        piece = next((p for p in reversed(pieces) if p.startswith("m") and len(p) > 2), None)
        if piece:
            piece = piece[1:]
        elif pieces[-1] == "earmask":
            piece = "earmask"
        else:
            continue
        for key, ident in MARK_BASES:
            if not piece.startswith(key):
                continue
            rest = piece[len(key):]
            ids = [ident]
            for edge, e in EDGES.items():
                if rest.startswith(edge):
                    ids.append(e)
                    rest = rest[len(edge):]
            if rest in SIZES:
                ids.append(SIZES[rest])
                rest = ""
            sides = LEG_SIDES if ident in LEG_BASES else SIDES
            if rest in sides:
                ids.append(sides[rest])
                rest = ""
            if rest in VARIANTS and len(variants.get(key, ())) > 1:
                ids.append(VARIANTS[rest])
                rest = ""
            if rest and not rest.isdigit():
                continue
            return ids, []
    return None


def collar(names):
    for n in names:
        last = re.split(r"_| - ", n)[-1]
        for key, ident in COLLAR_PATTERNS:
            if last.startswith(key):
                rest = last[len(key):]
                if key == "buckle" and rest == "null":
                    return ["PetCollarNoBuckle"], []
                c = OTHER_COLOURS.get(rest)
                if c or not rest:
                    return [ident], [c] if c else []
    return None


def archetype(names):
    for n in names:
        m = re.search(r"arch(?:up|flop)?([a-z]+)_", n)
        if m and m.group(1) in ARCHETYPES:
            return ARCHETYPES[m.group(1)], []
    return None


def body_option(names):
    for n in names:
        key = re.sub(r"^(dog|cat) ", "", n)
        if key in BODY_OPTIONS:
            return [BODY_OPTIONS[key]], []
    return None


def fur(names):
    for n in names:
        m = re.search(r"modfur([a-z]+)_", n)
        if m and m.group(1) in FURS:
            return [FURS[m.group(1)]], []
    return None


def pet_sets(game):
    """{(type, group, instance): props} of every pet property set, a newer pack's first."""
    sets = {}
    for pack in sorted(os.listdir(game), key=lambda p: (p[:2] != "EP", p), reverse=True):
        for sub in ("Skins", "Bins"):
            cat = os.path.join(game, pack, "TSData", "Res", "Catalog", sub)
            if not os.path.isdir(cat):
                continue
            for f in sorted(os.listdir(cat)):
                if not f.endswith(".package"):
                    continue
                pk = dbpf.Package(os.path.join(cat, f))
                for e in pk.entries:
                    if e[0] not in (T_OVERLAY, T_MESH, T_ARCH, T_MOD, T_BODYOPT) or (e[0], e[1], e[2]) in sets:
                        continue
                    c = ca.parse_cpf(pk.read(e)) or {}
                    if str(c.get("species", "")) in ("", "0", "1"):
                        continue
                    sets[(e[0], e[1], e[2])] = {k: str(v) for k, v in c.items()}
    return sets


def looks(sets):
    fams = collections.defaultdict(list)
    for (t, _, _), c in sets.items():
        family = c.get("family", "").lower()
        if len(family) != 36 or family.startswith("00000000-0000"):
            continue
        fams[family].append((t, c.get("subtype", ""), c.get("name", "").lower()))
    # Marking bases drawn in several numbered versions (tabby stripes 1 to 3): their number is said.
    variants = collections.defaultdict(set)
    for members in fams.values():
        for t, st, n in members:
            if t == T_OVERLAY and st == "12":
                m = re.search(r"_m([a-z]+?)(\d)(?:_|$)", n + "_")
                if m:
                    variants[m.group(1)].add(m.group(2))
    out, missing = {}, []
    for family, members in fams.items():
        t, st = members[0][0], members[0][1]
        names = [m[2] for m in members]
        rule = None
        if t == T_OVERLAY and st == "10":
            rule = coat_colour
        elif t == T_OVERLAY and st == "3":
            rule = eye_colour
        elif t == T_OVERLAY and st == "12":
            rule = lambda ns: marking(ns, variants)  # noqa: E731
        elif t == T_MESH and st == "5":
            rule = collar
        elif t == T_ARCH:
            rule = archetype
        elif t == T_BODYOPT:
            rule = body_option
        elif t == T_MOD:
            rule = fur
        if rule is None:
            continue
        got = rule(names)
        if got is None:
            if t != T_MOD:
                missing.append((family, names[0]))
            continue
        out[family] = got
    return out, missing


def string_ids():
    ids = {}
    for line in open(TABLE, encoding="utf-8"):
        m = re.match(r'\s*X\((\w+),\s*"((?:[^"\\]|\\.)*)"', line)
        if m:
            ids[m.group(1)] = m.group(2)
    return ids


def render(out):
    width = max(len(s) + len(c) for s, c in out.values())
    lines = [
        "// Written by tools/cas_pets.py from the game's Catalog packages: do not edit.",
        "// Create a Pet: a pet family GUID (a grid's caption) and its words.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        '#include "../util/strings.h"',
        "",
        "namespace cas {",
        "struct PetLook {",
        "    const char* family;",
        "    uint8_t styles, colours;  // the first `styles` ids say its kind, part or pattern, the rest its colours",
        f"    Str ids[{width}];",
        "};",
        "",
        "// Sorted by family (binary search).",
        "inline const PetLook kPetLooks[] = {",
    ]
    for family in sorted(out):
        s, c = out[family]
        ids = s + c
        ids += [ids[0]] * (width - len(ids))
        lines.append('    {"%s", %d, %d, {%s}},' % (family, len(s), len(c), ", ".join("Str::" + i for i in ids)))
    lines += ["};", "}  // namespace cas", ""]
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--game", default=GAME)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--show", action="store_true")
    a = ap.parse_args()
    out, missing = looks(pet_sets(a.game))
    english = string_ids()
    unknown = sorted({i for s, c in out.values() for i in s + c if i not in english})
    if unknown:
        print("string ids missing from util/strings_table.h:", " ".join(unknown))
        return 1
    if a.show:
        for family in sorted(out, key=lambda f: [english[i] for i in out[f][0] + out[f][1]]):
            s, c = out[family]
            words = ", ".join(english[i] for i in s)
            if c:
                cs = ", ".join(english[i] for i in c)
                words = (words + ", colour: " + cs) if words else cs
            print(family, words)
        for family, name in missing:
            print("NO WORDS", family, name)
    text = render(out)
    old = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
    if a.check:
        if old != text:
            print("cas_pets_data.h is out of date: run python tools/cas_pets.py")
            return 1
        print("cas_pets_data.h up to date (%d families)" % len(out))
        return 0
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("%d families written to %s; %d without words" % (len(out), os.path.normpath(OUT), len(missing)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
