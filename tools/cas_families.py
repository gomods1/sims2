"""Create a Sim's families: the GUID some grids caption their cells with, and the name it stands for.

The makeup, facial hair, eyebrow and pet coat grids caption each cell with the "family" GUID its
property sets share (seen in the game on 2026-12-07: "a93b7a0e-..." is uuface_makeupcheeksbrown).
A family groups one design in several hair tones or body sizes ("uuface_goatee_black",
"uuface_goatee_blond"; "fubodyfl_cblack", "fubodysm_cblack"): the name kept is the pieces between
"_" every member shares ("uuface_goatee"; "cblack"), so the colour that follows the Sim's hair is
not said. Facial hair and eyebrows also carry their shape, read from their textures by
tools/cas_facehair.py (tools/cas_facehair.tsv): the phrases every member of the family shares.

    python tools/cas_families.py [--game DIR] [--check]

writes mod/core/nav/cas_families_data.h (--check: fails if it is out of date).
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cas_archetypes as ca  # noqa: E402
import dbpf  # noqa: E402

GAME = r"C:\Program Files (x86)\Steam\steamapps\common\The Sims 2 Legacy Collection"
OUT = os.path.join(HERE, "..", "mod", "core", "nav", "cas_families_data.h")
TYPES = (0x2C1FD8A1, 0xEBCF3E27, 0x8C93E35C, 0x0C93E3DE)  # texture overlays, skins, face shapes and adjustments


def families(game):
    fam = {}
    for pack in sorted(os.listdir(game)):
        for sub in ("Skins", "Bins"):
            cat = os.path.join(game, pack, "TSData", "Res", "Catalog", sub)
            if not os.path.isdir(cat):
                continue
            for f in sorted(os.listdir(cat)):
                if not f.endswith(".package"):
                    continue
                pk = dbpf.Package(os.path.join(cat, f))
                for e in pk.entries:
                    if e[0] not in TYPES:
                        continue
                    c = ca.parse_cpf(pk.read(e)) or {}
                    family = str(c.get("family", "")).lower()
                    name = str(c.get("name", "")).lower()
                    if len(family) != 36 or family.startswith("00000000-0000") or not name:
                        continue
                    fam.setdefault(family, []).append((name, e[1], e[2], e[0]))
    shapes = facehair()
    out = {}
    for family, members in fam.items():
        # A face's shape or adjustment family stands for one key, an adult's (its shape is the
        # same at every age): the mod describes it as that key's thumbnail.
        if members[0][3] in (0x8C93E35C, 0x0C93E3DE):
            rep = next((m for p in ("af", "am") for m in members if m[0].startswith(p)), members[0])
            out[family] = (rep[0], [], rep[3], rep[1], rep[2])
            continue
        names = [m[0] for m in members]
        first = names[0].split("_")
        common = [p for p in first if p and all(p in n.split("_") for n in names)]
        # The shape tools/cas_facehair.py read from the textures, what every member shares.
        lists = [shapes.get((m[1], m[2])) for m in members]
        phrases = []
        if all(lists):
            phrases = [p for p in lists[0] if all(p in other for other in lists)]
        out[family] = ("_".join(common) if common else names[0], phrases[:3], 0, 0, 0)
    return out


def facehair():
    path = os.path.join(HERE, "cas_facehair.tsv")
    shapes = {}
    if not os.path.exists(path):
        return shapes
    for line in open(path, encoding="utf-8"):
        if line.startswith("#") or not line.strip():
            continue
        t, g, i, ids = line.rstrip("\n").split("\t")
        shapes[(int(g, 16), int(i, 16))] = [x for x in ids.split(",") if x]
    return shapes


def render(fam):
    lines = [
        "// Written by tools/cas_families.py from the game's Catalog packages: do not edit.",
        "// A Create a Sim family GUID and the name its members share.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        '#include "../util/strings.h"',
        "",
        "namespace cas {",
        "struct Family {",
        "    const char* family;",
        "    const char* name;",
        "    int count;  // the shape's phrases (facial hair, eyebrows: tools/cas_facehair.tsv)",
        "    Str phrases[3];",
        "    uint32_t type, group, instance;  // a face shape or adjustment: the key it stands for, else 0",
        "};",
        "inline const Family kFamilies[] = {",
    ]
    for family in sorted(fam):
        name, phrases, t, g, i = fam[family]
        ids = ", ".join("Str::" + p for p in (phrases + phrases[:1] * 3)[:3]) if phrases else "Str::CasColourLabel, Str::CasColourLabel, Str::CasColourLabel"
        lines.append('    {"%s", "%s", %d, {%s}, 0x%08x, 0x%08x, 0x%08x},' % (
            family, name.replace("\\", "").replace('"', ""), len(phrases), ids, t, g, i))
    lines += ["};", "}  // namespace cas", ""]
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--game", default=GAME)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    text = render(families(a.game))
    old = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
    if a.check:
        if old != text:
            print("cas_families_data.h is out of date: run python tools/cas_families.py")
            return 1
        print("cas_families_data.h up to date")
        return 0
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("%d families written to %s" % (text.count('{"'), os.path.normpath(OUT)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
