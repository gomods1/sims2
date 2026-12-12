#include "cas_words.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

#include "../game/game_strings.h"
#include "../util/log.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "cas_families_data.h"
#include "cas_heads_data.h"
#include "cas_pets_data.h"
#include "cas_words_data.h"

namespace cas {
namespace {

constexpr uint32_t kFaceTemplate = 0xAC598EAC;
constexpr uint32_t kFaceModifier = 0x0C93E3DE;
constexpr uint32_t kFaceArchetype = 0x8C93E35C;

const std::unordered_map<std::string, Str>& Words() {
    static std::unordered_map<std::string, Str> words = [] {
        std::unordered_map<std::string, Str> m;
        for (const Word& w : kWords) m.emplace(w.key, w.id);
        return m;
    }();
    return words;
}

bool IsColour(Str id) {
    switch (id) {
    case Str::CasDark: case Str::CasLight: case Str::CasBlack: case Str::CasWhite: case Str::CasGrey:
    case Str::CasBrown: case Str::CasRed: case Str::CasBlue: case Str::CasNavy: case Str::CasAqua:
    case Str::CasGreen: case Str::CasYellow: case Str::CasOrange: case Str::CasPink: case Str::CasPurple:
    case Str::CasBeige: case Str::CasGold: case Str::CasSilver:
        return true;
    default:
        return false;
    }
}

bool IsHeadwear(Str id) {
    switch (id) {
    case Str::CasHat: case Str::CasCap: case Str::CasBeanie: case Str::CasBucketHat: case Str::CasFedora:
    case Str::CasCowboy: case Str::CasBeret: case Str::CasHelmet: case Str::CasWitch: case Str::CasBandana:
    case Str::CasHeadband: case Str::CasEarmuffs: case Str::CasHood:
        return true;
    default:
        return false;
    }
}

// The vocabulary's words covering most letters of `s`, then the fewest words.
void Segment(const std::string& s, std::vector<Str>* out) {
    const auto& words = Words();
    struct Best {
        bool set = false;
        int uncovered = 0, count = 0;
        std::vector<Str> ids;
    };
    std::vector<Best> best(s.size() + 1);
    best[0].set = true;
    auto better = [](const Best& a, int u, int c) { return !a.set || u < a.uncovered || (u == a.uncovered && c < a.count); };
    for (size_t i = 0; i < s.size(); i++) {
        if (!best[i].set) continue;
        Best cur = best[i];
        if (better(best[i + 1], cur.uncovered + 1, cur.count)) {
            best[i + 1] = cur;
            best[i + 1].uncovered++;
        }
        for (size_t j = i + 2; j <= s.size(); j++) {
            auto w = words.find(s.substr(i, j - i));
            if (w == words.end()) continue;
            if (better(best[j], cur.uncovered, cur.count + 1)) {
                best[j] = cur;
                best[j].count++;
                best[j].ids.push_back(w->second);
            }
        }
    }
    for (Str id : best[s.size()].ids) out->push_back(id);
}

bool Skipped(const std::string& piece) {
    if (piece == "clone" || piece.rfind("alpha", 0) == 0 || piece.rfind("untagged", 0) == 0) return true;
    if (piece.size() >= 2 && piece[0] == 's' && isdigit((unsigned char)piece[1])) return true;
    if (piece.rfind("ep", 0) == 0 && piece.size() > 2 && isdigit((unsigned char)piece[2])) return true;
    for (char c : piece)
        if (!isdigit((unsigned char)c)) return false;
    return true;
}

// An internal name ("CASIE_afhairshortgel_black") as vocabulary words, each once.
std::vector<Str> NameWords(std::string name) {
    for (char& c : name) c = (char)tolower((unsigned char)c);
    if (name.rfind("casie_", 0) == 0) name = name.substr(6);
    // Age, gender and the part ("af" "hair"): the screen already says those. Pets start with d
    // (small dog), l (large dog) or f (cat) and "u", and have ears ("duearsflop", "duearffl").
    static const char* const kParts[] = {"accessory", "bottom", "hair", "body", "face", "tail", "top", "acc", "fac"};
    static const char* const kPetParts[] = {"earf", "ears", "ear"};
    if (name.size() > 2 && strchr("abcetpyuldfw", name[0]) && strchr("fmu", name[1])) {
        bool cut = false;
        for (const char* part : kParts)
            if (!cut && name.compare(2, strlen(part), part) == 0) {
                name = name.substr(2 + strlen(part));
                cut = true;
            }
        if (!cut && strchr("dlf", name[0]) && name[1] == 'u')
            for (const char* part : kPetParts)
                if (!cut && name.compare(2, strlen(part), part) == 0) {
                    name = name.substr(2 + strlen(part));
                    cut = true;
                }
    }
    std::vector<Str> ids;
    std::string piece;
    auto flush = [&] {
        if (piece.size() > 3 && piece.rfind("acc", 0) == 0) piece = piece.substr(3);  // a pet's fur accessory
        bool whole = false;
        for (const Word& w : kPieces)
            if (piece == w.key) ids.push_back(w.id), whole = true;
        if (!whole && !piece.empty() && !Skipped(piece)) Segment(piece, &ids);
        piece.clear();
    };
    for (char c : name) {
        if (c == '_' || c == ' ' || c == '-') flush();
        else piece += c;
    }
    flush();
    std::vector<Str> unique;
    for (Str id : ids) {
        bool seen = false;
        for (Str u : unique) seen |= u == id;
        if (!seen) unique.push_back(id);
    }
    return unique;
}

// The number a GUID-like colour id starts with ("00000003-0000-..." -> 3).
int ToneNumber(const std::string& guid) {
    if (guid.size() < 8 || guid.compare(8, 28, "-0000-0000-0000-000000000000") != 0) return 0;
    return (int)strtoul(guid.substr(0, 8).c_str(), nullptr, 16);
}

// The game's phrase for a hair colour: the turn-ons' "Cheveux noirs" (UIText STR# 0xe1).
std::string HairWords(int tone) {
    static const int kPhrase[] = {-1, 17, 16, 14, 15, 19, 18};  // black, brown, blond, red, grey, other
    return tone >= 1 && tone <= 6 ? game::GameString("UIText.package", 0xe1, kPhrase[tone]) : "";
}

std::string Labeled(const std::string& label, const std::string& value) {
    if (value.empty()) return "";
    return label.empty() ? value : util::Format(S(Str::LabelValue), label.c_str(), value.c_str());
}

// An eye colour by its overlays' family (uuface_eye_dkbrown...): Create a Sim's name, CAS STR# 0x87.
std::string EyeWords(const std::string& family) {
    static const std::pair<const char*, int> kEyes[] = {
        {"32dee745", 12}, {"2d6839c5", 13}, {"0758508c", 14}, {"51c4a750", 15}, {"e43f3360", 16}};
    for (const auto& e : kEyes)
        if (family.rfind(e.first, 0) == 0) return game::GameString("CAS.package", 0x87, e.second);
    return "";
}

const Family* FindFamily(const std::string& family);
const HairPhrases* FindHair(uint32_t group, uint32_t instance);
Str NamedBetter(Str id);
std::vector<Str> NameWords(std::string name);

// A ready-made head's own traits (tools/cas_heads.py), or null.
const Head* FindHead(uint32_t group, uint32_t instance) {
    size_t lo = 0, hi = std::size(kHeads);
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        const Head& h = kHeads[mid];
        if (h.group < group || (h.group == group && h.instance < instance)) lo = mid + 1;
        else hi = mid;
    }
    if (lo < std::size(kHeads) && kHeads[lo].group == group && kHeads[lo].instance == instance) return &kHeads[lo];
    return nullptr;
}

// The first word of an internal name that is not a colour ("uuface_lip_redbrown": lipstick);
// "makeup" only when nothing more precise follows ("makeupcheeksbrown": blush).
std::string KindWord(const std::string& name) {
    Str kind = Str::CasColourLabel;
    bool found = false;
    for (Str id : NameWords(name)) {
        if (IsColour(id)) continue;
        if (!found || kind == Str::CasMakeup) kind = id;
        if (found) break;
        found = true;
        if (id != Str::CasMakeup) break;
    }
    return found ? std::string(S(kind)) : "";
}

// The first letter of a UTF-8 text in upper case (ASCII, Latin-1 accented letters, Cyrillic).
std::string CapitalizeFirst(std::string s) {
    if (s.empty()) return s;
    unsigned char c0 = (unsigned char)s[0];
    if (c0 < 0x80) {
        s[0] = (char)toupper(c0);
    } else if (s.size() > 1) {
        unsigned char c1 = (unsigned char)s[1];
        if (c0 == 0xC3 && c1 >= 0xA0 && c1 <= 0xBE && c1 != 0xB7) s[1] = (char)(c1 - 0x20);
        else if (c0 == 0xD0 && c1 >= 0xB0 && c1 <= 0xBF) s[1] = (char)(c1 - 0x20);
        else if (c0 == 0xD1 && c1 >= 0x80 && c1 <= 0x8F) s[0] = (char)0xD0, s[1] = (char)(c1 + 0x20);
    }
    return s;
}

// A face's tokens (tools/cas_face_words.py) as sentences: each clause its template filled with
// its adjectives ("slightly %s" / "very %s" around each, two joined by "%s and %s"), its
// attachments after a space then ", ", the clauses of a sentence joined by FwClauseSep, each
// sentence capitalised and ended by FwSentenceEnd.
std::string ComposeFace(const FaceToken* t, int n) {
    auto tidy = [](std::string s) {
        for (size_t p; (p = s.find("  ")) != std::string::npos;) s.erase(p, 1);
        for (size_t p; (p = s.find(" ,")) != std::string::npos;) s.erase(p, 1);
        while (!s.empty() && (s.back() == ' ' || s.back() == ',')) s.pop_back();
        while (!s.empty() && s.front() == ' ') s.erase(0, 1);
        return s;
    };
    auto wrap = [](int level, const std::string& s) {
        return level == 1 ? s : util::Format(S(level == 0 ? Str::FwSlightly : Str::FwVery), s.c_str());
    };
    auto fill = [&](Str tmpl, const std::vector<const FaceToken*>& adjs) {
        // One level for all ("légèrement fin et saillant") when they share it, else each its own.
        bool same = adjs.size() >= 2;
        for (const FaceToken* a : adjs) same = same && a->level == adjs[0]->level;
        std::vector<std::string> items;
        for (const FaceToken* a : adjs) items.push_back(same ? std::string(S(a->id)) : wrap(a->level, S(a->id)));
        std::string joined;
        if (items.size() >= 2) {
            for (size_t i = 0; i + 2 < items.size(); i++) joined += items[i] + ", ";
            joined += util::Format(S(Str::FwAnd), items[items.size() - 2].c_str(), items.back().c_str());
        } else if (!items.empty()) {
            joined = items[0];
        }
        if (same) joined = wrap(adjs[0]->level, joined);
        return tidy(util::Format(S(tmpl), joined.c_str()));
    };
    std::vector<std::vector<std::string>> sentences;
    struct Part {
        Str tmpl;
        std::vector<const FaceToken*> adjs;
    };
    std::vector<Part> clause;  // the main template, then its attachments
    auto flush = [&] {
        if (clause.empty()) return;
        std::string text = fill(clause[0].tmpl, clause[0].adjs);
        for (size_t i = 1; i < clause.size(); i++) {
            if (clause[i].adjs.empty()) continue;
            text += (i == 1 ? " " : ", ") + fill(clause[i].tmpl, clause[i].adjs);
        }
        if (sentences.empty()) sentences.emplace_back();
        sentences.back().push_back(tidy(text));
        clause.clear();
    };
    for (int i = 0; i < n; i++) {
        const FaceToken& k = t[i];
        if (k.kind == 0) {
            flush();
            sentences.emplace_back();
        } else if (k.kind == 1) {
            flush();
            clause.push_back({k.id, {}});
        } else if (k.kind == 2) {
            if (!clause.empty()) clause.push_back({k.id, {}});
        } else if (!clause.empty()) {
            clause.back().adjs.push_back(&k);
        }
    }
    flush();
    std::string out;
    for (const auto& s : sentences) {
        if (s.empty()) continue;
        std::string text;
        for (const std::string& c : s) text += (text.empty() ? "" : S(Str::FwClauseSep)) + c;
        if (!out.empty()) out += " ";
        out += CapitalizeFirst(text) + S(Str::FwSentenceEnd);
    }
    return out;
}

// What makes a ready-made head itself (the player, 2026-12-07 and 12-08: six heads sounded
// alike, then "a well-written novel"): its face told in sentences (ComposeFace, the painted
// eyebrows within), then the beard and makeup painted on it, glasses or a moustache it wears,
// then "coiffure : <its hair's shape>".
void HeadTraits(const Head& h, std::vector<std::string>* parts) {
    auto each = [](const char* list, auto fn) {
        std::string item;
        for (const char* c = list;; c++) {
            if (*c == ' ' || *c == 0) {
                if (!item.empty()) fn(item);
                item.clear();
                if (*c == 0) break;
            } else {
                item += *c;
            }
        }
    };
    // Texture overlays by family: eyebrows and beards by their shape (the first phrase: the
    // thickness or the kind), the mesh accessories (glasses, a moustache), then makeup by its
    // kind ("rouge à lèvres", its colour left out); the hair style last, before its colour.
    std::vector<std::string> makeup;
    each(h.overlays, [&](const std::string& fam) {
        const Family* f = FindFamily(fam);
        if (!f) return;
        if (f->count > 0) parts->push_back(S(f->phrases[0]));
        else makeup.push_back(KindWord(f->name));
    });
    each(h.accessories, [&](const std::string& mesh) { parts->push_back(KindWord(mesh)); });
    for (const std::string& m : makeup) parts->push_back(m);
    if (h.hairGroup) {
        std::string style;
        auto add = [&](const std::string& s) {
            if (s.empty()) return;
            if (!style.empty()) style += ", ";
            style += s;
        };
        std::vector<Str> ids = NameWords(game::CasPropertySet(0xEBCF3E27, h.hairGroup, h.hairInstance)["name"]);
        // The headwear's kind ("chapeau de cow-boy"), not also "chapeau" (as HairLine).
        bool kind = false;
        for (Str id : ids) kind |= IsHeadwear(id) && id != Str::CasHat && id != Str::CasHeadband;
        for (Str id : ids)
            if (IsHeadwear(id) && !(kind && (id == Str::CasHat || id == Str::CasHeadband))) add(S(id));
        int n = 0;
        if (const HairPhrases* hp = FindHair(h.hairGroup, h.hairInstance)) {
            for (int i = hp->headwear; i < hp->headwear + hp->hair && n < 2; i++, n++) add(S(NamedBetter(hp->ids[i])));
        } else {
            for (Str id : ids)
                if (!IsColour(id) && !IsHeadwear(id) && n < 2) add(S(id)), n++;
        }
        if (!style.empty()) parts->push_back(Labeled(S(Str::CasHeadHairStyle), style));
    }
}

// A face template (the heads grid): what sets it apart (HeadTraits), then hair, eyes and skin,
// in the game's words where it has them.
std::string FaceTemplate(std::map<std::string, std::string>& p, uint32_t group, uint32_t instance) {
    std::vector<std::string> parts;
    std::string face;
    if (const Head* h = FindHead(group, instance)) {
        face = ComposeFace(kHeadTokens + h->start, h->count);
        HeadTraits(*h, &parts);
    }
    std::vector<std::string> unique;
    for (const std::string& s : parts) {
        bool seen = s.empty();
        for (const std::string& u : unique) seen |= u == s;
        if (!seen) unique.push_back(s);
    }
    parts = unique;
    std::string hair = HairWords(ToneNumber(p["haircolor"]));
    if (!hair.empty()) parts.push_back(hair);
    std::string eyes = EyeWords(p["eyecolor"]);
    if (!eyes.empty()) parts.push_back(Labeled(game::GameString("eCAS.package", 1, 23), eyes));
    static const Str kSkin[] = {Str::LookSkinLight, Str::LookSkinMedium, Str::LookSkinMediumDark, Str::LookSkinDark};
    int skin = ToneNumber(p["skincolor"]);
    if (skin >= 1 && skin <= 4) parts.push_back(Labeled(game::GameString("CAS.package", 0x85, 7), S(kSkin[skin - 1])));
    std::string out;
    for (const std::string& s : parts) {
        if (s.empty()) continue;
        if (!out.empty()) out += ", ";
        out += s;
    }
    // The face's sentences first, then the rest as its own sentence ("Rouge à lèvres, coiffure :
    // au menton, Cheveux châtains, ...").
    if (!face.empty()) out = out.empty() ? face : face + " " + CapitalizeFirst(out);
    return out;
}

// An item's words from its internal name: the style first, then its colour apart (the player:
// colour and shape kept apart, then said together): "épais, couleur : noir". A hair's colour is
// its tone's phrase.
// A hair style's phrases from its mesh and the headwear sold with it (tools/cas_hair.py), or null.
const HairPhrases* FindHair(uint32_t group, uint32_t instance) {
    size_t lo = 0, hi = std::size(kHairShapes);
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        const HairShape& h = kHairShapes[mid];
        if (h.group < group || (h.group == group && h.instance < instance)) lo = mid + 1;
        else hi = mid;
    }
    if (lo < std::size(kHairShapes) && kHairShapes[lo].group == group && kHairShapes[lo].instance == instance)
        return &kHairPhrases[kHairShapes[lo].phrases];
    return nullptr;
}

