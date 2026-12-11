"""Create a Sim's thumbnail words: tools/cas_words.tsv, tools/cas_modifiers.tsv, tools/cas_archetypes.tsv and
tools/cas_hair.tsv, tools/cas_makeup.tsv -> mod/core/nav/cas_words_data.h.

The game names its clothing, hair and makeup only by internal English names ("afhairshortgel_black",
"tftoptanktop_grey"); the mod cuts them into the sub-words listed in cas_words.tsv and speaks each
as a translated string (Str::Cas<Id>, English in util/strings_table.h, translations in lang/).

Usage:
  python tools/cas_words.py            write nav/cas_words_data.h
  python tools/cas_words.py --table    print the X(...) lines for util/strings_table.h
  python tools/cas_words.py --check    fail when the header or the strings table is out of date
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cas_face_words as fw  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TSV = os.path.join(ROOT, "tools", "cas_words.tsv")
MODS = os.path.join(ROOT, "tools", "cas_modifiers.tsv")
ARCH = os.path.join(ROOT, "tools", "cas_archetypes.tsv")  # written by tools/cas_archetypes.py
PHRASES = os.path.join(ROOT, "tools", "cas_archetype_phrases.tsv")
HAIR = os.path.join(ROOT, "tools", "cas_hair.tsv")  # written by tools/cas_hair.py
CLOTHES = os.path.join(ROOT, "tools", "cas_clothes.tsv")  # written by tools/cas_clothes.py
MAKEUP = os.path.join(ROOT, "tools", "cas_makeup.tsv")  # written by tools/cas_makeup.py
REGIONS = ["face", "brow", "eyes", "nose", "mouth", "jaw"]
OUT = os.path.join(ROOT, "mod", "core", "nav", "cas_words_data.h")
TABLE = os.path.join(ROOT, "mod", "core", "util", "strings_table.h")


def read(path=TSV, sep=None):
    words = []
    for line in open(path, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        ident, english, keys = line.split("\t")
        words.append((ident, english, keys.split(sep)))
    return words


def read_phrases():
    out = []
    for line in open(PHRASES, encoding="utf-8"):
        line = line.rstrip("\n")
        if line and not line.startswith("#"):
            ident, english = line.split("\t")
            out.append((ident, english))
    return out


def read_archetypes():
    rows = []
    for line in open(ARCH, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        key, region, tokens = line.split("\t")
        _, group, instance = key.split("-")
        rows.append((int(group, 16), int(instance, 16), REGIONS.index(region),
                     [] if tokens == "-" else tokens.split()))
    return rows


def archetype_lines(rows):
    token_lines, spans = fw.header_lines("kArchTokens", [t for _, _, _, t in rows])
    lines = [
        "",
        "// Create a Sim's ready-made face shapes (0x8C93E35C), per part of the face, told in sentences",
        "// from their geometry (tools/cas_archetypes.py, tools/cas_face_words.py; nav ComposeFace).",
    ] + token_lines + [
        "",
        "struct Archetype {",
        "    uint32_t group, instance;",
        "    uint8_t region;  // 0 the whole face, 1 brow, 2 eyes, 3 nose, 4 mouth, 5 jaw",
        "    uint16_t start, count;  // its tokens in kArchTokens",
        "};",
        "",
        "inline const Archetype kArchetypes[] = {",
    ]
    for (group, instance, region, _), (start, count) in zip(rows, spans):
        lines.append(f"    {{0x{group:08x}, 0x{instance:08x}, {region}, {start}, {count}}},")
    lines.append("};")
    return lines


def read_hair():
    """(own phrases [(id, English)], rows [(group, instance, headwear ids, hair ids)]) of cas_hair.tsv."""
    own, rows = [], []
    for line in open(HAIR, encoding="utf-8"):
        line = line.rstrip("\n")
        if line.startswith("#= "):
            ident, english = line[3:].split("\t")
            own.append((ident, english))
        elif line and not line.startswith("#"):
            group, instance, hw, hair = line.split("\t")[:4]
            rows.append((int(group, 16), int(instance, 16),
                         [] if hw == "-" else hw.split(), [] if hair == "-" else hair.split()))
    return own, sorted(rows)


def hair_lines():
    _, rows = read_hair()
    combos = {}
    for _, _, hw, hair in rows:
        combos.setdefault((tuple(hw), tuple(hair)), len(combos))
    width = max(len(hw) + len(hair) for hw, hair in combos)
    lines = [
        "",
        "// Create a Sim's hair styles (skin sets 0xEBCF3E27 with outfit 1) by their mesh and the",
        "// headwear sold with them (tools/cas_hair.py, tools/cas_hair.tsv): the headwear's shape,",
        "// colours and details first, then the hair's shape.",
        "struct HairPhrases {",
        "    uint8_t headwear, hair;  // how many of ids are the headwear's, then the hair's",
        f"    Str ids[{width}];",
        "};",
        "",
        "inline const HairPhrases kHairPhrases[] = {",
    ]
    for hw, hair in combos:
        ids = list(hw) + list(hair)
        ids += [ids[0]] * (width - len(ids))
        lines.append(f"    {{{len(hw)}, {len(hair)}, {{{', '.join('Str::' + i for i in ids)}}}}},")
    lines += [
        "};",
        "",
        "// By group, then instance (sorted: binary search).",
        "struct HairShape {",
        "    uint32_t group, instance;",
        "    uint16_t phrases;  // index in kHairPhrases",
        "};",
        "",
        "inline const HairShape kHairShapes[] = {",
    ]
    lines += [f"    {{0x{g:08x}, 0x{i:08x}, {combos[(tuple(hw), tuple(hair))]}}}," for g, i, hw, hair in rows]
    lines.append("};")
    return lines


def read_clothes():
    """Rows [(group, instance, ids)] of cas_clothes.tsv (tools/cas_clothes.py), sorted."""
    rows = []
    if not os.path.exists(CLOTHES):
        return rows
    for line in open(CLOTHES, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        group, instance, ids = line.split("\t")[:3]
        ids = [i for i in ids.split(",") if i]
        if ids:
            rows.append((int(group, 16), int(instance, 16), ids))
    return sorted(rows)


def clothes_lines():
    rows = read_clothes()
    combos = {}
    for _, _, ids in rows:
        combos.setdefault(tuple(ids), len(combos))
    width = max((len(c) for c in combos), default=1)
    lines = [
        "",
        "// Create a Sim's clothes (skin sets 0xEBCF3E27) by their cut, pattern and colours, read from",
        "// their mesh and texture (tools/cas_clothes.py, tools/cas_clothes.tsv).",
        "struct ClothesPhrases {",
        "    uint8_t count;",
        f"    Str ids[{width}];",
        "};",
        "",
        "inline const ClothesPhrases kClothesPhrases[] = {",
    ]
    for c in combos:
        ids = list(c) + [c[0]] * (width - len(c))
        lines.append(f"    {{{len(c)}, {{{', '.join('Str::' + i for i in ids)}}}}},")
    lines += [
        "};",
        "",
        "// By group, then instance (sorted: binary search).",
        "struct ClothesShape {",
        "    uint32_t group, instance;",
        "    uint16_t phrases;  // index in kClothesPhrases",
        "};",
        "",
        "inline const ClothesShape kClothesShapes[] = {",
    ]
    lines += [f"    {{0x{g:08x}, 0x{i:08x}, {combos[tuple(ids)]}}}," for g, i, ids in rows]
    lines.append("};")
    return lines


def read_makeup():
    """(own phrases [(id, English)], rows [(family, ids)]) of cas_makeup.tsv (tools/cas_makeup.py)."""
    own, rows = [], []
    if not os.path.exists(MAKEUP):
        return own, rows
    for line in open(MAKEUP, encoding="utf-8"):
        line = line.rstrip("\n")
        if line.startswith("#= "):
            ident, english = line[3:].split("\t")
            own.append((ident, english))
        elif line and not line.startswith("#"):
            family, _kind, ids = line.split("\t")[:3]
            ids = [i for i in ids.split(",") if i]
            if ids:
                rows.append((family.lower(), ids))
    return own, sorted(rows)


def makeup_lines():
    _, rows = read_makeup()
    combos = {}
    for _, ids in rows:
        combos.setdefault(tuple(ids), len(combos))
    width = max((len(c) for c in combos), default=1)
    lines = [
        "",
        "// Create a Sim's makeup, glasses and jewelry by the family GUID their grids caption cells with,",
        "// read from their textures and meshes (tools/cas_makeup.py, tools/cas_makeup.tsv).",
        "struct MakeupPhrases {",
        "    uint8_t count;",
        f"    Str ids[{width}];",
        "};",
        "",
        "inline const MakeupPhrases kMakeupPhrases[] = {",
    ]
    for c in combos:
        ids = list(c) + [c[0]] * (width - len(c))
        lines.append(f"    {{{len(c)}, {{{', '.join('Str::' + i for i in ids)}}}}},")
    lines += [
        "};",
        "",
        "// By family GUID, lower case (sorted: binary search).",
        "struct Makeup {",
        "    const char* family;",
        "    uint16_t phrases;  // index in kMakeupPhrases",
        "};",
        "",
        "inline const Makeup kMakeup[] = {",
    ]
    lines += [f'    {{"{f}", {combos[tuple(ids)]}}},' for f, ids in rows]
    lines.append("};")
    return lines


def header(words, mods):
    pairs = sorted((k, ident) for ident, _, keys in words for k in keys)
    seen = set()
    for k, _ in pairs:
        if k in seen:
            sys.exit(f"cas_words.tsv: '{k}' is listed twice")
        seen.add(k)
    lines = [
        "// Written by tools/cas_words.py from tools/cas_words.tsv: do not edit.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        '#include "../util/strings.h"',
        '#include "cas_face_token.h"',
        "",
        "namespace cas {",
        "",
        "struct Word {",
        "    const char* key;  // a sub-word of the game's internal names, lower case",
        "    Str id;",
        "};",
        "",
        "inline const Word kWords[] = {",
    ]
    lines += [f'    {{"{k}", Str::Cas{ident}}},' for k, ident in pairs if not k.startswith("=")]
    lines += [
        "};",
        "",
        "// Whole pieces only (a pet coat's code, \"dubodyfl\": too short to look for inside words).",
        "inline const Word kPieces[] = {",
    ]
    lines += [f'    {{"{k[1:]}", Str::Cas{ident}}},' for k, ident in pairs if k.startswith("=")]
    lines += [
        "};",
        "",
        "// The face page's fine adjustments, by their property set's name (tools/cas_modifiers.tsv).",
        "inline const Word kModifiers[] = {",
    ]
    lines += [f'    {{"{k}", Str::CasMod{ident}}},' for ident, _, keys in mods for k in keys]
    lines += ["};"]
    lines += archetype_lines(read_archetypes())
    lines += hair_lines()
    lines += clothes_lines()
    lines += makeup_lines()
    lines += ["", "}  // namespace cas", ""]
    return "\n".join(lines)


def table(words, mods):
    lines = [f'    X(Cas{ident}, "{english}") \\' for ident, english, _ in words]
    lines += [f'    X(CasMod{ident}, "{english}") \\' for ident, english, _ in mods]
    lines += [f'    X(CasArch{ident}, "{english}") \\' for ident, english in read_phrases()]
    lines += [f'    X({ident}, "{english}") \\' for ident, english in read_hair()[0]]
    lines += [f'    X({ident}, "{english}") \\' for ident, english in read_makeup()[0]]
    lines += [f'    X({ident}, "{english}") \\' for ident, english in fw.STRINGS]
    return "\n".join(lines)


def main(argv):
    words = read()
    mods = read(MODS, "|")
    if argv[:1] == ["--table"]:
        print(table(words, mods))
        return 0
    text = header(words, mods)
    if argv[:1] == ["--check"]:
        bad = not os.path.exists(OUT) or open(OUT, encoding="utf-8").read() != text
        src = open(TABLE, encoding="utf-8").read()
        missing = [i for i, _, _ in words if f"X(Cas{i}," not in src]
        missing += ["Mod" + i for i, _, _ in mods if f"X(CasMod{i}," not in src]
        missing += ["Arch" + i for i, _ in read_phrases() if f"X(CasArch{i}," not in src]
        missing += [i for i, _ in read_hair()[0] if f"X({i}," not in src]
        missing += [i for i, _ in read_makeup()[0] if f"X({i}," not in src]
        missing += [i for i, _ in fw.STRINGS if f"X({i}," not in src]
        if bad:
            print("nav/cas_words_data.h is out of date: run python tools/cas_words.py")
        if missing:
            print("strings_table.h lacks:", " ".join(missing))
        return 1 if bad or missing else 0
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print(f"{OUT}: {sum(len(k) for _, _, k in words)} keys, {len(words)} words")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
