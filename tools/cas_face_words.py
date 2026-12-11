"""Create a Sim's faces told in sentences: the words and the grammar shared by tools/cas_heads.py
(the ready-made heads) and tools/cas_archetypes.py (the ready-made face shapes).

The player (2026-12-08) wants a face told as a novel would, region by region, always something
for each: "Un visage ovale aux pommettes hautes. De grands yeux en amande et légèrement écartés
sous des sourcils fins et arqués ; un nez droit et fin ; une bouche aux lèvres pleines, au sourire
relevé ; un menton délicat."

A description is a list of tokens (written into the data headers, composed by nav/cas_words.cpp
ComposeFace):
  S             a new sentence
  M <template>  a clause: its main noun ("un visage %s", "de grands yeux %s"), %s its adjectives
  T <template>  an attachment of the clause ("aux pommettes %s", "sous des sourcils %s")
  A <adj> <lvl> an adjective of the clause or attachment before it; level 0 "slightly", 1 plain,
                2 "very" (FwSlightly / FwVery wrap it)
Two adjectives are joined by FwAnd, attachments follow the clause after a space, then ", ".
Clauses of a sentence are joined by FwClauseSep; a sentence starts with a capital and ends with
FwSentenceEnd. Each adjective belongs to one template, so every language can agree it (gender,
number, case) with its noun; the English is deliberately article-free ("oval face with high
cheekbones").

The scores are the modifiers' robust z-scores (cas_archetypes.py's fit): each modifier's
direction (checked against the meshes in cas_archetypes.py) gives an adjective, |z| its level
(0.5..1.2 slightly, 1.2..2.8 plain, over 2.8 very). The face's overall shape is read from the length,
width, fullness and jaw scores together.
"""

