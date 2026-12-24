"""Animation descriptions: the keys of both games' Sim animations, the work chunks for writing
their descriptions, and the merged files the mods load.

  python tools/anim_keys.py collect        every animation name of the games installed -> extracted/anims/names_s1.tsv, names_s2.tsv
  python tools/anim_keys.py check          every name a Sim can run has a description, in every language (exit 1 if not)
  python tools/anim_keys.py chunks [n]     the keys not yet in a chunk, n a chunk (150) -> new extracted/anims/en_in/NNN.tsv
  python tools/anim_keys.py tchunks [n]    the English descriptions not yet in a chunk, n a chunk (300), for translating -> new tr_in/NNN.tsv
  python tools/anim_keys.py status         what is done per language
  python tools/anim_keys.py glossin        lines naming things the game has its own word for -> gloss_in/<lang>.tsv
  python tools/anim_keys.py glossapply     gloss_out/<lang>.tsv (the game-term pass's changes) -> the chunks
  python tools/anim_keys.py merge        the done chunks -> mod/anims/<lang>.tsv (and the Sims 1 mod's copy)
  python tools/anim_keys.py key <name>...  the key of names (to compare with the mod's)

A key is an animation's internal name without who does it (its first part: "a2o", "c", "d2a"...),
in lowercase words: "a2o-bed-relax-loop-loop2_anim" -> "bed relax". Loop marks, numbers, variants
(alt0, var1, v2) and rig marks (fk, ik, blend) go, a repeated word once. The mods compute the same
key at runtime (sims2 nav/anim_names.cpp, the Sims 1 mod's copy): change both together.
The work files are game material (names): extracted/ is never committed. The merged descriptions
(mod/anims/<lang>.tsv: key TAB text) are the mod's own writing; "-" means "say nothing" (blinking).
The games are looked for in Steam's usual folders; SIMS1_GAME and SIMS2_GAME name others.
"""

import glob
import mmap
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
WORK = os.path.join(REPO, "extracted", "anims")
OUT = os.path.join(REPO, "mod", "anims")
SIMS1_OUT = os.path.join(os.path.dirname(REPO), "sims", "mod", "anims")


def game_root(env, folder):
    """Where the game is installed, "" when it is not on this PC."""
    for g in (os.environ.get(env, ""), os.path.join(r"C:\Program Files (x86)\Steam\steamapps\common", folder),
              os.path.join(r"S:\steam\steamapps\common", folder)):
        if g and os.path.isdir(g):
            return g
    return ""


S2_ROOT = game_root("SIMS2_GAME", "The Sims 2 Legacy Collection")
S1_ROOT = game_root("SIMS1_GAME", "The Sims Legacy Collection")
LANGS = ["en", "es", "fr", "de", "it", "nl", "da", "sv", "no", "fi", "pt", "pl", "cs", "hu", "ru", "ja", "ko",
         "zh-hans", "zh-hant", "th"]

WHO = re.compile(r"^\d*[a-z]{1,2}(\d*2[a-z]{1,2})?$")
DROP = re.compile(r"^(loop\d*|alt\d*|var\d*|v\d+|fk|ik|blend)$")


def words(part: str):
    """Splits on anything not a letter or digit, on digit/letter changes, and camelCase
    ("IKTransJig" -> ik trans jig, "loop250" -> loop 250)."""
    out, cur = [], ""
    kind = lambda c: "d" if c.isdigit() else "u" if "A" <= c <= "Z" else "l" if "a" <= c <= "z" else ""
    for i, c in enumerate(part):
        k = kind(c)
        if not k:
            if cur:
                out.append(cur)
            cur = ""
            continue
        if cur:
            p = kind(part[i - 1])
            nxt = kind(part[i + 1]) if i + 1 < len(part) else ""
            if (k == "d") != (p == "d") or (k == "u" and p == "l") or (k == "u" and p == "u" and nxt == "l"):
                out.append(cur)
                cur = ""
        cur += c
    if cur:
        out.append(cur)
    return [w.lower() for w in out]