bool IsLength(Str id) {
    switch (id) {
    case Str::CasShort: case Str::CasLong: case Str::CasMediumLength: case Str::CasHairChinLength:
    case Str::CasHairShoulderLength: case Str::CasHairVeryLong: case Str::CasHairCloseToHead:
    case Str::CasHairShortFront: case Str::CasHairLongerBack:
        return true;
    default:
        return false;
    }
}

bool IsHeadwearDetail(Str id) {
    switch (id) {
    case Str::CasStraw: case Str::CasClassic: case Str::CasLeather: case Str::CasCamo: case Str::CasPattern:
    case Str::CasStriped: case Str::CasFloral: case Str::CasPlaid: case Str::CasLogo: case Str::CasTweed:
    case Str::CasBarrette: case Str::CasScarf:
        return true;
    default:
        return false;
    }
}

// A measured phrase the name's own word says better ("mohawk" for a strip, "pigtails" for two bunches).
Str NamedBetter(Str id) {
    switch (id) {
    case Str::CasHairLongStrip: return Str::CasMohawk;
    case Str::CasHairTwoBunches: return Str::CasPigtails;
    case Str::CasHairTiedBack: return Str::CasPonytail;
    default: return id;
    }
}


// Spaces collapsed and trimmed (a template's empty slots leave doubles), a space before a comma gone.
std::string Tidy(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
        if (c == ',' && !out.empty() && out.back() == ' ') out.pop_back();
        out += c;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

// A sentence's end: the language's full stop (。 in Chinese and Japanese), unless one is there.
std::string Sentence(const std::string& s) {
    std::string t = CapitalizeFirst(Tidy(s));
    if (t.empty()) return t;
    std::string stop = S(Str::CasHairStop);
    if (t.size() >= stop.size() && t.compare(t.size() - stop.size(), stop.size(), stop) == 0) return t;
    return t + stop;
}

// How a measured hair phrase enters the description: the opening sentence's predicate (the cut's
// length or how the hair is gathered), an adjective of the hair (its texture), or a clause.
enum class HairRole { Length, Gathered, Adjective, Clause, Silent };

HairRole RoleOf(Str id) {
    switch (id) {
    case Str::CasShort: case Str::CasLong: case Str::CasMediumLength: case Str::CasHairChinLength:
    case Str::CasHairShoulderLength: case Str::CasHairVeryLong: case Str::CasHairCloseToHead:
    case Str::CasHairShortFront:
        return HairRole::Length;
    case Str::CasPonytail: case Str::CasHairLowBun: case Str::CasHairTwoSideBuns: case Str::CasHairTwoBunches:
    case Str::CasHairTiedBack: case Str::CasHairTiedHigh:
        return HairRole::Gathered;
    case Str::CasHairCurly: case Str::CasHairWavy: case Str::CasHairFrizzy:
        return HairRole::Adjective;
    case Str::CasHairLongerBack:
        return HairRole::Silent;  // said with "short in front"
    default:
        return HairRole::Clause;
    }
}

// A trait's sentence piece (the trait's own id is its short name, said in the Sim's looks).
Str PieceOf(Str id) {
    switch (id) {
    case Str::CasShort: return Str::CasHairPShort;
    case Str::CasHairCloseToHead: return Str::CasHairPClose;
    case Str::CasHairChinLength: return Str::CasHairPChin;
    case Str::CasHairShoulderLength: return Str::CasHairPShoulders;
    case Str::CasLong: case Str::CasMediumLength: return Str::CasHairPLong;
    case Str::CasHairVeryLong: return Str::CasHairPVeryLong;
    case Str::CasHairShortFront: return Str::CasHairPMullet;
    case Str::CasPonytail: return Str::CasHairPPonytail;
    case Str::CasHairLowBun: return Str::CasHairPLowBun;
    case Str::CasHairTwoSideBuns: return Str::CasHairPSideBuns;
    case Str::CasHairTwoBunches: return Str::CasHairPBunches;
    case Str::CasHairTiedBack: return Str::CasHairPTiedBack;
    case Str::CasHairTiedHigh: return Str::CasHairPTiedHigh;
    case Str::CasBangs: return Str::CasHairCFringe;
    case Str::CasHairFramesFace: return Str::CasHairCFrame;
    case Str::CasHairNapeClear: return Str::CasHairCNape;
    case Str::CasHairAsymmetric: return Str::CasHairCAsym;
    case Str::CasHairOverEars: return Str::CasHairCOverEars;
    case Str::CasHairEarsShowing: return Str::CasHairCEarsFree;
    case Str::CasHairPiledHigh: return Str::CasHairCPiled;
    case Str::CasHairVoluminous: return Str::CasHairCVolume;
    case Str::CasHairLongStrip: return Str::CasHairCStrip;
    case Str::CasHairSeveralTones: return Str::CasHairCTones;
    case Str::CasHairDreads: return Str::CasHairCDreads;
    case Str::CasHairBraided: return Str::CasHairCBraided;
    default: return id;
    }
}

// The lengths hanging below what is gathered ("the lengths fall down the back").
Str LengthBelow(Str id) {
    switch (id) {
    case Str::CasHairShoulderLength: return Str::CasHairCLenShoulders;
    case Str::CasLong: case Str::CasMediumLength: return Str::CasHairCLenBack;
    case Str::CasHairVeryLong: return Str::CasHairCLenFarBack;
    default: return Str::Count;
    }
}

Str ToneAdjective(int tone) {
    static const Str kTone[] = {Str::CasHairAdjBlack, Str::CasHairAdjBrown, Str::CasHairAdjBlond,
                                Str::CasHairAdjRed, Str::CasHairAdjGrey};
    return tone >= 1 && tone <= 5 ? kTone[tone - 1] : Str::Count;
}

bool IsHairClip(Str id) {
    return id == Str::CasHairClipBack || id == Str::CasHairClipSide || id == Str::CasHairClipTop;
}

// A hair style with its measured shape, as prose: the overall impression first ("Des cheveux roux
// ondulés qui tombent jusqu'aux épaules."), then the details in one sentence ("Une frange couvre le
// front, des mèches encadrent le visage et la nuque reste dégagée."), then what is worn on the head
// (its kind and the name's other words, its shape, details and colours). A hat's name says "hat" and
// its kind ("hatcowboy", "hatfedoraband"): the kind alone, and a band is the hat's.
std::string HairLine(const std::vector<Str>& ids, const HairPhrases& h, const std::string& hairtone) {
    // The hair.
    Str length = Str::Count, gathered = Str::Count, texture = Str::Count;
    std::vector<Str> clauses;
    auto addClause = [&](Str id) {
        for (Str s : clauses)
            if (s == id) return;
        clauses.push_back(id);
    };
    for (int i = h.headwear; i < h.headwear + h.hair; i++) {
        Str id = h.ids[i];
        switch (RoleOf(id)) {
        case HairRole::Length: if (length == Str::Count) length = id; break;
        case HairRole::Gathered: if (gathered == Str::Count) gathered = id; break;
        case HairRole::Adjective: if (texture == Str::Count) texture = id; break;
        case HairRole::Clause: addClause(PieceOf(id)); break;
        case HairRole::Silent: break;
        }
    }
    std::string out;
    if (h.hair > 0) {
        Str predicate = gathered != Str::Count ? PieceOf(gathered) : length != Str::Count ? PieceOf(length) : Str::Count;
        if (gathered != Str::Count && LengthBelow(length) != Str::Count)
            clauses.insert(clauses.begin(), LengthBelow(length));
        Str tone = ToneAdjective(ToneNumber(hairtone));
        out = Sentence(util::Format(S(Str::CasHairOpen), tone != Str::Count ? S(tone) : "",
                                    texture != Str::Count ? S(texture) : "",
                                    predicate != Str::Count ? S(predicate) : ""));
        std::string details;
        for (size_t i = 0; i < clauses.size(); i++) {
            if (i > 0) details += i + 1 == clauses.size() ? S(Str::CasHairAnd) : S(Str::CasHairComma);
            details += S(clauses[i]);
        }
        if (!details.empty()) out += " " + Sentence(details);
        if (ToneNumber(hairtone) == 6 || (tone == Str::Count && ToneNumber(hairtone) != 0)) {
            std::string words = HairWords(ToneNumber(hairtone));
            if (!words.empty()) out += " " + Sentence(words);
        }
    }

    // What is worn on the head.
    std::vector<std::string> parts;
    std::vector<Str> said;
    auto say = [&](Str id) {
        for (Str s : said)
            if (s == id) return false;
        said.push_back(id);
        parts.push_back(S(id));
        return true;
    };
    bool headwear = h.headwear > 0;
    bool kind = false, clip = false;
    for (Str id : ids) {
        headwear |= IsHeadwear(id);
        kind |= IsHeadwear(id) && id != Str::CasHat && id != Str::CasHeadband;
    }
    for (int i = 0; i < h.headwear; i++) clip |= IsHairClip(h.ids[i]);
    if (headwear) {
        for (Str id : ids)
            if (IsHeadwear(id) && !(kind && (id == Str::CasHat || id == Str::CasHeadband))) say(id);
        // A headwear set's other words are the headwear's (its hair words are often codes cut
        // wrong: "updome", "redclip"): only its material and pattern; a clip's place says it.
        int extra = 0;
        for (Str id : ids) {
            if (IsColour(id) || IsHeadwear(id) || !IsHeadwearDetail(id) || extra >= 2) continue;
            if (clip && id == Str::CasBarrette) continue;
            extra += say(id);
        }
        std::string colours;
        for (int i = 0; i < h.headwear; i++) {
            if (IsColour(h.ids[i])) colours += (colours.empty() ? "" : " ") + std::string(S(h.ids[i]));
            else say(h.ids[i]);
        }
        if (!colours.empty()) parts.push_back(Labeled(S(Str::CasColourLabel), colours));
    }
    if (!parts.empty()) {
        std::string list;
        for (const std::string& s : parts) list += (list.empty() ? "" : ", ") + s;
        out += (out.empty() ? "" : " ") + Sentence(util::Format(S(Str::CasHairWearing), list.c_str()));
    }
    if (out.empty()) out = Sentence(HairWords(ToneNumber(hairtone)));
    return out;
}

// A garment's cut, pattern and colours from its mesh and texture (tools/cas_clothes.py), or null.
const ClothesPhrases* FindClothes(uint32_t group, uint32_t instance) {
    size_t lo = 0, hi = std::size(kClothesShapes);
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        const ClothesShape& c = kClothesShapes[mid];
        if (c.group < group || (c.group == group && c.instance < instance)) lo = mid + 1;
        else hi = mid;
    }
    if (lo < std::size(kClothesShapes) && kClothesShapes[lo].group == group && kClothesShapes[lo].instance == instance)
        return &kClothesPhrases[kClothesShapes[lo].phrases];
    return nullptr;
}

