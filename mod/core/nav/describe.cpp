#include "describe.h"

#include "../game/gz.h"
#include "../game/rtti.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "buffers.h"
#include "nhood_view.h"

namespace nav {

std::string Describe(const Item& it) {
    std::string label = it.label.empty() ? S(Str::UnlabeledButton) : it.label;
    switch (it.role) {
    case Role::Text: return label;
    case Role::Lot: return label;
    case Role::LotFamily: return label;
    case Role::Level: return label;
    case Role::LotObject: return label;
    case Role::PieItem: return label;
    case Role::QueuedAction:
    case Role::ModManual: return label + ", " + S(Str::RoleButton);
    case Role::ListRow:
        return it.on ? label + ", " + S(Str::Selected) : label;
    case Role::Slider:  // a face slider says its value in words ("plus 30 sur 100", "neutre")
        if (!it.value.empty()) return label + ", " + S(Str::RoleSlider) + ", " + it.value;
        return label + ", " + S(Str::RoleSlider) + ", " + util::Format(S(Str::ValueOfMax), it.step, it.steps);
    case Role::InventoryItem: return label + (it.value.empty() ? "" : ", " + it.value);
    case Role::Product: return label + ", " + S(Str::RoleButton) + (it.value.empty() ? "" : ", " + it.value);
    case Role::TextField: {
        // "%s %s, text field" with no value: "Ponle un nombre , campo de texto" had a space before
        // the comma (read aloud as a pause, shown on a braille display).
        std::string s = util::Format(S(Str::TextField), label.c_str(), "");
        for (size_t at; (at = s.find("  ")) != std::string::npos;) s.erase(at, 1);
        for (const char* comma : {" ,", " \xe3\x80\x81", " \xef\xbc\x8c"})  // ",", "、", "，"
            for (size_t at; (at = s.find(comma)) != std::string::npos;) s.erase(at, 1);
        while (!s.empty() && s.back() == ' ') s.pop_back();
        return s;
    }
    // A value comes after the role, as a product's does. Only two cells give a button one: a
    // memory's kind ("..., botón, buen recuerdo") and a lifetime benefit's state ("obtenido",
    // "bloqueada"), which already says why it cannot be pressed: "no disponible" is left out then.
    case Role::Toggle: {
        std::string s = label + ", " + S(Str::RoleButton);
        if (!it.value.empty()) s += ", " + it.value;
        // The chosen one is often disabled by the game (Create a Sim's outfit tab shown: "Normal,
        // bouton, sélectionné, indisponible" in the game on 2026-12-02): chosen says enough.
        bool on = game::ButtonOn(it.widget);
        if (on) s += std::string(", ") + S(Str::Selected);
        if (!on && it.value.empty() && !game::Enabled(it.widget)) s += std::string(", ") + S(Str::Unavailable);
        return s;
    }
    case Role::Button:
    default: {
        std::string s = label + ", " + S(Str::RoleButton);
        if (!it.value.empty()) s += ", " + it.value;
        if (it.value.empty() && !game::Enabled(it.widget)) s += std::string(", ") + S(Str::Unavailable);
        return s;
    }
    }
}

namespace {
std::string g_catalogName;

// The face part a component of the face page belongs to, in the game's words: the tooltip of the
// part's tab ("Yeux"), else the part page's heading ("Changer d'yeux"). The page is the component's
// parent: a Sim's is known by its caption (UI 0xcb980e82: 'Eye' and tab 0x4cb80002...), a pet's by
// its id 0xed2a00NN (UI 0xfeedca06; the dog's tabs 0x4cb8000M, the cat's 0x4cb4000M).
std::string FacePartName(Ptr component) {
    Ptr page = game::Parent(component);
    Ptr face = page ? game::Parent(page) : 0;
    if (!face) return "";
    uint32_t tab = 0;
    static const struct {
        const char* caption;
        uint32_t tab;
    } kSimParts[] = {{"Full Face", 0x4cb80006}, {"Brow", 0x4cb80001}, {"Eye", 0x4cb80002},
                     {"Nose", 0x4cb80003},      {"Mouth", 0x4cb80004}, {"Jaw", 0x4cb80005}};
    std::string caption = game::Caption(page);
    for (const auto& p : kSimParts)
        if (caption == p.caption) tab = p.tab;
    uint32_t pageId = game::WinId(page);
    bool pet = (pageId & 0xffffff00) == 0xed2a0000;
    if (pet) {
        static const int kPetTab[] = {-1, 0, 1, 2, 3, 4, 5, -1, 7, 9, 6};  // page N -> tab M
        uint32_t n = pageId & 0xff;
        if (n < sizeof(kPetTab) / sizeof(kPetTab[0]) && kPetTab[n] >= 0) tab = 0x4cb80000 + kPetTab[n];
    }
    if (tab) {
        // The tab among the page's siblings, or one level down (a pet's "Dog Icons" / "Cat Icons").
        Ptr found = 0;
        auto look = [&](Ptr scope) {
            for (Ptr s : game::Children(scope)) {
                uint32_t id = game::WinId(s);
                if (!found && game::Visible(s) && (id == tab || (pet && id == (tab & 0xffff) + 0x4cb40000))) found = s;
            }
        };
        look(face);
        for (Ptr s : game::Children(face))
            if (!found && game::Visible(s)) look(s);
        if (found) {
            std::string tip = game::Tooltip(found);
            std::string title = util::CleanForSpeech(tip.substr(0, tip.find('|')));
            if (!title.empty()) return title;
        }
    }
    // The heading: a shown text on the page (the design's constants are "k...=...").
    for (Ptr s : game::Children(page)) {
        if (s == component || !game::Visible(s) || !game::IsText(s)) continue;
        std::string t = util::CleanForSpeech(game::Caption(s));
        if (!t.empty() && t.size() < 60 && t.find('=') == std::string::npos) return t;
    }
    return "";
}
}  // namespace

void SetCatalogName(const std::string& name) { g_catalogName = name; }

bool InNotice(Ptr w) {
    for (int depth = 0; w && depth < 6; depth++, w = game::Parent(w))
        if (game::IsKindOf(w, "cTSWinNotification")) return true;
    return false;
}

std::string GroupName(const Group& g) {
    if (!g.name.empty()) return g.name;
    if (g.key > 0x10000 && InNotice(g.key))
        return S(Str::GroupNotice);
    if (g.proc == "cTSWinProcCatalog" && !g_catalogName.empty()) return g_catalogName;
    // Panels known by their proc.
    static const struct {
        const char* proc;
        Str name;
    } kPanels[] = {
        {"cTSWinProcUCP", Str::GroupControlPanel},
        {"cTSWinProcLivePanel", Str::GroupLivePanel},
        {"cTSWinProcLivePetPanel", Str::GroupLivePanel},
        {"cTSWinProcSimChooser", Str::GroupFamily},
        {"cTSWinProcFamilyCatalog", Str::GroupFamilies},  // the neighborhood's family bin (was "Borrar")
        {"cTSWinProcOptionsPanel", Str::GroupOptions},    // the lot's and neighborhood's (was "botones")
        {"cTSWinProcNeighborhoodUCPSubPanelFamilies", Str::GroupFamilyTools},  // were "botones"
        {"cTSWinProcNeighborhoodUCPSubPanelTools", Str::GroupTools},
        {"cTSWinProcLotCatalog", Str::GroupCatalog},  // the lots and houses or decorations (was "Borrar")
        {"cTSWinProcCASSimChooserHead", Str::GroupFamily},  // Create a Family's Sims ("botones")
        {"cTSWinProcRequiredText", Str::GroupNameField},    // its surname ("botones")
        {"cTSWinProcPanelSimology", Str::GroupPages},       // Personality, Interests... ("botones")
        {"cTSWinProcPanelWantsAndFears", Str::GroupWantsFears},
        {"cTSWinProcPanelMotives", Str::GroupNeeds},
        {"cTSWinProcNeighborhoodUCP", Str::GroupControlPanel},
        {"cTSWinProcBuyPanel", Str::GroupBuyPanel},
        {"cTSWinProcBuildPanel", Str::GroupBuildPanel},
        {"cTSWinProcCatalog", Str::GroupCatalog},
        {"cTSWinProcManageBusiness", Str::GroupBusiness},
        {"cTSWinProcSeasonProgressionCtrl", Str::GroupSeasons},
        {"cTSWinProcDatingScoreMeter", Str::GroupDate},
        {"cTSWinProcSongTrack", Str::GroupSongs},
    };
    for (const auto& p : kPanels)
        if (g.proc == p.proc) return S(p.name);
    // Containers known by their design-time caption (Create a Sim has no panel procs).
    static const struct {
        const char* caption;
        Str name;
    } kContainers[] = {
        {"Zodiac", Str::GroupStarSign},   {"TAE Aspirations", Str::GroupAspiration},
        {"full wizard", Str::GroupSteps}, {"Age", Str::GroupAge},
        {"Gender", Str::GroupSex},        {"CAS PUC", Str::GroupControlPanel},
        {"Traits", Str::GroupTraits},
        // Create a Pet's coat page (UI 0xfeedbaa5)
        {"Choose a Color", Str::GroupCoatColour}, {"Pet Markings / Alphas", Str::GroupMarkings},
    };
    if (g.key > 0x10000) {
        // Create a Sim's hair colours and outfit tabs, grouped apart by nav/collect.cpp.
        uint32_t id = game::WinId(g.key);
        if (id == 0x8804) return S(Str::GroupHairColour);
        if (id == 0x921bfda1) return S(Str::GroupOutfits);
        // The face page's part tabs, the clothes page's tabs, outfit kinds and collections
        // (grouped apart by nav/collect.cpp).
        if (id == 0x4cb80000)
            return S(game::Caption(game::Parent(g.key)) == "Dog Icons" ? Str::GroupPetParts : Str::GroupFaceParts);
        if (id == 0x01000000) return S(Str::GroupClothesParts);
        if (id == 0x02000000) return S(Str::GroupOutfits);
        if (id == 0x6cfd0000) return S(Str::GroupCollections);
        std::string caption = game::Caption(g.key);
        for (const auto& c : kContainers)
            if (caption == c.caption) return S(c.name);
        if (id == 0x4cb40000) return S(Str::GroupPetParts);
        if (id == 0x6c6e0000) return S(Str::GroupCosmeticsParts);
        if (id == 0x11d4a77c || id == 0x0cfd6ec6) return S(Str::GroupCollections);
        // Create a Sim's first step (UI 0xcb980e81, a pet's 0xfeedca01): the skin tones and the two
        // body shapes are rows of their own without a caption.
        for (Ptr s : game::Children(g.key)) {
            uint32_t cid = game::WinId(s);
            if (cid == 0x2cb70000) return S(Str::GroupSkinTone);
            if (cid == 0x2c720000) return S(Str::GroupBodyShape);
            // The personality step's two pages (Aspiration, Turn-ons): a Sim's only.
            if (cid == 0x6fa06348) return S(Str::GroupPersonalityPages);
        }
        // The first step's name field, biography and the buttons beside them (random, the Sim bin,
        // Sim Bio); a pet's step has no Sim bin.
        if (caption == "Name / Genetics Step 1") {
            bool simBin = false;
            for (Ptr s : game::Children(g.key)) simBin |= game::WinId(s) == 0x8d014f8d && game::Visible(s);
            return S(simBin ? Str::GroupSimTools : Str::GroupPetTools);
        }
        static const struct {
            const char* caption;
            Str name;
        } kCasContainers[] = {
            {"First Name", Str::GroupNameField},
            {"Biography", Str::GroupBiography},
            {"Turn on / off window", Str::GroupTurnOns},
            {"Tod/Child Aspirations", Str::GroupAspiration},
            {"age controls", Str::GroupAge},        // the Sim bin's filters
            {"gender controls", Str::GroupSex},
            {"Age (Dog)", Str::GroupAge},           // Create a Pet's first step
            {"Age (Cat)", Str::GroupAge},
            {"Species", Str::GroupSpecies},
            {"Fur Controls (Dog)", Str::GroupCoatType},  // the coat page (UI 0xfeedca05)
            {"Fur Controls (Cat)", Str::GroupCoatType},
            {"Layer Controls", Str::GroupLayerButtons},
            {"Layers Grid", Str::GroupLayers},
        };
        for (const auto& c : kCasContainers)
            if (caption == c.caption) return S(c.name);
        // The face page (UI 0xcb980e82, a pet's 0xfeedca06): each part (eyes, nose...) has its
        // components, each a group (nav/collect.cpp): the ready-made shapes, the fine adjustments,
        // the eye colour, a pet's body options. Named by the part ("Yeux : formes toutes faites"):
        // the game's name for it on its tab, else the page's heading ("Changer d'yeux").
        Str with = Str::GroupFaceShapes, plain = Str::GroupFaceShapesPlain;
        bool part = true;
        if (caption == "archetype component") with = Str::GroupFaceShapes, plain = Str::GroupFaceShapesPlain;
        else if (caption == "modifier component") with = Str::GroupFaceAdjust, plain = Str::GroupFaceAdjustPlain;
        else if (caption == "body options component") with = Str::GroupBodyOptions, plain = Str::GroupBodyOptionsPlain;
        else if (caption == "hair component") return S(Str::GroupCasHair);
        else if (caption == "eye color overlays component") return S(Str::GroupEyeColour);
        else part = false;
        if (part) {
            std::string name = FacePartName(g.key);
            return name.empty() ? S(plain) : util::Format(S(with), name.c_str());
        }
    }
    // A text first: a disabled button read as text (the star sign) is no title. A heading's colon
    // goes ("Aspiraciones de alta puntuación:, 7 elementos" was said).
    for (int pass = 0; pass < 2; pass++)
        for (const Item& it : g.items)
            if (it.role == Role::Text && it.label.size() < 60 && (pass || !it.widget || !game::IsButton(it.widget))) {
                std::string title = it.label;
                while (!title.empty() && (title.back() == ':' || title.back() == ' ')) title.pop_back();
                if (!title.empty()) return title;
            }
    // A grid with one button of its own beside it: the makeup page's rows ("Rouge à lèvres" and
    // its five thumbnails were the group "boutons", 2026-12-07).
    {
        const Item* single = nullptr;
        int others = 0, grid = 0;
        for (const Item& it : g.items) {
            if (it.grid) grid++;
            else if (it.role != Role::Text) others++, single = &it;
        }
        if (grid > 0 && others == 1 && !single->label.empty() && single->label.size() < 60) return single->label;
    }
    return S(IsTextOnly(g) ? Str::GroupText : Str::GroupButtons);
}

std::string GroupSummary(const Group& g) {
    std::string name = GroupName(g);
    // a dialog named by its message: "si puedo, 3 elementos", not "si puedo., 3 elementos"
    while (name.size() > 1 && (name.back() == '.' || name.back() == ' ')) name.pop_back();
    return g.items.size() == 1 ? util::Format(S(Str::GroupSummaryOne), name.c_str())
                               : util::Format(S(Str::GroupSummary), name.c_str(), (int)g.items.size());
}

std::vector<std::string> DetailLines(const Item& it, const Group& g, int index) {
    std::vector<std::string> lines;
    if (it.role == Role::Lot) {
        lines = neighborhood::LotDetails(it);
        lines.push_back(util::Format(S(Str::PositionInGroup), index + 1, (int)g.items.size(), GroupName(g).c_str()));
        return lines;
    }
    lines.push_back(Describe(it));
    for (const std::string& s : buffers::Sentences(it.detail)) lines.push_back(s);
    lines.push_back(util::Format(S(Str::PositionInGroup), index + 1, (int)g.items.size(), GroupName(g).c_str()));
    return lines;
}

}  // namespace nav