# English of every string (Str::<Id>), in the order of util/strings_table.h's block.
STRINGS = [
    # Grammar
    ("FwSlightly", "slightly %s"),
    ("FwVery", "very %s"),
    ("FwAnd", "%s and %s"),
    ("FwClauseSep", "; "),
    ("FwSentenceEnd", "."),
    # Clauses (main nouns)
    ("FwFace", "%s face"),
    ("FwForehead", "%s forehead"),
    ("FwBrowsMain", "%s eyebrows"),
    ("FwEyes", "eyes, %s"),
    ("FwEyesLarge1", "fairly large eyes, %s"),
    ("FwEyesLarge2", "large eyes, %s"),
    ("FwEyesLarge3", "very large eyes, %s"),
    ("FwEyesSmall1", "fairly small eyes, %s"),
    ("FwEyesSmall2", "small eyes, %s"),
    ("FwEyesSmall3", "very small eyes, %s"),
    ("FwNose", "nose, %s"),
    ("FwNoseBig1", "fairly big nose, %s"),
    ("FwNoseBig2", "big nose, %s"),
    ("FwNoseBig3", "very big nose, %s"),
    ("FwNoseSmall1", "fairly small nose, %s"),
    ("FwNoseSmall2", "small nose, %s"),
    ("FwNoseSmall3", "very small nose, %s"),
    ("FwMouth", "%s mouth"),
    ("FwChin", "%s chin"),
    # Attachments
    ("FwCheekbones", "with %s cheekbones"),
    ("FwCheeks", "with %s cheeks"),
    ("FwBrowRidge", "with %s brow ridge"),
    ("FwBrows", "under %s eyebrows"),
    ("FwBridge", "with %s bridge"),
    ("FwTip", "with %s tip"),
    ("FwLips", "with %s lips"),
    ("FwSmile", "with %s smile"),
    ("FwCorners", "with %s corners"),
    ("FwJaw", "on %s jaw"),
    # Adjectives, each for one template
    ("FwFaceOval", "oval"),
    ("FwFaceRound", "round"),
    ("FwFaceSquare", "square"),
    ("FwFaceHeart", "heart-shaped"),
    ("FwFaceLong", "long"),
    ("FwFaceShort", "short"),
    ("FwFaceWide", "broad"),
    ("FwFaceNarrow", "narrow"),
    ("FwFaceFull", "full"),
    ("FwFaceGaunt", "gaunt"),
    ("FwCheekbonesHigh", "high"),
    ("FwCheekbonesLow", "low"),
    ("FwCheekbonesProminent", "prominent"),
    ("FwCheekbonesFlat", "flat"),
    ("FwCheeksHollow", "hollow"),
    ("FwCheeksFull", "full"),
    ("FwForeheadDomed", "domed"),
    ("FwForeheadSloping", "sloping"),
    ("FwBrowRidgeHeavy", "heavy"),
    ("FwBrowRidgeSmooth", "smooth"),
    ("FwBrowsHigh", "high-set"),
    ("FwBrowsLow", "low"),
    ("FwBrowsArched", "arched"),
    ("FwBrowsStraight", "straight"),
    ("FwBrowsThin", "thin"),
    ("FwBrowsThick", "thick"),
    ("FwEyesAlmond", "almond-shaped"),
    ("FwEyesRound", "round"),
    ("FwEyesWideSet", "wide-set"),
    ("FwEyesCloseSet", "close-set"),
    ("FwEyesDeepSet", "deep-set"),
    ("FwEyesProminent", "prominent"),
    ("FwEyesDownturned", "downturned"),
    ("FwEyesUpturned", "upturned"),
    ("FwEyesAverage", "of average size"),
    ("FwNoseLong", "long"),
    ("FwNoseShort", "short"),
    ("FwNoseNarrow", "narrow"),
    ("FwNoseWide", "wide"),
    ("FwNoseProminent", "prominent"),
    ("FwNoseFlat", "flat"),
    ("FwNoseStraight", "straight"),
    ("FwBridgeCurved", "curved"),
    ("FwBridgeHollow", "hollow"),
    ("FwTipUpturned", "upturned"),
    ("FwTipDrooping", "drooping"),
    ("FwMouthWide", "wide"),
    ("FwMouthSmall", "small"),
    ("FwMouthForward", "forward-set"),
    ("FwMouthRecessed", "recessed"),
    ("FwMouthAverage", "average"),
    ("FwLipsFull", "full"),
    ("FwLipsThin", "thin"),
    ("FwSmileUpturned", "upturned"),
    ("FwCornersDownturned", "downturned"),
    ("FwChinPointed", "pointed"),
    ("FwChinSquare", "square"),
    ("FwChinDelicate", "delicate"),
    ("FwChinBroad", "broad"),
    ("FwChinReceding", "receding"),
    ("FwChinStrong", "strong"),
    ("FwChinLong", "long"),
    ("FwChinShort", "short"),
    ("FwChinAverage", "average"),
    ("FwJawSquare", "square"),
    ("FwJawRounded", "rounded"),
    ("FwJawWide", "wide"),
    ("FwJawNarrow", "narrow"),
]

