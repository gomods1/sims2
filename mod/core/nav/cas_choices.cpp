#include "cas_choices.h"

#include <windows.h>

#include "../game/gz.h"
#include "../util/log.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "describe.h"
#include "world.h"

namespace nav::cas_choices {
namespace {

struct Choice {
    Ptr key = 0;        // the group's window
    Ptr holder = 0;     // the window holding the chosen button
    std::string group;  // the group's spoken name
    std::string slot;   // what it is a choice of: the group, or the value's own name before ":"
    std::string part;   // the body part's design caption ("Hair", "Eye"...), empty if none
    std::string value;  // what is chosen
};

std::vector<Choice> g_choices;
bool g_active = false;
ULONGLONG g_checkedAt = 0;

// The button just pressed: until it is on (the game redraws the Sim first: "Féminin" took seconds
// on 2026-12-07) the old choice still shown on screen does not take its slot back.
struct Pending {
    Ptr holder = 0, widget = 0;
    std::string slot;
    ULONGLONG at = 0;
} g_pending;
constexpr ULONGLONG kPendingMs = 15000;

// The face page's parts are flat rects captioned at design time (UI 0xcb980e82); the hair colours
// and styles are both under "Hair", the eye colours and the eyes' shapes under "Eye".
std::string PartOf(Ptr key) {
    static const char* const kParts[] = {"Hair", "Full Face", "Eye", "Brow", "Nose", "Mouth", "Jaw", "Chin"};
    Ptr w = key;
    for (int up = 0; up < 6 && w > 0x10000; up++, w = game::Parent(w)) {
        std::string c = game::Caption(w);
        for (const char* p : kParts)
            if (c == p) return c;
    }
    return "";
}

bool Skipped(const Group& g) {
    if (g.key < 0x10000) return true;
    uint32_t id = game::WinId(g.key);
    if (id == 0x921bfda1) return true;  // the outfit tabs: which outfit is shown, no choice
    std::string c = game::Caption(g.key);
    // Create a Pet's body part tabs and coat layers show a page or a layer: no choice.
    return c == "full wizard" || c == "CAS PUC" || c == "Dog Icons" || c == "Cat Icons" || c == "Layers Grid" ||
           c == "Layer Controls";
}

// Several choices may share a group ("Corpulence : mince" and "Couleur de peau : moyen" in step 1's
// unnamed group): a value that names itself is kept under its own name.
// A thumbnail's words ("Cheveux châtains, Couleur des yeux : Gris") are its group's choice.
std::string Slot(const std::string& group, const std::string& value, bool thumbnail) {
    size_t colon = value.find(':');
    if (thumbnail || colon == std::string::npos) return group;
    std::string name = value.substr(0, colon);
    while (!name.empty() && name.back() == ' ') name.pop_back();
    if (name.empty() || name.find(',') != std::string::npos || name.size() > 40) return group;
    return name;
}

// The face page's part tabs (UI 0xcb980e82, ids 0x4cb80000-0x4cb80006: hair, brow, eyes...) show
// a page; they are no choice ("Choisir de couleur de cheveux et de coiffure : Yeux" was said).
// Also step 4's page tabs (0x6c6e0000-6: brows, glasses, makeup, jewelry...) and the clothes page's
// tops / bottoms / full outfits (0x01000000-2).
bool PartTab(Ptr w) {
    uint32_t id = game::WinId(w);
    // A pet's face page (UI 0xfeedca06) has more: the dog's 0x4cb80000-9, the cat's 0x4cb40000-9.
    return (id >= 0x4cb80000 && id <= 0x4cb8000f) || (id >= 0x4cb40000 && id <= 0x4cb4000f) ||
           (id >= 0x6c6e0000 && id <= 0x6c6e0006) ||
           (id >= 0x01000000 && id <= 0x01000002);
}

// Two toggles on at once in one group (a tab and a thumbnail) took the slot in turn, every tick
// (the log filled on 2026-12-07): a choice is also told apart by the window holding its button.
void Record(Ptr key, Ptr holder, const std::string& group, const std::string& value, bool thumbnail) {
    std::string slot = Slot(group, value, thumbnail);
    for (Choice& c : g_choices)
        if (c.slot == slot && c.holder == holder) {
            if (c.value != value) LogVerbose("Create a Sim choice: %s = %s", slot.c_str(), value.c_str());
            c.value = value;
            c.key = key;
            return;
        }
    LogVerbose("Create a Sim choice: %s = %s", slot.c_str(), value.c_str());
    g_choices.push_back({key, holder, group, slot, PartOf(key), value});
}

std::string Entry(const Choice& c) {
    // "Corpulence : mince" already names itself; "Adulte" needs its group ("Âge : Adulte").
    if (c.group.empty() || c.value.find(':') != std::string::npos) return c.value;
    return util::Format(S(Str::LabelValue), c.group.c_str(), c.value.c_str());
}

}  // namespace

void Update(const std::vector<Group>& groups) {
    ULONGLONG now = GetTickCount64();
    if (now - g_checkedAt >= 500) {
        g_checkedAt = now;
        bool active = world::CreateASimActive();
        if (!active && g_active) g_choices.clear();
        g_active = active;
    }
    if (!g_active) return;
    if (g_pending.widget && now - g_pending.at >= kPendingMs) g_pending = {};
    for (const Group& g : groups) {
        if (Skipped(g)) continue;
        for (const Item& it : g.items) {
            if (it.role != Role::Toggle || !it.widget || PartTab(it.widget) || !game::ButtonOn(it.widget)) continue;
            std::string value = it.grid ? it.choice : it.label;
            if (value.empty()) continue;  // a thumbnail without words: its position says nothing
            Ptr holder = game::Parent(it.widget);
            std::string group = GroupName(g);
            if (g_pending.widget && holder == g_pending.holder && Slot(group, value, it.grid != 0) == g_pending.slot) {
                if (it.widget != g_pending.widget) continue;  // the old choice, still lit
                g_pending = {};
            }
            Record(g.key, holder, group, value, it.grid != 0);
        }
    }
}

void Pressed(const Group& g, const Item& it) {
    if (!g_active || Skipped(g) || PartTab(it.widget)) return;
    std::string value = it.grid ? it.choice : it.label;
    if (value.empty() || !it.widget) return;
    Ptr holder = game::Parent(it.widget);
    std::string group = GroupName(g);
    Record(g.key, holder, group, value, it.grid != 0);
    g_pending = {holder, it.widget, Slot(group, value, it.grid != 0), GetTickCount64()};
}

namespace {
// Sentences joined with a full stop: "Couleur de peau : moyen. Âge : Adulte" (without it NVDA read
// "moyen âge" as one phrase in the game on 2026-12-07).
void Join(std::string& out, const std::string& s) {
    if (s.empty()) return;
    if (!out.empty()) out += ". ";
    out += s;
}
}  // namespace

std::string Summary() {
    std::string out;
    for (const Choice& c : g_choices) Join(out, Entry(c));
    return out;
}

std::string PartLine(Ptr groupKey, const std::string& slot) {
    if (groupKey < 0x10000) return "";
    std::string part = PartOf(groupKey), out;
    for (const Choice& c : g_choices)
        if (part.empty() ? c.slot == slot : c.part == part) Join(out, Entry(c));
    return out;
}

bool IsPartTab(Ptr w) { return PartTab(w); }

std::string SlotOf(const Group& g, const Item& it) { return Slot(GroupName(g), it.grid ? it.choice : it.label, it.grid != 0); }

}  // namespace nav::cas_choices