bool IsClothColour(Str id) { return id >= Str::CasClothColBlack && id <= Str::CasClothColPink; }

bool IsClothLabel(Str id) {
    return id == Str::CasClothTopPart || id == Str::CasClothBottomPart || id == Str::CasClothFront || id == Str::CasClothBack;
}

// A garment: the name's style words (t-shirt, polo...; its colour words left to the texture's),
// then the cut, then the pattern and "couleur : bleu, noir". "haut :", "bas :", "devant :" and
// "dos :" start a sentence of their own (the player asked for clearer separators, 2026-12-07):
// "robe, manches longues, jupe longue. haut : à motifs, couleur : vert, blanc. bas : couleur : blanc".
std::string ClothesLine(const std::vector<Str>& ids, const ClothesPhrases& c) {
    bool texColours = false;
    for (int i = 0; i < c.count; i++) texColours |= IsClothColour(c.ids[i]);
    std::string out, colours;
    bool afterLabel = false;
    // a phrase said once per sentence: the name's words and the shape's both gave "sans manches"
    // ("sin mangas, camisa, sin mangas", heard 2026-12-12)
    std::set<std::string> said;
    auto add = [&](const std::string& s) {
        if (s.empty() || !said.insert(s).second) return;
        if (!out.empty()) out += afterLabel ? " " : ", ";
        out += s;
        afterLabel = false;
    };
    auto flush = [&] {
        if (colours.empty()) return;
        add(afterLabel ? colours : Labeled(S(Str::CasColourLabel), colours));  // not "bas : couleur : blanc"
        colours.clear();
    };
    std::string nameColours;
    for (Str id : ids) {
        if (!IsColour(id)) add(S(id));
        else if (!texColours) nameColours += (nameColours.empty() ? "" : ", ") + std::string(S(id));
    }
    for (int i = 0; i < c.count; i++) {
        Str id = c.ids[i];
        if (IsClothColour(id)) {
            colours += (colours.empty() ? "" : ", ") + std::string(S(id));
            continue;
        }
        flush();
        if (IsClothLabel(id)) {
            if (!out.empty()) out += ". ";
            out += S(id);
            afterLabel = true;
            said.clear();
            continue;
        }
        add(S(id));
    }
    flush();
    if (!nameColours.empty()) add(Labeled(S(Str::CasColourLabel), nameColours));
    return out;
}