def key(raw: str) -> str:
    if raw.lower().endswith("_anim"):
        raw = raw[:-5]
    parts = raw.split("-")
    if len(parts) > 1 and WHO.match(parts[0].lower()):
        parts = parts[1:]
    out = []
    for p in parts:
        for w in words(p):
            if w.isdigit() or DROP.match(w) or (out and out[-1] == w):
                continue
            out.append(w)
    return " ".join(out)


def who(raw: str) -> str:
    parts = raw.split("-")
    return parts[0].lower() if len(parts) > 1 and WHO.match(parts[0].lower()) else ""


def is_sim(raw: str) -> bool:
    """Run by a Sim or a pet, going by its name: not an object's own ("o", "o2a")."""
    w = who(raw)
    return bool(w) and not re.match(r"^\d*o", w)


# --- collect -------------------------------------------------------------------------------

def _unpack(data, limit):
    out = bytearray()
    i, n = 0, len(data)
    while i < n and len(out) < limit:
        c0 = data[i]
        if c0 < 0x80:
            c1 = data[i + 1]; plain = c0 & 3; copy = ((c0 >> 2) & 7) + 3; off = ((c0 & 0x60) << 3) + c1 + 1; i += 2
        elif c0 < 0xC0:
            c1, c2 = data[i + 1], data[i + 2]; plain = (c1 >> 6) & 3; copy = (c0 & 0x3F) + 4; off = ((c1 & 0x3F) << 8) + c2 + 1; i += 3
        elif c0 < 0xE0:
            c1, c2, c3 = data[i + 1], data[i + 2], data[i + 3]; plain = c0 & 3; copy = ((c0 & 0x0C) << 6) + c3 + 5
            off = ((c0 & 0x10) << 12) + (c1 << 8) + c2 + 1; i += 4
        elif c0 < 0xFC:
            plain = ((c0 & 0x1F) << 2) + 4; copy = 0; off = 0; i += 1
        else:
            plain = c0 & 3; copy = 0; off = 0; i += 1
        out += data[i:i + plain]
        i += plain
        for _ in range(copy):
            out.append(out[-off])
        if c0 >= 0xFC:
            break
    return bytes(out)


BODY = re.compile(rb"[a-z]uskel\0")


def _resource_name(body):
    """An ANIM resource's own name and where it ends: the RCOL header (links, block types), then
    the block's class, id, version, "cSGResource", id, version, name."""
    def text(i):
        n = shift = 0
        while True:
            c = body[i]
            i += 1
            n |= (c & 0x7F) << shift
            shift += 7
            if c < 0x80:
                return body[i:i + n].decode("latin1"), i + n
    i, link = (4, 16) if struct.unpack_from("<I", body)[0] == 0xFFFF0001 else (0, 12)
    i += 4 + struct.unpack_from("<I", body, i)[0] * link
    i += 4 + struct.unpack_from("<I", body, i)[0] * 4
    _cls, i = text(i)
    _base, i = text(i + 8)
    return text(i + 8)