# Modifier -> (region, slot, adjective when z > 0, adjective when z < 0). Signs as in
# cas_archetypes.PHRASES (z > 0: toward the stored mesh, the name's first word).
FEATURES = {
    "ChkbonesUpDown": ("face", "cheekbones", "FwCheekbonesHigh", "FwCheekbonesLow"),
    "ChkbonesWeakStrong": ("face", "cheekbones", "FwCheekbonesFlat", "FwCheekbonesProminent"),
    "ChkbonesFwdBack": ("face", "cheekbones", "FwCheekbonesProminent", "FwCheekbonesFlat"),
    "CheeksThinFat": ("face", "cheeks", "FwCheeksHollow", "FwCheeksFull"),
    "ForeheadInOut": ("brow", "forehead", "FwForeheadSloping", "FwForeheadDomed"),
    "BrowBackFwd": ("brow", "ridge", "FwBrowRidgeSmooth", "FwBrowRidgeHeavy"),
    "BrowUpDown": ("brow", "brows", "FwBrowsHigh", "FwBrowsLow"),
    "BrowArchStraight": ("brow", "brows", "FwBrowsArched", "FwBrowsStraight"),
    "EyesSmallBig": ("eyes", "eyesize", "small", "large"),
    "EyesInOut": ("eyes", "eyes", "FwEyesCloseSet", "FwEyesWideSet"),
    "EyesBackFwd": ("eyes", "eyes", "FwEyesDeepSet", "FwEyesProminent"),
    "EyesSquintWide": ("eyes", "eyes", "FwEyesAlmond", "FwEyesRound"),
    "EyesRollOutIn": ("eyes", "eyes", "FwEyesDownturned", "FwEyesUpturned"),
    "NoseSmallBig": ("nose", "nosesize", "small", "big"),
    "NoseLongShort": ("nose", "nose", "FwNoseLong", "FwNoseShort"),
    "NoseNarrWide": ("nose", "nose", "FwNoseNarrow", "FwNoseWide"),
    "NoseNostrilsNarrWide": ("nose", "nose", "FwNoseNarrow", "FwNoseWide"),
    "NoseBackFwd": ("nose", "nose", "FwNoseFlat", "FwNoseProminent"),
    "NoseConcaveConvex": ("nose", "bridge", "FwBridgeHollow", "FwBridgeCurved"),
    "NoseTipUpDown": ("nose", "tip", "FwTipUpturned", "FwTipDrooping"),
    "MouthWidth": ("mouth", "mouth", "FwMouthSmall", "FwMouthWide"),
    "MouthInOut": ("mouth", "mouth", "FwMouthRecessed", "FwMouthForward"),
    "LipZscale": ("mouth", "lips", "FwLipsThin", "FwLipsFull"),
    "MouthLipThickThinU": ("mouth", "lips", "FwLipsFull", "FwLipsThin"),
    "MouthLipThickThinL": ("mouth", "lips", "FwLipsFull", "FwLipsThin"),
    "MouthCornersDownUp": ("mouth", "corners", "FwCornersDownturned", "FwSmileUpturned"),
    "ChinTaperFlare": ("jaw", "chin", "FwChinDelicate", "FwChinBroad"),
    "ChinPointFlat": ("jaw", "chin", "FwChinPointed", "FwChinSquare"),
    "ChinBackFwd": ("jaw", "chin", "FwChinReceding", "FwChinStrong"),
    "ChinUpDown": ("jaw", "chin", "FwChinShort", "FwChinLong"),
    "JawNarrWide": ("jaw", "jaw", "FwJawNarrow", "FwJawWide"),
    "JawSquareAngle": ("jaw", "jaw", "FwJawSquare", "FwJawRounded"),
}

ATTACH = {"cheekbones": "FwCheekbones", "cheeks": "FwCheeks", "ridge": "FwBrowRidge", "brows": "FwBrows",
          "bridge": "FwBridge", "tip": "FwTip", "lips": "FwLips", "jaw": "FwJaw"}
SIZE = {"eyesize": ("FwEyesLarge", "FwEyesSmall"), "nosesize": ("FwNoseBig", "FwNoseSmall")}
MIN_Z, MILD_Z = 0.5, 0.25   # an adjective from |z| >= 0.5; a region's best from 0.25 when it has none
REGION_ORDER = ("face", "brow", "eyes", "nose", "mouth", "jaw")


def level(z):
    z = abs(z)
    return 0 if z < 1.2 else 1 if z < 2.8 else 2


def face_shape(z):
    """(adjective, score) of the face's outline from the face-wide scores."""
    g = lambda m: z.get(m, 0.0)
    long_ = -g("FaceShortLong")
    upper_w, lower_w = -g("FaceUNarrWide"), -g("FaceLNarrWide")
    width = (upper_w + lower_w) / 2
    full, square, taper = g("Fat"), g("JawSquareAngle"), g("ChinTaperFlare")
    cand = [
        ("FwFaceLong", long_ - max(width, 0)),
        ("FwFaceShort", -long_ - max(width, 0) - max(full, 0)),
        ("FwFaceRound", (width + max(-long_, full)) / 2 - 0.5 * max(square, 0)),
        ("FwFaceSquare", (lower_w + square) / 2),
        ("FwFaceHeart", (upper_w - lower_w) / 2 + 0.5 * max(taper, 0)),
        ("FwFaceWide", width),
        ("FwFaceNarrow", -width),
    ]
    adj, score = max(cand, key=lambda c: c[1])
    if score < 0.6:
        return "FwFaceOval", 1.2
    return adj, score