std::string NameLine(const std::string& name, bool hair, const std::string& hairtone, uint32_t group = 0,
                     uint32_t instance = 0) {
    if (name.empty()) return "";
    std::vector<Str> ids = NameWords(name);
    if (hair)
        if (const HairPhrases* h = FindHair(group, instance)) return HairLine(ids, *h, hairtone);
    if (!hair)
        if (const ClothesPhrases* c = FindClothes(group, instance)) return ClothesLine(ids, *c);
    bool headwear = false;
    for (Str id : ids) headwear |= IsHeadwear(id);
    std::vector<std::string> parts;
    std::string colours;
    for (Str id : ids) {
        if (!IsColour(id)) parts.push_back(S(id));
        else if (!(hair && !headwear)) colours += (colours.empty() ? "" : " ") + std::string(S(id));
    }
    if (!colours.empty()) parts.push_back(parts.empty() ? colours : Labeled(S(Str::CasColourLabel), colours));
    if (hair) {
        std::string tone = HairWords(ToneNumber(hairtone));
        if (!tone.empty()) parts.push_back(tone);
    }
    std::string out;
    for (const std::string& s : parts) {
        if (!out.empty()) out += ", ";
        out += s;
    }
    return out;
}

// A makeup, glasses or jewelry family's phrases from its textures and mesh (tools/cas_makeup.py),
// or null.
const MakeupPhrases* FindMakeup(const std::string& family) {
    std::string f = family;
    for (char& c : f) c = (char)tolower((unsigned char)c);
    size_t lo = 0, hi = std::size(kMakeup);
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (strcmp(kMakeup[mid].family, f.c_str()) < 0) lo = mid + 1;
        else hi = mid;
    }
    if (lo < std::size(kMakeup) && f == kMakeup[lo].family) return &kMakeupPhrases[kMakeup[lo].phrases];
    return nullptr;
}