def collect_s2():
    """The name of every ANIM resource (0xFB00791E) of every package: most are in the packs' Sims3D
    and 3D folders, the holiday pack's in Base's Catalog/Bins. With its pack, "body" when the first
    thing it moves is a body's skeleton (auskel an adult's, cuskel, puskel, buskel, duskel a dog's,
    kuskel, muskel a womrat's...): some are named as an object's (a Servo repaired,
    "o2a-servo-repair-repairee-loop"; the living statue; small dogs) and some have no who."""
    names, broken = {}, 0
    for path in sorted(glob.glob(os.path.join(S2_ROOT, "**", "*.package"), recursive=True)):
        if os.path.getsize(path) < 96:
            continue
        with open(path, "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as d:
            if d[:4] != b"DBPF":
                continue
            count, off, _ = struct.unpack_from("<III", d, 0x24)
            esz = 24 if struct.unpack_from("<I", d, 0x3C)[0] == 2 else 20
            for k in range(count):
                p = off + k * esz
                if struct.unpack_from("<I", d, p)[0] != 0xFB00791E:
                    continue
                o, s = struct.unpack_from("<II", d, p + esz - 8)
                raw = d[o:o + min(s, 2000)]
                try:
                    body = _unpack(raw[9:], 600) if raw[4:6] == b"\x10\xfb" else raw
                    n, end = _resource_name(body)
                except (IndexError, struct.error):
                    broken += 1
                    continue
                n = n[:-5] if n.lower().endswith("_anim") else n
                moves = "body" if BODY.search(body, end, end + 80) else ""
                names.setdefault(n, os.path.relpath(path, S2_ROOT).split(os.sep)[0] + "\t" + moves)
    if broken:
        print("sims 2:", broken, "animation resources not read")
    return names


def _far(data):
    """The files of a Sims 1 archive ("FAR!byAZ", version 1): (name, bytes)."""
    p = struct.unpack_from("<I", data, 12)[0]
    count = struct.unpack_from("<I", data, p)[0]
    p += 4
    for _ in range(count):
        size, _size, at, n = struct.unpack_from("<4I", data, p)
        yield data[p + 16:p + 16 + n].decode("latin1"), data[at:at + size]
        p += 16 + n


def _skills(b):
    """The names of the skills (animations) in a Sims 1 .bcf: skeletons, suits, then the skills, each
    a name, its .cfp, five numbers and the bones it moves with the events on their time lines."""
    at = 0

    def number():
        nonlocal at
        at += 4
        return struct.unpack_from("<I", b, at - 4)[0]

    def text():
        nonlocal at
        start = at + 1
        at = start + b[at]
        return b[start:at].decode("latin1")

    def pairs():
        for _ in range(number()):
            text(), text()

    if number():
        return []  # a skeleton's file: no skills beside it
    for _ in range(number()):  # suits
        text(), number()
        for _ in range(number()):
            pairs()
        for _ in range(number()):
            text(), text(), number()
            for _ in range(number()):
                pairs()
    out = []
    for _ in range(number()):
        out.append(text())
        text()
        at += 20
        for _ in range(number()):  # the bones moved
            text()
            at += 24
            for _ in range(number()):
                pairs()
            for _ in range(number()):
                for _ in range(number()):
                    number(), pairs()
    return out


def collect_s1():
    """The name of every skill of the .bcf files, in the archives and loose. Only bodies have them
    (Sims, pets, dragons), so each is marked "body"."""
    names = {}
    for dp, _dn, fn in os.walk(S1_ROOT):
        for f in fn:
            path, low = os.path.join(dp, f), f.lower()
            if not low.endswith((".far", ".bcf")):
                continue
            with open(path, "rb") as h:
                data = h.read()
            for name, b in _far(data) if low.endswith(".far") else [(low, data)]:
                if name.lower().endswith(".bcf"):
                    for n in _skills(b):
                        names.setdefault(n, os.path.relpath(path, S1_ROOT).split(os.sep)[0] + "\tbody")
    return names


def write_names(path, names):
    with open(path, "w", encoding="utf-8") as f:
        for n in sorted(names):
            f.write(f"{n}\t{names[n]}\n")


def read_names(game):
    """The names a Sim's or an animal's body can run -> their pack."""
    out = {}
    with open(os.path.join(WORK, f"names_{game}.tsv"), encoding="utf-8") as f:
        for line in f:
            n, src, *moves = line.rstrip("\n").split("\t")
            if is_sim(n) or moves == ["body"]:
                out[n] = src
    return out


# --- chunks --------------------------------------------------------------------------------

def all_keys():
    """key -> (games, example names), Sim animations of both games."""
    keys = {}
    for game in ("s2", "s1"):
        for n in read_names(game):
            k = key(n)
            if not k or k.isdigit() or len(k) < 3:
                continue
            e = keys.setdefault(k, [set(), []])
            e[0].add(game)
            if len(e[1]) < 3:
                e[1].append(n)
    return keys


def write_new_chunks(folder, lines, size):
    """Puts the lines whose key is in none of the folder's chunks into new chunks after the last:
    the chunks written before keep their numbers, which their translations go by."""
    d = os.path.join(WORK, folder)
    os.makedirs(d, exist_ok=True)
    old = sorted(glob.glob(os.path.join(d, "*.tsv")))
    have = {k for p in old for k in read_tsv(p)}
    new = [l for l in lines if l.split("\t", 1)[0] not in have]
    first = int(os.path.basename(old[-1])[:-4]) + 1 if old else 0
    for c in range(0, len(new), size):
        with open(os.path.join(d, f"{first + c // size:03d}.tsv"), "w", encoding="utf-8", newline="\n") as f:
            f.writelines(l + "\n" for l in new[c:c + size])
    n = (len(new) + size - 1) // size
    print(len(new), "new of", len(lines), "in", n, "chunks" + (f", from {first:03d}" if n else ""))


def chunks(size=150):
    keys = all_keys()
    write_new_chunks("en_in", [f"{k}\t{'+'.join(sorted(keys[k][0]))}\t{' | '.join(keys[k][1])}" for k in sorted(keys)], size)


def read_tsv(path):
    out = {}
    if not os.path.exists(path):
        return out
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n").rstrip("\r")
            if "\t" in line:
                k, t = line.split("\t", 1)
                out[k.strip()] = t.strip()
    return out


def english():
    out = {}
    for p in sorted(glob.glob(os.path.join(WORK, "en_out", "*.tsv"))):
        out.update(read_tsv(p))
    return out


def tchunks(size=300):
    en = english()
    write_new_chunks("tr_in", [f"{k}\t{en[k]}" for k in sorted(en) if en[k] != "-"], size)


def check():
    """Every animation name a Sim can run has a description, and every language has them all."""
    langs = {lang: read_tsv(os.path.join(OUT, f"{lang}.tsv")) for lang in LANGS}
    en, bad = langs["en"], 0
    for game in ("s2", "s1"):
        names = [n for n in read_names(game) if key(n)]
        miss = sorted(n for n in names if not en.get(key(n)))
        bad += len(miss)
        print(f"{game}: {len(names)} names, {len(miss)} without a description", *miss[:20])
    for lang, t in langs.items():
        gaps = [k for k in en if not t.get(k) or (t[k] == "-") != (en[k] == "-")]
        odd = [k for k in t if k not in en]
        same = [] if lang == "en" else [k for k in en if en[k] != "-" and t.get(k) == en[k]]
        bad += len(gaps) + len(odd) + len(same)
        print(f"{lang}: {len(t)} descriptions, {len(gaps)} missing, {len(odd)} not in English, "
              f"{len(same)} not translated", *(gaps + odd + same)[:10])
        sims1 = os.path.join(SIMS1_OUT, f"{lang}.tsv")
        if os.path.exists(sims1) and read_tsv(sims1) != t:
            bad += 1
            print(f"{lang}: the Sims 1 mod's copy differs (merge writes both)")
    return 1 if bad else 0


def status():
    n_in = len(glob.glob(os.path.join(WORK, "en_in", "*.tsv")))
    n_en = len(glob.glob(os.path.join(WORK, "en_out", "*.tsv")))
    print(f"en: {n_en}/{n_in} chunks")
    n_tr = len(glob.glob(os.path.join(WORK, "tr_in", "*.tsv")))
    for lang in LANGS[1:]:
        paths = sorted(glob.glob(os.path.join(WORK, "tr_out", lang, "*.tsv")))
        bad = []
        for p in paths:
            # A chunk is good when it has every input key, in order, each with a text.
            want = list(read_tsv(os.path.join(WORK, "tr_in", os.path.basename(p))))
            with open(p, encoding="utf-8") as f:
                rows = [l.split("\t", 1) for l in f.read().splitlines() if l]
            if [r[0] for r in rows] != want or any(len(r) < 2 or not r[1].strip() for r in rows):
                bad.append(os.path.basename(p)[:-4])
        note = f" (broken: {' '.join(bad)})" if bad else ""
        print(f"{lang}: {len(paths)}/{n_tr} chunks{note}")


GLOSS_RE = re.compile(r"woohoo|reaper|plantsim|plant sim|servo|social bunny|crumplebottom|bigfoot"
                      r"|genie|elixir|water wiggle", re.I)


def gloss_in():
    """The lines naming a thing the game has its own word for (WORK/glossary.tsv), per language:
    key TAB English TAB translation, for the game-term pass (WORK/gloss_task.md)."""
    en = {}
    for p in sorted(glob.glob(os.path.join(WORK, "tr_in", "*.tsv"))):
        for k, e in read_tsv(p).items():
            if GLOSS_RE.search(e):
                en[k] = e
    os.makedirs(os.path.join(WORK, "gloss_in"), exist_ok=True)
    for lang in LANGS[1:]:
        tr = {}
        for p in glob.glob(os.path.join(WORK, "tr_out", lang, "*.tsv")):
            tr.update(read_tsv(p))
        with open(os.path.join(WORK, "gloss_in", f"{lang}.tsv"), "w", encoding="utf-8", newline="\n") as f:
            for k, e in en.items():
                f.write(f"{k}\t{e}\t{tr.get(k, '')}\n")
    print(len(en), "lines per language")


def gloss_apply():
    """Writes the game-term pass's changed lines (WORK/gloss_out/<lang>.tsv) into the chunks."""
    for p in sorted(glob.glob(os.path.join(WORK, "gloss_out", "*.tsv"))):
        lang = os.path.basename(p)[:-4]
        fix = read_tsv(p)
        done = 0
        for c in glob.glob(os.path.join(WORK, "tr_out", lang, "*.tsv")):
            with open(c, encoding="utf-8") as f:
                rows = [l.split("\t", 1) for l in f.read().splitlines() if l]
            hit = [r for r in rows if r[0] in fix and fix[r[0]] and fix[r[0]] != r[1]]
            if not hit:
                continue
            for r in hit:
                r[1] = fix[r[0]]
            done += len(hit)
            with open(c, "w", encoding="utf-8", newline="\n") as f:
                f.writelines(f"{k}\t{t}\n" for k, t in rows)
        print(lang, done, "of", len(fix), "changed")


def merge():
    en = english()
    os.makedirs(OUT, exist_ok=True)
    langs = {"en": en}
    for lang in LANGS[1:]:
        t = {}
        for p in sorted(glob.glob(os.path.join(WORK, "tr_out", lang, "*.tsv"))):
            t.update(read_tsv(p))
        for k, v in en.items():
            if v == "-":
                t[k] = "-"
        langs[lang] = t
    for lang, t in langs.items():
        for out in (OUT, SIMS1_OUT):
            os.makedirs(out, exist_ok=True)
            with open(os.path.join(out, f"{lang}.tsv"), "w", encoding="utf-8", newline="\n") as f:
                for k in sorted(t):
                    if k in en and t[k]:
                        f.write(f"{k}\t{t[k]}\n")
        print(lang, len([k for k in t if k in en]), "of", len(en))


def main(argv):
    cmd = argv[0] if argv else ""
    if cmd == "collect":
        os.makedirs(WORK, exist_ok=True)
        for game, root, collect in (("s2", S2_ROOT, collect_s2), ("s1", S1_ROOT, collect_s1)):
            names = collect() if root else {}
            if names:  # a game that is not on this PC keeps the names collected before
                write_names(os.path.join(WORK, f"names_{game}.tsv"), names)
            print(f"{game}:", len(names) if names else "not found, its names kept as they were")
    elif cmd == "check":
        return check()
    elif cmd == "chunks":
        chunks(int(argv[1]) if len(argv) > 1 else 150)
    elif cmd == "tchunks":
        tchunks(int(argv[1]) if len(argv) > 1 else 300)
    elif cmd == "status":
        status()
    elif cmd == "merge":
        merge()
    elif cmd == "glossin":
        gloss_in()
    elif cmd == "glossapply":
        gloss_apply()
    elif cmd == "key":
        for n in argv[1:]:
            print(f"{n}\t{key(n)}")
    else:
        print(__doc__)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