# Adjectives that read as a contradiction side by side: only the stronger is said.
CONFLICTS = [{"FwChinPointed", "FwChinBroad"}, {"FwChinDelicate", "FwChinSquare"},
             {"FwChinDelicate", "FwChinStrong"}, {"FwNoseProminent", "FwNoseFlat"},
             {"FwMouthWide", "FwMouthSmall"}]


def pick(z):
    """Per slot, its adjectives [(adj, z)], strongest first, one per adjective, no opposites."""
    slots = {}
    for mod, (region, slot, pos, neg) in FEATURES.items():
        v = z.get(mod)
        if v is None or v == 0:
            continue
        adj = pos if v > 0 else neg
        other = neg if v > 0 else pos
        slots.setdefault(slot, []).append((abs(v), adj, other))
    out = {}
    for slot, items in slots.items():
        items.sort(key=lambda t: -t[0])
        chosen = []
        for a, adj, other in items:
            if any(adj == c[0] or other == c[0] for c in chosen):
                continue
            if any(adj in pair and c[0] in pair for c in chosen for pair in CONFLICTS):
                continue
            chosen.append((adj, a))
        out[slot] = chosen
    return out


def clauses(z, brows_overlay=None):
    """{region: [clause]} where a clause is (main template, [(adj, level)], [(template, [(adj, level)])]).

    brows_overlay: the painted eyebrows' thickness adjective (FwBrowsThin / FwBrowsThick), or None.
    """
    s = pick(z)

    def best(slot, n, floor=MIN_Z):
        return [(adj, level(a)) for adj, a in s.get(slot, [])[:n] if a >= floor]

    out = {}
    # The face: its outline, fullness, cheekbones and cheeks.
    shape, score = face_shape(z)
    adjs = [(shape, level(score) if shape != "FwFaceOval" else 1)]
    full = z.get("Fat", 0.0)
    if abs(full) >= 1.0 and shape not in ("FwFaceRound",):
        adjs.append(("FwFaceFull" if full > 0 else "FwFaceGaunt", level(full)))
    atts = []
    plump = shape == "FwFaceRound" or any(a == "FwFaceFull" for a, _ in adjs)
    thin = any(a == "FwFaceGaunt" for a, _ in adjs)
    for slot in ("cheekbones", "cheeks"):
        b = best(slot, 1)
        # Not "round face with hollow cheeks" nor "gaunt face with full cheeks".
        if b and not (b[0][0] == "FwCheeksHollow" and plump) and not (b[0][0] == "FwCheeksFull" and thin):
            atts.append((s[slot][0][1], ATTACH[slot], b))
    atts.sort(key=lambda t: -t[0])
    out["face"] = [("FwFace", adjs, [(t, a) for _, t, a in atts[:2]])]

    # Forehead and brow ridge.
    fh, ridge = best("forehead", 1), best("ridge", 1)
    brow_clauses = []
    if fh or ridge:
        if fh:
            brow_clauses.append(("FwForehead", fh, [("FwBrowRidge", ridge)] if ridge else []))
        else:
            brow_clauses.append(("FwForehead", [], [("FwBrowRidge", ridge)]))
    brows = best("brows", 2)
    if not brow_clauses and not brows:
        # Always something for the brow: its strongest leaning, however mild.
        mild = [(s[k][0][1], k, s[k][0][0]) for k in ("forehead", "ridge", "brows") if s.get(k)]
        if mild and max(mild)[0] >= MILD_Z:
            a, k, adj = max(mild)
            if k == "brows":
                brows = [(adj, level(a))]
            elif k == "forehead":
                brow_clauses.append(("FwForehead", [(adj, level(a))], []))
            else:
                brow_clauses.append(("FwForehead", [], [("FwBrowRidge", [(adj, level(a))])]))
    if brows_overlay:
        brows = [(brows_overlay, 1)] + brows[:1]
    out["brow"] = brow_clauses
    out["brows"] = brows

    # Eyes: their size picks the clause, then two more adjectives.
    size = s.get("eyesize", [])
    tmpl = "FwEyes"
    if size and size[0][1] >= MIN_Z:
        big = size[0][0] == "large"
        tmpl = SIZE["eyesize"][0 if big else 1] + str(level(size[0][1]) + 1)
    adjs = best("eyes", 2)
    if tmpl == "FwEyes" and not adjs:
        adjs = best("eyes", 1, MILD_Z) or [("FwEyesAverage", 1)]
    out["eyes"] = [(tmpl, adjs, [])]

    # Nose: size, then up to three details among shape, bridge and tip.
    size = s.get("nosesize", [])
    tmpl = "FwNose"
    if size and size[0][1] >= MIN_Z:
        big = size[0][0] == "big"
        tmpl = SIZE["nosesize"][0 if big else 1] + str(level(size[0][1]) + 1)
    parts = [(a, "nose", adj) for adj, a in s.get("nose", [])[:2] if a >= MIN_Z]
    parts += [(s[k][0][1], k, s[k][0][0]) for k in ("bridge", "tip") if s.get(k) and s[k][0][1] >= MIN_Z]
    parts.sort(key=lambda t: -t[0])
    parts = parts[:3]
    adjs = [(adj, level(a)) for a, k, adj in parts if k == "nose"]
    atts = [(ATTACH[k], [(adj, level(a))]) for a, k, adj in parts if k != "nose"]
    if tmpl == "FwNose" and not adjs:
        mild = [(adj, level(a)) for adj, a in s.get("nose", [])[:1] if a >= MILD_Z]
        adjs = mild or ([("FwNoseStraight", 1)] if not atts else [])
    out["nose"] = [(tmpl, adjs, atts)]

    # Mouth: width or set, lips, smile or corners.
    parts = [(a, "mouth", adj) for adj, a in s.get("mouth", [])[:1] if a >= MIN_Z]
    parts += [(s[k][0][1], k, s[k][0][0]) for k in ("lips", "corners") if s.get(k) and s[k][0][1] >= MIN_Z]
    if not parts:
        cands = [(s[k][0][1], k, s[k][0][0]) for k in ("mouth", "lips", "corners") if s.get(k)]
        parts = [max(cands)] if cands and max(cands)[0] >= MILD_Z else []
    adjs = [(adj, level(a)) for a, k, adj in parts if k == "mouth"]
    atts = []
    for a, k, adj in parts:
        if k == "lips":
            atts.append(("FwLips", [(adj, level(a))]))
        elif k == "corners":
            atts.append(("FwSmile" if adj == "FwSmileUpturned" else "FwCorners", [(adj, level(a))]))
    if not adjs and not atts:
        adjs = [("FwMouthAverage", 1)]
    out["mouth"] = [("FwMouth", adjs, atts)]

    # Chin and jaw.
    adjs = best("chin", 2)
    jaw = best("jaw", 1)
    if not adjs and not jaw:
        adjs = best("chin", 1, MILD_Z) or [("FwChinAverage", 1)]
    out["jaw"] = [("FwChin", adjs, [("FwJaw", jaw)] if jaw else [])]
    return out