// Makeup, glasses or jewelry: "rouge foncé, pailleté"; "lunettes de soleil, verres ronds, monture
// fine. monture : noir. verres : vert"; "boucle d'oreille, créole, à gauche, couleur or". A shade
// ("%s foncé") takes the colour after it; "monture :", "verres :" and "pierre :" start a sentence
// of their own, as the clothes' "haut :" do.
std::string MakeupLine(const MakeupPhrases& m) {
    std::string out;
    bool afterLabel = false;
    Str shade = Str::CasMakeShadeLight;
    bool shaded = false;
    for (int i = 0; i < m.count; i++) {
        Str id = m.ids[i];
        if (id == Str::CasMakeShadeLight || id == Str::CasMakeShadeDark) {
            shade = id;
            shaded = true;
            continue;
        }
        std::string s = shaded ? util::Format(S(shade), S(id)) : std::string(S(id));
        shaded = false;
        if (id == Str::CasGlassFrameLabel || id == Str::CasGlassLensLabel || id == Str::CasJewStoneLabel) {
            if (!out.empty()) out += ". ";
            out += s;
            afterLabel = true;
            continue;
        }
        if (!out.empty()) out += afterLabel ? " " : ", ";
        out += s;
        afterLabel = false;
    }
    return out;
}

// A family GUID's entry (cas_families_data.h), null when not known.
const Family* FindFamily(const std::string& family) {
    std::string f = family;
    for (char& c : f) c = (char)tolower((unsigned char)c);
    for (const Family& e : kFamilies)
        if (f == e.family) return &e;
    return nullptr;
}

// A Create a Pet choice by its family GUID (tools/cas_pets.py): "bones, colour: black",
// "sock, front left", "dark brown"; empty when the family is no pet's.
std::string PetLine(const std::string& family) {
    std::string f = family;
    for (char& c : f) c = (char)tolower((unsigned char)c);
    size_t lo = 0, hi = std::size(kPetLooks);
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (strcmp(kPetLooks[mid].family, f.c_str()) < 0) lo = mid + 1;
        else hi = mid;
    }
    if (lo >= std::size(kPetLooks) || f != kPetLooks[lo].family) return "";
    const PetLook& p = kPetLooks[lo];
    std::string styles, colours;
    for (int i = 0; i < p.styles; i++) styles += (i ? ", " : "") + std::string(S(p.ids[i]));
    for (int i = 0; i < p.colours; i++) colours += (i ? ", " : "") + std::string(S(p.ids[p.styles + i]));
    if (colours.empty()) return styles;
    if (styles.empty()) return colours;
    return styles + ", " + Labeled(S(Str::CasColourLabel), colours);
}

}  // namespace

int ArchetypeRegion(const std::vector<std::string>& constants) {
    static const char kMask[] = "kCAFArchetypeRegionMask=";
    for (const std::string& c : constants) {
        if (c.rfind(kMask, 0) != 0) continue;
        std::string mask = c.substr(sizeof kMask - 1);
        for (char& ch : mask) ch = (char)tolower((unsigned char)ch);
        if (mask.empty()) return 0;  // the whole face
        if (mask.rfind("brow", 0) == 0) return 1;  // a pet's "brow;eyes" too
        if (mask.rfind("eyes", 0) == 0) return 2;
        if (mask.rfind("nose", 0) == 0) return 3;
        if (mask.rfind("mouth", 0) == 0) return 4;
        if (mask.rfind("jaw", 0) == 0) return 5;
        return 0;
    }
    return -1;
}