def clause_tokens(c):
    tmpl, adjs, atts = c
    t = ["M:" + tmpl] + ["A:%s:%d" % a for a in adjs]
    for at, aa in atts:
        if aa:
            t += ["T:" + at] + ["A:%s:%d" % a for a in aa]
    return t


def eyes_with_brows(cl, brows):
    tmpl, adjs, atts = cl
    return (tmpl, adjs, atts + ([("FwBrows", brows)] if brows else []))


def tokens(cl, region=None):
    """The token list of a whole face (region None or "face" for the whole-face grid), or of one
    region's grid ("brow", "eyes", "nose", "mouth", "jaw")."""
    if region in ("brow",):
        t = ["S"]
        for c in cl["brow"]:
            t += clause_tokens(c)
        if cl["brows"]:
            t += ["M:FwBrowsMain"] + ["A:%s:%d" % a for a in cl["brows"]]
        return t if len(t) > 1 else []
    if region in ("eyes", "nose", "mouth", "jaw"):
        return ["S"] + clause_tokens(cl[region][0])
    t = ["S"] + clause_tokens(cl["face"][0]) + ["S"]
    for c in cl["brow"]:
        t += clause_tokens(c)
    t += clause_tokens(eyes_with_brows(cl["eyes"][0], cl["brows"]))
    for r in ("nose", "mouth", "jaw"):
        t += clause_tokens(cl[r][0])
    return t