std::string DescribeThumbnail(const std::string& caption, int region) {
    static std::map<std::string, std::string> cache;
    std::string cacheKey = caption + "/" + std::to_string(region);
    auto hit = cache.find(cacheKey);
    if (hit != cache.end()) return hit->second;
    std::string out;
    // "type-group-instance" in hex: 8 digits, 8 digits, then 1 to 8. Found anywhere in the caption
    // ("0x" prefixes and text around it allowed): the hair grid's thumbnails were spoken bare in the
    // game on 2026-12-02 although the heads' keys were read, so their captions may be dressed
    // differently (logged below in development until seen).
    uint32_t type = 0, group = 0, instance = 0;
    bool key = false;
    {
        std::string c;
        for (size_t k = 0; k < caption.size(); k++) {
            if (caption[k] == '0' && k + 1 < caption.size() && (caption[k + 1] == 'x' || caption[k + 1] == 'X') &&
                (k == 0 || !isxdigit((unsigned char)caption[k - 1]))) {
                k++;
                continue;
            }
            c += caption[k];
        }
        auto hexRun = [&](size_t at) {
            size_t n = 0;
            while (at + n < c.size() && isxdigit((unsigned char)c[at + n])) n++;
            return n;
        };
        // The hair grid's cells are captioned "hair_0x<group>_0x<instance>" (seen in the game on
        // 2026-12-07): a "skin" set (0xEBCF3E27) of that group and instance ("amhairachilles_brown").
        {
            size_t u1 = caption.find("_0x"), u2 = u1 == std::string::npos ? u1 : caption.find("_0x", u1 + 3);
            if (u1 != std::string::npos && u2 != std::string::npos) {
                std::string g = caption.substr(u1 + 3, u2 - u1 - 3), i = caption.substr(u2 + 3);
                bool hex = !g.empty() && g.size() <= 8 && !i.empty() && i.size() <= 8;
                for (char ch : g + i) hex = hex && isxdigit((unsigned char)ch);
                if (hex) {
                    type = 0xEBCF3E27;
                    group = strtoul(g.c_str(), nullptr, 16);
                    instance = strtoul(i.c_str(), nullptr, 16);
                    key = true;
                }
            }
        }
        for (size_t at = 0; !key && at + 19 <= c.size(); at++) {
            if (at > 0 && isxdigit((unsigned char)c[at - 1])) continue;
            if (hexRun(at) != 8 || c[at + 8] != '-' || hexRun(at + 9) != 8 || c[at + 17] != '-') continue;
            size_t n = hexRun(at + 18);
            if (n < 1 || n > 8) continue;
            type = strtoul(c.substr(at, 8).c_str(), nullptr, 16);
            group = strtoul(c.substr(at + 9, 8).c_str(), nullptr, 16);
            instance = strtoul(c.substr(at + 18, n).c_str(), nullptr, 16);
            key = true;
        }
    }
    // The eye colour grid's cells are captioned with the colour's family GUID (seen in the game on
    // 2026-12-07): the five of Create a Sim by CAS STR# 0x87 (as a face template's eyes).
    // The makeup, facial hair, eyebrow and pet coat grids too ("a93b7a0e-..." is
    // uuface_makeupcheeksbrown): the name the family's members share (tools/cas_families.py).
    if (!key && caption.size() == 36 && caption[8] == '-' && caption.compare(8, 28, "-0000-0000-0000-000000000000") != 0) {
        // A face shape or adjustment family is its adult key's thumbnail (the eyes' ready-made
        // shapes were "1 sur 3" in the game on 2026-12-07); facial hair and eyebrows say the shape
        // read from their textures (tools/cas_facehair.py), else the name's words.
        std::string eye = PetLine(caption);
        if (eye.empty()) eye = EyeWords(caption);
        // Makeup, glasses and jewelry: read from their textures and meshes (tools/cas_makeup.py).
        const MakeupPhrases* makeup = eye.empty() ? FindMakeup(caption) : nullptr;
        if (makeup) eye = MakeupLine(*makeup);
        const Family* fam = eye.empty() ? FindFamily(caption) : nullptr;
        if (fam && fam->type) {
            char k[40];
            snprintf(k, sizeof k, "%08x-%08x-%08x", fam->type, fam->group, fam->instance);
            eye = DescribeThumbnail(k, region);
        } else if (fam && fam->count > 0) {
            for (int i = 0; i < fam->count; i++) eye += (i ? ", " : "") + std::string(S(fam->phrases[i]));
        } else if (fam) {
            eye = NameLine(fam->name, false, "");
        }
        if (!eye.empty()) out = eye;
        else Log("Create a Sim thumbnail %s: no words (family not known)", caption.c_str());
        out = util::CleanForSpeech(out);
        cache[cacheKey] = out;
        return out;
    }
    if (key) {
        std::map<std::string, std::string> p = game::CasPropertySet(type, group, instance);
        // A pet's choice captioned with one of its keys (a collar, an ear or tail shape...).
        std::string pet = p.empty() ? "" : PetLine(p["family"]);
        if (!pet.empty()) {
            out = pet;
        } else if (type == kFaceTemplate) {
            out = FaceTemplate(p, group, instance);
        } else if (type == kFaceModifier) {
            // A fine adjustment of the face page: its name ("Eyes Up Down"), from the table.
            std::string name = p["name"];
            for (char& c : name) c = (char)tolower((unsigned char)c);
            while (!name.empty() && name.back() == ' ') name.pop_back();
            for (const Word& m : kModifiers)
                if (name == m.key) out = S(m.id);
        } else if (type == kFaceArchetype && (p["species"].empty() || p["species"] == "1")) {
            // A Sim's ready-made shape ("afarchcaus_caus", only a designer's code): what its
            // geometry makes of the part of the face its grid shapes (tools/cas_archetypes.py).
            // Told in sentences (ComposeFace): the whole face, or the region's clause.
            int want = region < 0 ? 0 : region;
            for (const Archetype& a : kArchetypes)
                if (a.group == group && a.instance == instance && a.region == want)
                    out = ComposeFace(kArchTokens + a.start, a.count);
        } else if (!p.empty()) {
            bool hair = (strtoul(p["outfit"].c_str(), nullptr, 10) & 1) != 0 && p["type"] == "skin";
            out = NameLine(p["name"], hair, p["hairtone"], group, instance);
        }
        if (out.empty()) Log("Create a Sim thumbnail %s: no words (%s)", caption.c_str(),
                             p.empty() ? "unknown key" : ("name '" + p["name"] + "'").c_str());
        out = util::CleanForSpeech(out);
    }
    cache[cacheKey] = out;
    return out;
}

}  // namespace cas