# ---------------------------------------------------------------- previews and headers

def english(tok):
    """An English rendering of tokens (for previews), as ComposeFace does it."""
    eng = dict(STRINGS)
    return compose(tok, eng)


def compose(tok, words):
    """The sentence(s) of tokens with the given {id: text} (the C++ ComposeFace's twin)."""
    sentences = []
    clause = None

    def fill(tmpl, adjs):
        # One level for all ("légèrement fin et saillant") when they share it, else each its own.
        same = len(adjs) >= 2 and len({lv for _, lv in adjs}) == 1
        wrap = lambda lv, s: s if lv == 1 else (words["FwSlightly"] if lv == 0 else words["FwVery"]) % s
        items = [words[a] if same else wrap(lv, words[a]) for a, lv in adjs]
        if len(items) >= 2:
            joined = ", ".join(items[:-2] + [words["FwAnd"] % (items[-2], items[-1])])
        else:
            joined = items[0] if items else ""
        if same:
            joined = wrap(adjs[0][1], joined)
        return tidy(words[tmpl] % joined)

    def flush():
        nonlocal clause
        if clause:
            main, adjs, atts = clause
            text = fill(main, adjs)
            for i, (at, aa) in enumerate(atts):
                text += (" " if i == 0 else ", ") + fill(at, aa)
            sentences[-1].append(tidy(text))
        clause = None

    for t in tok:
        k, _, rest = t.partition(":")
        if k == "S":
            flush()
            sentences.append([])
        elif k == "M":
            flush()
            clause = (rest, [], [])
        elif k == "T":
            clause[2].append((rest, []))
        elif k == "A":
            adj, lv = rest.split(":")
            (clause[2][-1][1] if clause[2] else clause[1]).append((adj, int(lv)))
    flush()
    out = []
    for s in sentences:
        if not s:
            continue
        text = words["FwClauseSep"].join(s)
        out.append(text[:1].upper() + text[1:] + words["FwSentenceEnd"])
    return " ".join(out)


def tidy(s):
    while "  " in s:
        s = s.replace("  ", " ")
    s = s.strip()
    while s.endswith(",") or s.endswith("、") or s.endswith("，"):
        s = s[:-1].rstrip()
    return s.replace(" ,", ",")


def header_lines(name, rows):
    """C++ lines: a token array kName[] of every row's tokens (rows: list of token lists); returns
    (lines, [(start, count)])."""
    kinds = {"S": 0, "M": 1, "T": 2, "A": 3}
    lines = ["inline const FaceToken %s[] = {" % name]
    spans, at, seen = [], 0, {}
    for tok in rows:
        key = tuple(tok)
        if key in seen:
            spans.append(seen[key])
            continue
        for t in tok:
            parts = t.split(":")
            k = kinds[parts[0]]
            sid = "Str::" + parts[1] if len(parts) > 1 else "Str::FwSlightly"
            lv = int(parts[2]) if len(parts) > 2 else 0
            lines.append("    {%d, %s, %d}," % (k, sid, lv))
        seen[key] = (at, len(tok))
        spans.append((at, len(tok)))
        at += len(tok)
    lines.append("};")
    return lines, spans
