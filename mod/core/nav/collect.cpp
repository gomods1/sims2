#include "collect.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <map>
#include <set>

#include "../game/addresses.h"
#include "../game/buy.h"
#include "../game/game_strings.h"
#include "../game/gz.h"
#include "../game/hooks.h"
#include "../game/objects.h"
#include "../game/rtti.h"
#include "../util/log.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "cas_choices.h"
#include "cas_words.h"
#include "live.h"
#include "nhood_view.h"
#include "world.h"

namespace nav {

// Each text field's text when first seen: an empty field shows its prompt as its text.
static std::map<Ptr, std::string> g_fieldFirst;

std::string FieldFirstText(Ptr field) {
    auto it = g_fieldFirst.find(field);
    return it == g_fieldFirst.end() ? "" : it->second;
}
// A rewards cell's background button (UI script 0x49064805: 0xa001 the button, 0xa003 the price's
// overlay).
constexpr uint32_t kRewardCellButton = 0xa001;
// A memory cell's backgrounds (UI script 0x4906500a): one is shown, the game's colour for a bad or
// a good memory.
constexpr uint32_t kMemoryRed = 0xa, kMemoryGreen = 0xb;

namespace {

// "Title|Description" -> title, description. Tooltips of the Sims 2 UI scripts use this form.
void SplitTip(const std::string& tip, std::string* title, std::string* rest) {
    size_t bar = tip.find('|');
    *title = util::CleanForSpeech(bar == std::string::npos ? tip : tip.substr(0, bar));
    *rest = bar == std::string::npos ? "" : util::CleanForSpeech(tip.substr(bar + 1));
    // Some tooltips carry resource ids after the text ("Moda||0xab203135||0x4906502e").
    size_t ids = rest->find("0x");
    if (ids != std::string::npos) rest->erase(ids);
    while (!rest->empty() && (rest->back() == '|' || rest->back() == ' ')) rest->pop_back();
    while (!rest->empty() && (rest->front() == '|' || rest->front() == ' ')) rest->erase(0, 1);
}

bool Overlaps(const RECT& a, const RECT& b) {
    RECT r;
    return IntersectRect(&r, &a, &b) != 0;
}

// Procs that make a window a panel of its own: everything else (thumbnails, meters, the scene
// view, the main window) groups with the panel around it.
bool IsPanelProc(const std::string& proc) {
    if (proc.empty()) return false;
    static const char* const kNotPanels[] = {"Thumbnail", "FillBar", "Dummy", "SceneGraph", "cTSWinProcMain",
                                             "MotiveBar", "Grid"};
    for (const char* k : kNotPanels)
        if (proc.find(k) != std::string::npos) return false;
    return true;
}

// A container that wraps a single control (a turn-on slot's frame): its control belongs with
// the windows around the container.
bool Wrapper(Ptr w) {
    int controls = 0;
    for (Ptr c : game::Children(w))
        if (game::Visible(c) && (game::IsButton(c) || game::IsText(c) || game::IsTextEdit(c))) controls++;
    return controls == 1;
}

// A section of Create a Sim / Create a Pet built by the game as a "component" window ("archetype
// component", "modifier component", "eye color overlays component"...): a group of its own.
bool CasComponent(Ptr w) {
    std::string c = game::Caption(w);
    static const char kEnd[] = " component";
    return c.size() > sizeof(kEnd) - 1 && c.compare(c.size() - (sizeof(kEnd) - 1), std::string::npos, kEnd) == 0;
}

// The collections of a bin (heads 0xcb980e88, Sims 0xcb980e86, clothes 0xcb980e84, a pet's breeds
// 0xfeedca02): "All" (0x6cfd0000, a breed bin's 0x11d4a77c), "Collections" (0x6cfd0001), Add to /
// Remove from Collection (0xecfd6f92 / 0xcdebbaec) and the custom collections' row (0x0cfd6ec6:
// its collections, Previous / Next, Create / Delete Collection). The key: the bin's "All" button,
// else the custom row. 0 for anything else. The heads' and clothes' grids were mixed with them.
Ptr CollectionsKey(Ptr w) {
    auto child = [](Ptr scope, uint32_t want) -> Ptr {
        for (Ptr s : game::Children(scope))
            if (game::WinId(s) == want) return s;
        return 0;
    };
    Ptr row = 0, p = w;
    for (int up = 0; up < 3 && p; up++, p = game::Parent(p))
        if (game::WinId(p) == 0x0cfd6ec6) row = p;
    uint32_t id = game::WinId(w);
    if (!row && id != 0x6cfd0000 && id != 0x6cfd0001 && id != 0xecfd6f92 && id != 0xcdebbaec && id != 0x11d4a77c) return 0;
    Ptr bin = game::Parent(row ? row : w);
    if (!bin) return 0;
    if (Ptr all = child(bin, 0x6cfd0000)) return all;
    if (Ptr all = child(bin, 0x11d4a77c)) return all;
    return row ? row : child(bin, 0x0cfd6ec6);
}

// The group an item belongs to: the nearest panel around it, else its container (past wrappers).
// A wrapper is judged by the controls shown at the time: the face page's ready-made shapes and fine
// adjustments, with only their Next button shown, were each taken for a wrapper and merged with the
// whole face page until a choice showed their Previous button (the player, 2026-12-07); a CAS
// component is never passed.
Ptr GroupOf(Ptr parent, Ptr root) {
    int depth = 0;
    for (Ptr p = parent; p && depth < 40; p = game::Parent(p), depth++) {
        if (IsPanelProc(game::ProcClass(p))) return p;
        if (p == root) break;
    }
    Ptr p = parent;
    while (p != root && Wrapper(p) && game::Parent(p) && !game::ProcClass(p).size() && !CasComponent(p)) p = game::Parent(p);
    return p;
}

// A visible text or text field next to w shows this text.
bool SiblingShows(Ptr w, const std::string& text) {
    if (text.empty()) return false;
    for (Ptr s : game::Children(game::Parent(w))) {
        if (s == w || !game::Visible(s)) continue;
        std::string t = game::IsTextEdit(s) ? game::TextEditText(s) : game::IsText(s) ? game::Caption(s) : "";
        if (util::CleanForSpeech(t) == text) return true;
    }
    return false;
}

// The step bar on a label's row: of the bars beside it, the one whose height it covers most. A
// label is taller than its row and overlaps the next one: a tester heard each personality bar's
// description as the next trait's (2026-12-07). By the share of the bar's height, not pixels: the
// tall fitness bar at the page's side overlaps every trait name more than its own row does.
Ptr RowBar(Ptr label) {
    RECT l = game::Area(label);
    Ptr best = 0;
    int bestOverlap = 0;
    for (Ptr s : game::Children(game::Parent(label))) {
        int step, steps;
        if (s == label || !game::Visible(s) || !game::StepBar(s, &step, &steps)) continue;
        RECT b = game::Area(s);
        if (b.bottom <= b.top) continue;
        int overlap = (std::min(l.bottom, b.bottom) - std::max(l.top, b.top)) * 1000 / (b.bottom - b.top);
        if (overlap > bestOverlap) {
            bestOverlap = overlap;
            best = s;
        }
    }
    return best;
}

// The trait names on a step bar's row (personality bars have two), empty for a plain meter.
std::string StepBarLabels(Ptr bar) {
    RECT r = game::Area(bar);
    std::string left, right;
    for (Ptr s : game::Children(game::Parent(bar))) {
        if (!game::Visible(s) || !game::IsKindOf(s, "cTSWinTextLabel")) continue;
        RECT l = game::Area(s);
        if (RowBar(s) != bar) continue;
        if (l.right <= r.left + 4) left = game::Caption(s);
        else if (l.left >= r.right - 4) right = game::Caption(s);
    }
    return left.empty() || right.empty() ? "" : left + right;
}

// The meter a label names: the step bar on its row, else the only one beside it (personality bars,
// named by two labels, are not meters). On the job panel's skills each 16-pixel label overlaps two
// 14-pixel rows of bars: the row it overlaps most is its own (the last one overlapping gave each
// skill its neighbour's value).
Ptr MeterFor(Ptr label) {
    RECT l = game::Area(label);
    Ptr sameRow = 0, only = 0;
    int count = 0, bestOverlap = 0;
    for (Ptr s : game::Children(game::Parent(label))) {
        int step, steps;
        if (s == label || !game::Visible(s) || !game::StepBar(s, &step, &steps) || !StepBarLabels(s).empty()) continue;
        count++;
        only = s;
        RECT b = game::Area(s);
        int overlap = std::min(l.bottom, b.bottom) - std::max(l.top, b.top);
        if (overlap > bestOverlap) {
            bestOverlap = overlap;
            sameRow = s;
        }
    }
    return sameRow ? sameRow : count == 1 ? only : 0;
}

// The fridge's "Select a plate" dialog (cTSWinProcGrabLeftoverDialog, FreeTime's "Grab
// Leftovers"): each cell is a leftover token of the lot's inventory, its tooltip the dish's
// catalog name ("Bol para servir"); the food is only in the thumbnail. While the dialog is up the
// stored dishes stand off the lot with their food inside (read live 2026-12-07: "Food Dish -
// Serving Bowl" #457 holding "Food - Chili Con Carne" #458): the cell's food is the food in the
// n-th stored dish of that name, n its place among the cells of that name (the token's link to
// its object, +0x20, was not found; with one leftover of a kind the pairing is exact). A tester
// heard the plates without what was on them.
Ptr GrabLeftoverDialog(Ptr w) {
    for (Ptr p = game::Parent(w), i = 0; p && i < 10; p = game::Parent(p), i++)
        if (game::ProcClass(p) == "cTSWinProcGrabLeftoverDialog") return p;
    return 0;
}

void CollectButtons(Ptr w, const std::string& title, std::vector<Ptr>* out, int depth = 0) {
    if (depth > 12) return;
    for (Ptr c : game::Children(w)) {
        if (!game::Visible(c)) continue;
        std::string t, rest;
        if (game::IsButton(c)) {
            SplitTip(game::Tooltip(c), &t, &rest);
            if (t == title) out->push_back(c);
        }
        CollectButtons(c, title, out, depth + 1);
    }
}

std::string LeftoverFood(Ptr dialog, Ptr button, const std::string& title) {
    std::vector<Ptr> cells;
    CollectButtons(dialog, title, &cells);
    auto at = std::find(cells.begin(), cells.end(), button);
    if (at == cells.end()) return "";
    int n = (int)(at - cells.begin());
    std::vector<game::LotObject> all = game::LotObjects();
    std::sort(all.begin(), all.end(), [](const game::LotObject& a, const game::LotObject& b) { return a.id < b.id; });
    for (const game::LotObject& dish : all) {
        if (dish.x >= 0 || dish.person || util::CleanForSpeech(dish.catalogName) != title) continue;
        for (const game::LotObject& food : all) {
            if (food.id == dish.id || game::ContainerOf(food.id) != dish.id) continue;
            if (n-- == 0) return world::DisplayName(food);
            break;
        }
    }
    return "";
}

// Whether w is on a page of the Sim or pet panel (a cTSWinProcUCPSubPanel: personality, job,
// chemistry, Petology...), where disabled buttons only show something.
bool OnSimPanelPage(Ptr w) {
    for (Ptr p = game::Parent(w), i = 0; p && i < 8; p = game::Parent(p), i++)
        if (Ptr proc = game::Proc(p)) {
            // Buy and build mode's panels sit in the same sub-panel: their undo and redo, disabled
            // with nothing to undo, are buttons (they were read as news on entering buy mode).
            std::string cls = game::ClassName(proc);
            if (cls == "cTSWinProcBuyPanel" || cls == "cTSWinProcBuildPanel" || cls == "cTSWinProcBuildBusinessPanel" ||
                cls == "cTSWinProcSellPanel" || cls.find("Catalog") != std::string::npos)
                return false;
            if (game::IsKindOf(proc, "cTSWinProcUCPSubPanel")) return true;
        }
    return false;
}

// An unlabelled meter (cTSWinProcStepFillBar) inside w's box among its siblings: the fitness bar
// under the "Forma física" button. 0 when none.
Ptr MeterUnder(Ptr w) {
    RECT r = game::Area(w);
    for (Ptr s : game::Children(game::Parent(w))) {
        int step, steps;
        if (s == w || !game::Visible(s) || !game::StepBar(s, &step, &steps) || !StepBarLabels(s).empty()) continue;
        RECT b = game::Area(s);
        if (b.left >= r.left && b.right <= r.right && b.top >= r.top && b.bottom <= r.bottom) return s;
    }
    return 0;
}

// The job panel's mark on a skill bar (its child 5, a 9-pixel bitmap): the level the next promotion
// asks for, drawn at (level - 1) tenths of the bar and hidden when it asks nothing (the panel's
// update 0xa065a98d; shown only with a job below its top level). 0 when there is none.
int PromotionNeeds(Ptr bar, int steps) {
    RECT b = game::Area(bar);
    int width = b.right - b.left;
    if (steps <= 0 || width <= 0) return 0;
    for (Ptr c : game::Children(bar)) {
        if (game::WinId(c) != 5 || !game::Visible(c)) continue;
        RECT m = game::Area(c);
        int cell = width / steps;
        return cell > 0 ? (m.left + cell / 2) / cell + 1 : 0;
    }
    return 0;
}

// The nearest text above a window, overlapping it horizontally, among the windows beside it or
// beside its container (screen coordinates); empty when none is close.
std::string HeadingAbove(Ptr w, bool buttons = false) {
    RECT r = game::ScreenRect(w);
    std::string best;
    int bestGap = 120;
    Ptr parent = game::Parent(w);
    for (Ptr scope : {parent, game::Parent(parent)}) {
        if (!scope) continue;
        for (Ptr s : game::Children(scope)) {
            bool heading = game::IsText(s) || (buttons && game::IsButton(s) && game::CaptionShown(s));
            if (s == w || s == parent || !game::Visible(s) || !heading) continue;
            RECT t = game::ScreenRect(s);
            int gap = r.top - t.bottom;
            if (gap < -4 || gap > bestGap || t.right <= r.left || t.left >= r.right) continue;
            std::string text = util::CleanForSpeech(game::Caption(s));
            if (text.empty() || text.size() > 40) continue;
            best = text;
            bestGap = gap;
        }
    }
    return best;
}

// The text just above w whose middle is nearest w's middle: of two headings side by side over a
// row of cells ("Me pone:" over two, "Me corta:" over one), the one each cell sits under, though
// the headings' boxes overlap the cell between them. Without its closing colon; empty when none.
std::string NearestHeadingAbove(Ptr w) {
    RECT r = game::ScreenRect(w);
    LONG mid = (r.left + r.right) / 2;
    std::string best;
    LONG bestDistance = LONG_MAX;
    Ptr parent = game::Parent(w);
    for (Ptr scope : {parent, game::Parent(parent)}) {
        if (!scope) continue;
        for (Ptr s : game::Children(scope)) {
            if (s == w || s == parent || !game::Visible(s) || !game::IsText(s)) continue;
            RECT t = game::ScreenRect(s);
            int gap = r.top - t.bottom;
            if (gap < -8 || gap > 60 || t.right <= r.left || t.left >= r.right) continue;
            std::string text = util::CleanForSpeech(game::Caption(s));
            while (!text.empty() && (text.back() == ':' || text.back() == ' ')) text.pop_back();
            if (text.empty() || text.size() > 40) continue;
            LONG distance = std::abs((t.left + t.right) / 2 - mid);
            if (distance >= bestDistance) continue;
            best = text;
            bestDistance = distance;
        }
    }
    return best;
}

// A turn-on slot (TurnOnCell). The thumbnail procs are kept by their panels, not hung on the
// cells (seen live 2026-12-05: the cells have no proc), so the cells are known by their ids: the
// chemistry page's 0x1001-0x1003 under cTSWinProcPanelChemistry; Create a Sim's and the dialogs'
// 0x8001 / 0x9001 / 0xa001 holding their button (id + 1 or + 3).
bool IsTurnOnCell(Ptr w, const std::vector<Ptr>& kids) {
    std::string proc = game::ProcClass(w);
    if (proc == "cTSWinProcTurnOnOffThumbnail" || proc == "cTSWinProcChemistryThumbnail") return true;
    uint32_t id = game::WinId(w);
    if (id >= 0x1001 && id <= 0x1003) {
        for (Ptr p = game::Parent(w), i = 0; p && i < 3; p = game::Parent(p), i++)
            if (game::ProcClass(p) == "cTSWinProcPanelChemistry") return true;
        return false;
    }
    if (id != 0x8001 && id != 0x9001 && id != 0xa001) return false;
    for (Ptr k : kids)
        if (game::IsButton(k) && (game::WinId(k) == id + 1 || game::WinId(k) == id + 3)) return true;
    return false;
}

// A row of a pet's personality (the Petology page, the adoption dialog: UI 0xfeed2008 "simstat
// sub" rows 0x1000-0x1004): a bar with three marks, BMPs 1, 2 and 3, one of them shown. The
// game (0xa07c6bb6 / 0xa07c6c61) shows 1 when the pair's first bit of person data 199 is set
// (the left trait: Genio), 3 for the second (the right one: Bobo), 2 for neither (between).
// Returns the mark shown (1-3), 0 when w is no such row.
int PetTraitMark(Ptr w) {
    if (game::IsButton(w) || game::IsText(w)) return 0;
    std::vector<Ptr> kids = game::Children(w);
    int shown = 0, marks = 0;
    for (Ptr k : kids) {
        uint32_t id = game::WinId(k);
        if (id < 1 || id > 3 || game::IsButton(k) || game::IsText(k) || !game::Children(k).empty()) continue;
        marks |= 1 << id;
        if (game::Visible(k)) shown = shown ? -1 : static_cast<int>(id);
    }
    return marks == 0xe && kids.size() <= 6 && shown > 0 ? shown : 0;
}

// The trait names on a pet trait row's sides, left then right (cTSWinTextLabels beside it).
bool PetTraitNames(Ptr row, Ptr* left, Ptr* right) {
    RECT r = game::Area(row);
    *left = *right = 0;
    for (Ptr s : game::Children(game::Parent(row))) {
        if (s == row || !game::Visible(s) || !game::IsKindOf(s, "cTSWinTextLabel")) continue;
        RECT t = game::Area(s);
        LONG mid = (t.top + t.bottom) / 2;
        if (mid < r.top - 6 || mid > r.bottom + 6) continue;
        if (t.right <= r.left + 4 && (!*left || t.right > game::Area(*left).right)) *left = s;
        if (t.left >= r.right - 4 && (!*right || t.left < game::Area(*right).left)) *right = s;
    }
    return *left && *right;
}

// The text on w's row (its vertical span overlaps w's), nearest beside it: the volume sliders'
// names ("Música" right of its bar), the mute buttons' rows. Searched in w's parent and the one
// above it (the mute buttons sit in a frame of their own).
std::string RowLabel(Ptr w) {
    RECT r = game::ScreenRect(w);
    std::string best;
    int bestGap = 400;
    Ptr parent = game::Parent(w);
    for (Ptr scope : {parent, game::Parent(parent)}) {
        if (!scope) continue;
        for (Ptr s : game::Children(scope)) {
            if (s == w || s == parent || !game::Visible(s) || !game::IsText(s)) continue;
            RECT t = game::ScreenRect(s);
            int overlap = std::min(r.bottom, t.bottom) - std::max(r.top, t.top);
            if (overlap < (std::min(r.bottom - r.top, t.bottom - t.top) + 1) / 2) continue;
            int gap = t.left >= r.right ? t.left - r.right : r.left >= t.right ? r.left - t.right : 0;
            std::string text = util::CleanForSpeech(game::Caption(s));
            if (text.empty() || text.size() > 40 || gap >= bestGap) continue;
            best = text;
            bestGap = gap;
        }
    }
    return best;
}

// A standing scroll bar with words beside it ("Menos" at its top, "Más" at its bottom: Suavizar
// bordes) is a slider; a list's has none.
bool StandingSlider(Ptr w) {
    RECT r = game::ScreenRect(w);
    for (Ptr s : game::Children(game::Parent(w))) {
        if (s == w || !game::Visible(s) || !(game::IsText(s) || (game::IsButton(s) && game::CaptionShown(s)))) continue;
        RECT t = game::ScreenRect(s);
        bool beside = t.top >= r.top - 4 && t.bottom <= r.bottom + 4;
        int gap = t.left >= r.right ? t.left - r.right : r.left >= t.right ? r.left - t.right : 0;
        if (beside && gap < 60 && !util::CleanForSpeech(game::Caption(s)).empty()) return true;
    }
    return false;
}

// Create a Pet's containers of a few buttons each (UI 0xfeedca01, 0xfeedca05, 0xfeedca06), by their
// design-time captions: nav/describe.cpp names them.
bool PetSection(Ptr w) {
    static const char* const kCaptions[] = {"Species", "Age (Dog)", "Age (Cat)", "Fur Controls (Dog)",
                                            "Fur Controls (Cat)", "Layer Controls", "Dog Icons", "Cat Icons"};
    std::string c = game::Caption(w);
    for (const char* k : kCaptions)
        if (c == k) return true;
    return false;
}

// A plain button that is the only one on among at least four alike (same flags but the on bit):
// the chosen one of a set (Create a Sim's aspiration and star sign, the options page shown).
// Plain buttons are also on for other reasons (Accept and Cancel after a press), hence the count.
bool ChosenAmongOthers(Ptr w) {
    if (!game::ButtonOn(w)) return false;
    // 0x1000 is the mouse holding it down; 0x2000 marks buy mode's chosen subcategory (0x2781 among
    // 0x780: "Sillas de comedor" was not said chosen).
    auto familyOf = [](Ptr b) { return (game::ButtonFlags(b) | 1) & ~0x3000u; };
    uint32_t family = familyOf(w);
    // Among the parent's buttons alike, then, when another set shares the parent (Create a Sim's
    // hair colours, ids 0x8800-0x8804, beside the outfit tabs whose chosen one is on too: no colour
    // was said chosen, 2026-12-12), among those numbered in the same series.
    uint32_t series = game::WinId(w) >> 8;
    // The buttons beside it; a button alone in its frame (each hair colour has one, with two
    // bitmaps) is compared with the buttons of the frames beside its frame.
    std::vector<Ptr> scope;
    for (Ptr s : game::Children(game::Parent(w)))
        if (s != w && game::IsButton(s)) scope.push_back(s);
    if (scope.empty()) {
        for (Ptr frame : game::Children(game::Parent(game::Parent(w))))
            for (Ptr s : game::IsButton(frame) ? std::vector<Ptr>{frame} : game::Children(frame))
                if (s != w && game::IsButton(s)) scope.push_back(s);
    }
    scope.push_back(w);
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1 && !series) break;
        int alike = 0, on = 0;
        for (Ptr s : scope) {
            if (!game::Visible(s) || !game::IsButton(s) || familyOf(s) != family) continue;
            if (pass == 1 && game::WinId(s) >> 8 != series) continue;
            alike++;
            if (game::ButtonOn(s)) on++;
        }
        // Create a Pet's small sections (age: adult and elder, 0x2781 and 0x780) hold two or three.
        // So do the three speeds and a family's portraits (one to eight): the one on was "botón" like
        // the rest in a family of three.
        bool few = PetSection(game::Parent(w)) || game::ProcClass(game::Parent(w)) == "cTSWinProcUCP" ||
                   game::ProcClass(game::Parent(game::Parent(w))) == "cTSWinProcSimChooser" || game::ProcClass(game::Parent(w)) == "cTSWinProcSimChooser";
        bool portrait = few && game::ProcClass(game::Parent(w)) != "cTSWinProcUCP" && !PetSection(game::Parent(w));
        if (alike >= (portrait ? 1 : few ? 2 : 4) && on == 1) return true;  // a family of one: its portrait
        if (on <= 1) break;  // one or none on: the series would not change that
    }
    return false;
}

struct Walker {
    Ptr root = 0;
    std::map<Ptr, Group> groups;
    std::vector<Ptr> order;  // group keys in discovery order

    void Add(Ptr container, Item it) {
        Ptr groupKey = GroupOf(container, root);
        // Create a Sim's hair page mixes, in one component, the hair colours, the outfit tabs and the
        // styles' grid (the player: colours and styles apart). The colours (ids 0x8800-0x8804) and the
        // outfit tabs (0x921bfda1...) each get a group of their own, keyed by a window of theirs:
        // the "Custom" colour, the "Everyday" tab (nav/describe.cpp names them).
        if (it.widget) {
            uint32_t id = game::WinId(it.widget);
            auto sibling = [](Ptr scope, uint32_t want) -> Ptr {
                for (Ptr s : game::Children(scope))
                    if (game::WinId(s) == want) return s;
                return 0;
            };
            if (!it.grid && PetSection(game::Parent(it.widget))) {
                // Create a Pet's small sections (species, age, coat type, the coat's layer
                // buttons, the body part tabs): each its own group, never the page's.
                groupKey = game::Parent(it.widget);
            } else if (game::WinId(game::Parent(it.widget)) == 0xfeedcacc) {
                // The coat's layers (CoatLayer): the list's own group, "Layers Grid".
                Ptr list = game::Parent(game::Parent(it.widget));
                groupKey = game::Caption(game::Parent(list)) == "Layers Grid" ? game::Parent(list) : list;
            } else if (id >= 0x8800 && id <= 0x8804) {
                Ptr component = id == 0x8804 ? game::Parent(it.widget) : game::Parent(game::Parent(it.widget));
                if (Ptr custom = sibling(component, 0x8804)) groupKey = custom;
            } else if ((id >= 0x921bfda1 && id <= 0x921bfda6) || (id >= 0x921bfdb0 && id <= 0x921bfdb2)) {
                if (Ptr everyday = sibling(game::Parent(it.widget), 0x921bfda1)) groupKey = everyday;
            } else if (Ptr collections = CollectionsKey(it.widget)) {
                // The collections (All, Collections, Add to / Remove from Collection, the custom
                // collections' row) of every bin: heads, Sims, clothes, breeds.
                groupKey = collections;
            } else if (id >= 0x4cb80000 && id <= 0x4cb8000f) {
                // The face page's part tabs (hair, brow, eyes, nose...) were mixed with the eyes'
                // adjustments (the player, 2026-12-07: each its own section). A pet's (dog's) too.
                if (Ptr first = sibling(game::Parent(it.widget), 0x4cb80000)) groupKey = first;
            } else if (id >= 0x4cb40000 && id <= 0x4cb4000f) {
                // A cat's part tabs.
                if (Ptr first = sibling(game::Parent(it.widget), 0x4cb40000)) groupKey = first;
            } else if (id == 0x0de60000 && game::IsText(it.widget)) {
                // A face part's heading ("Changer d'yeux") goes with the part tabs it follows, not
                // alone (its page is a wrapper of the components, which are groups of their own).
                Ptr page = game::Parent(it.widget), face = game::Parent(page);
                Ptr tabs = face ? sibling(face, 0x4cb80000) : 0;
                if (face && !tabs)
                    for (Ptr s : game::Children(face))
                        if (!tabs && game::Visible(s)) tabs = sibling(s, 0x4cb80000) ? sibling(s, 0x4cb80000) : sibling(s, 0x4cb40000);
                if (tabs && !CasComponent(page)) groupKey = tabs;
            } else if (id >= 0x6c6e0000 && id <= 0x6c6e0006) {
                // Step 4's tabs (jewelry, makeup, costume makeup, glasses, brows, stubble, beards)
                // were mixed with the makeup page's heading.
                if (Ptr first = sibling(game::Parent(it.widget), 0x6c6e0000)) groupKey = first;
            } else if (!it.grid) {
                // The clothes page (seen 2026-12-07) mixed in one group the tops / bottoms / full
                // outfits tabs (0x01000000-2), the outfit kinds (0x02000000-f: everyday, formal...),
                // the collections (0x6cfd0000-1, 0xecfd6f92) and the clothes' grid (0x10000000...).
                Ptr parent = game::Parent(it.widget);
                bool clothes = sibling(parent, 0x01000000) && sibling(parent, 0x02000000);
                if (clothes && id >= 0x01000000 && id <= 0x0100000f) groupKey = sibling(parent, 0x01000000);
                else if (clothes && id >= 0x02000000 && id <= 0x0200000f) groupKey = sibling(parent, 0x02000000);
                // (The collections: CollectionsKey above.)
            }
        }
        // Buy and build mode's panels keep their categories (and a category's subcategories, with
        // "Back") in a container of their own: a group apart from the tools, undo and the views,
        // which they were mixed with row by row. It keeps the panel's proc (a press moves to the
        // catalog as a tool's does) and is named "categories".
        bool categories = false;
        std::string panelProc = game::ProcClass(groupKey);
        if (it.widget && (panelProc == "cTSWinProcBuyPanel" || panelProc == "cTSWinProcBuildPanel" ||
                          panelProc == "cTSWinProcBuildBusinessPanel")) {
            Ptr child = it.widget;
            for (int depth = 0; child && game::Parent(child) != groupKey && depth < 8; depth++) child = game::Parent(child);
            if (child && child != it.widget && game::Parent(child) == groupKey && game::ProcClass(child).empty()) {
                groupKey = child;
                categories = true;
            }
        }
        auto found = groups.find(groupKey);
        if (found == groups.end()) {
            order.push_back(groupKey);
            Group g;
            g.key = groupKey;
            g.proc = categories ? panelProc : game::ProcClass(groupKey);
            if (categories) g.name = S(Str::GroupCategories);
            found = groups.emplace(groupKey, g).first;
        }
        found->second.items.push_back(std::move(it));
    }

    // A thumbnail: a container holding one button and one name (text or text field), such as a
    // neighborhood or a family in a picker. The button reads as the name, its tooltip as detail.
    bool Thumbnail(Ptr w, const std::vector<Ptr>& kids, Ptr groupKey) {
        Ptr button = 0, name = 0;
        int buttons = 0, names = 0;
        for (Ptr k : kids) {
            if (!game::Visible(k)) continue;
            // A label (cTSWinTextLabel) is a title, not a thumbnail's button: a puppy's job page
            // is "Cachorros y gatitos" over its description, read as one button before.
            if (game::IsKindOf(k, "cTSWinTextLabel")) return false;
            if (game::IsButton(k)) { button = k; buttons++; }
            else if (game::IsTextEdit(k) || game::IsText(k)) { name = k; names++; }
        }
        if (buttons != 1 || names != 1) return false;
        std::string text = game::IsTextEdit(name) ? game::TextEditText(name) : game::Caption(name);
        text = util::CleanForSpeech(text);
        if (text.empty() || !Overlaps(game::Area(button), game::Area(name))) return false;
        Item it;
        it.widget = button;
        it.role = Role::Button;
        it.label = text;
        std::string title, rest;
        SplitTip(game::Tooltip(button), &title, &rest);
        it.detail = rest.empty() ? title : title + ". " + rest;
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // A need on the needs panel (cTSWinProcMotiveBar): its label and its meter's fill.
    bool Motive(Ptr w, const std::vector<Ptr>& kids, Ptr groupKey) {
        if (game::ProcClass(w) != "cTSWinProcMotiveBar") return false;
        std::string name;
        int percent = -1;
        for (Ptr k : kids) {
            if (game::IsKindOf(k, "cTSWinTextLabel")) name = util::CleanForSpeech(game::Caption(k));
            int p;
            if (game::MeterPercent(k, &p)) percent = p;
        }
        if (name.empty() || percent < 0) return false;
        Item it;
        it.widget = w;
        it.role = Role::Text;
        it.label = util::Format(S(Str::MotiveValue), name.c_str(), percent);
        // Its arrows (the proc's +0xb0, -3..3: 0xa0622c37, static analysis 2026-12-08).
        int trend = game::Rd<int>(game::Proc(w) + game::addr::motivebar::kTrend, 0);
        if (trend >= -3 && trend <= 3 && trend != 0) it.label += std::string(", ") + live::TrendWord(trend);
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // A catalog product (a thumbnail of the buy mode catalog): its name, price and ratings; the
    // description goes to the details. Enter presses its button (picks it up).
    bool Product(Ptr w, const std::vector<Ptr>& kids, Ptr groupKey) {
        if (game::ProcClass(w) != "cTSWinProcCatalogThumbnail") return false;
        game::Product p;
        if (!game::ReadProduct(w, &p)) return true;
        Item it;
        it.role = Role::Product;
        for (Ptr k : kids)
            if (game::Visible(k) && game::IsButton(k)) it.widget = k;
        if (!it.widget) return true;
        it.label = util::CleanForSpeech(p.name.empty() ? p.internalName : p.name);
        it.value = util::CleanForSpeech(game::Tooltip(it.widget));
        // "2 por 1 casillas", the longer side first (it faces no way yet): in the Sims 1 mod a
        // tester wanted sizes to choose furniture for a room before placing it.
        if (p.isObject && p.across > 0)
            it.value += (it.value.empty() ? "" : ", ") +
                        util::Format(S(Str::ProductSize), std::max(p.across, p.deep), std::min(p.across, p.deep));
        for (int i = 0; i < game::kRatingCount; i++)
            if (p.ratings[i]) it.value += ", " + live::RatingName(i) + " " + std::to_string(p.ratings[i]);
        it.detail = util::CleanForSpeech(p.description);
        it.buyObject = p.isObject;
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // A cell of the Sim panel's aspiration or career rewards: the reward's catalog name, its price
    // in aspiration points and whether the Sim has them, the description in the details; Enter
    // presses the cell (found by static analysis, STRUCTS.md "Rewards"; the panel listed nameless
    // thumbnails before).
    bool Reward(Ptr w, const std::vector<Ptr>& kids, Ptr groupKey) {
        std::string proc = game::ProcClass(w);
        if (proc != "cTSWinProcAspirationRewardThumbnail" && proc != "cTSWinProcCareerRewardThumbnail") return false;
        game::Product p;
        if (!game::ReadRewardProduct(w, &p)) return false;
        Item it;
        it.role = Role::Product;
        for (Ptr k : kids)
            if (game::Visible(k) && game::IsButton(k) && (!it.widget || game::WinId(k) == kRewardCellButton)) it.widget = k;
        if (!it.widget) return true;
        it.label = util::CleanForSpeech(p.name.empty() ? p.internalName : p.name);
        if (proc == "cTSWinProcAspirationRewardThumbnail") {
            it.value = util::Format(S(Str::RewardPrice), util::Grouped(p.price).c_str());
            int points = 0, sim = game::SelectedSimId();
            if (sim && game::PersonDatum(sim, game::addr::person::kDataRewardPoints, &points) && p.price > points * 10)
                it.value += std::string(", ") + S(Str::CannotAfford);
        } else {
            // Every career's rewards are listed (OBJD function flag 0x800): the career is the one
            // whose JobData the reward's OBJD names, and the cell's button is enabled once the
            // Sim has unlocked it (0xa0778103; STRUCTS.md "Rewards catalogs").
            std::string career = p.careerJob && p.careerJob != p.guid ? game::CatalogName(p.careerJob) : "";
            if (!career.empty()) it.value = util::Format(S(Str::RewardCareer), util::CleanForSpeech(career).c_str());
            if (!game::Enabled(it.widget)) it.value += std::string(it.value.empty() ? "" : ", ") + S(Str::RewardLocked);
        }
        it.detail = util::CleanForSpeech(p.description);
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // A memory of the Sim panel's memories page (cTSWinProcMemoryThumbnail, UI 0x4906500a): its
    // button's tooltip is the memory's name; the game shows a good memory on a green background
    // (child 0xb, "green bg") and a bad one on a red one (0xa, "red bg"): its SetItem (0xa0788e1c)
    // shows one and hides the other from the memory instance's flag (+0x28, set by 0xa0557730 from
    // the memory token's property 0: 4, 5 and 6 are bad). A tester could not tell them apart.
    bool Memory(Ptr w, const std::vector<Ptr>& kids, Ptr groupKey) {
        if (game::ProcClass(w) != "cTSWinProcMemoryThumbnail") return false;
        Item it;
        bool good = false, bad = false;
        for (Ptr k : kids) {
            if (!game::Visible(k)) continue;
            if (game::IsButton(k)) it.widget = k;
            else if (game::WinId(k) == kMemoryGreen) good = true;
            else if (game::WinId(k) == kMemoryRed) bad = true;
        }
        std::string title, rest;
        if (it.widget) SplitTip(game::Tooltip(it.widget), &title, &rest);
        if (title.empty()) return false;  // read as any other window
        it.label = title;
        it.detail = rest;
        if (good != bad) it.value = S(good ? Str::MemoryGood : Str::MemoryBad);
        it.role = game::ButtonToggles(it.widget) ? Role::Toggle : Role::Button;
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // A turn-on or turn-off slot (Nightlife's chemistry): Create a Sim's and the growing-up and
    // ReNuYuSenso dialogs' (cTSWinProcTurnOnOffThumbnail, UI 0xcb980e83 / 0xcafe0045 / 0xcc16a49e:
    // slots 0x8001, 0x9001 turn-ons, 0xa001 the turn-off) and the Sim panel's chemistry page
    // (cTSWinProcChemistryThumbnail, UI 0x49064820 "chemistry sub": 0x1001, 0x1002, 0x1003). The
    // game puts the trait's name in the slot button's tooltip (SetItem 0xa06dd042 / 0xa0789a85,
    // slot 0x8c), so the slot read as the bare trait: a tester could not tell turn-ons from the
    // turn-off. It reads "Me pone: Gafas", the heading above it first ("Me corta: vacío").
    bool TurnOnCell(Ptr w, const std::vector<Ptr>& kids, Ptr groupKey) {
        if (!IsTurnOnCell(w, kids)) return false;
        std::string heading = NearestHeadingAbove(w);
        if (heading.empty()) return false;  // read as any other window
        Item it;
        std::string title, rest;
        for (Ptr k : kids) {
            if (!game::Visible(k) || !game::IsButton(k)) continue;
            std::string t, r;
            SplitTip(game::Tooltip(k), &t, &r);
            if (!it.widget || (title.empty() && !t.empty())) {
                it.widget = k;
                title = t;
                rest = r;
            }
        }
        if (!it.widget) return false;
        it.label = util::Format(S(Str::LabelValue), heading.c_str(), title.empty() ? S(Str::Blank) : title.c_str());
        it.detail = rest;
        it.role = Role::Button;
        // The chemistry page's slots only show: their buttons are disabled.
        if (!game::Enabled(it.widget)) it.role = Role::Text;
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // A pair of a pet's personality traits (PetTraitMark): "Genio", "Bobo" or "ni Genio ni Bobo",
    // the chosen trait's tooltip in the details. A pair has no number: the pet has one trait or
    // neither (person data 199's two bits); "entre Híper y Perezoso" made a tester ask for one. The names beside the row are left out
    // (Visit): a tester heard them as "no disponible" and could not tell which the pet had.
    bool PetTraitRow(Ptr w, Ptr groupKey) {
        int mark = PetTraitMark(w);
        if (!mark) return false;
        Ptr left, right;
        if (!PetTraitNames(w, &left, &right)) return false;
        std::string names[2], details[2];
        Ptr labels[2] = {left, right};
        for (int i = 0; i < 2; i++) {
            SplitTip(game::Tooltip(labels[i]), &names[i], &details[i]);
            if (names[i].empty()) names[i] = util::CleanForSpeech(game::Caption(labels[i]));
        }
        Item it;
        it.widget = w;
        it.role = Role::Text;
        if (mark == 1) it.label = names[0], it.detail = details[0];
        else if (mark == 3) it.label = names[1], it.detail = details[1];
        else it.label = util::Format(S(Str::PetTraitNeither), names[0].c_str(), names[1].c_str());
        if (it.label.empty()) return false;
        it.rect = game::ScreenRect(w);
        Add(groupKey, it);
        return true;
    }

    // The Sim panel's inventory page (cTSWinProcInventoryNew): its cells hold no names, so the
    // items are the Sim's inventory as the page shows it (game::SimInventory, the same filter):
    // "Teléfono móvil, 2"; Enter takes one out to place it (2026-11-10 tester feedback: there was no
    // way to take anything out).
    bool Inventory(Ptr k, Ptr groupKey) {
        if (game::ProcClass(k) != "cTSWinProcInventoryNew") return false;
        std::vector<game::InventoryItem> items;
        int sim = game::InventorySim(k);
        if (sim <= 0 || !game::SimInventory(sim, &items)) return false;
        for (const game::InventoryItem& i : items) {
            Item it;
            it.widget = k;
            it.role = Role::InventoryItem;
            it.number = i.token;
            it.label = util::CleanForSpeech(i.name.empty() ? util::Format("%08x", i.guid) : i.name);
            if (i.count > 1) it.value = std::to_string(i.count);
            it.rect = game::ScreenRect(k);
            Add(groupKey, it);
        }
        return true;
    }

    // A cell of FreeTime's lifetime aspiration benefits (the dialog cTSWinProcLTARewards, UI
    // 0x0bb40008, opened by the aspiration rewards' "Recompensas por aspiraciones vitales"; static
    // analysis, STRUCTS.md "Rewards catalogs"): cell id track << 16 | level, its one visible button
    // 0x10000000 | that, enabled when it can be chosen; marks 0xaa11 owned, 0xaa10 chosen (bought
    // on Accept), 0xaa0b locked. The cells had no names: the benefit's is the one the hover popup
    // shows, from "Controller - LTA Superpowers" STR# 0x95 ("Name|Description").
    bool LtaCell(Ptr k, const std::vector<Ptr>& kids, Ptr groupKey) {
        uint32_t id = game::WinId(k);
        int track = (int)(id >> 16), level = (int)(id & 0xffff);
        if (track < 1 || track > 4 || level < 1 || level > 4) return false;
        Ptr dialog = 0;
        for (Ptr w = game::Parent(k); w && !dialog; w = game::Parent(w))
            if (game::ProcClass(w) == "cTSWinProcLTARewards") dialog = w;
        if (!dialog) return false;
        Item it;
        bool owned = false, chosen = false, locked = false;
        for (Ptr c : kids) {
            if (!game::Visible(c)) continue;
            uint32_t cid = game::WinId(c);
            if (cid == (0x10000000u | id)) it.widget = c;
            else if (cid == 0xaa11) owned = true;
            else if (cid == 0xaa10) chosen = true;
            else if (cid == 0xaa0b) locked = true;
        }
        if (!it.widget) return true;
        // The benefit's row in STR# 0x95 (0xa0787345, BCON 0x1019 of the controller): the motives
        // and work columns are fixed, the aspiration ones follow the Sim's aspirations (the
        // dialog's proc: +0xb8 primary, +0xba secondary, -1 none).
        static const int kBcon[] = {7, 8, 1, 5, 2, 0, 0, 3, 0, 4, 6};
        Ptr proc = game::CompleteObject(game::Proc(dialog));
        int primary = game::Rd<int16_t>(proc + 0xb8, -1), secondary = game::Rd<int16_t>(proc + 0xba, -1);
        auto bcon = [](int i) { return i >= 0 && i < 11 ? kBcon[i] : -1; };
        int row = -1;
        if (track <= 2) row = kBcon[track - 1] * 4 + level;
        else if (track == 3 && bcon(primary + 2) >= 0) row = bcon(primary + 2) * 4 + level;
        else if (track == 4 && level == 1) row = secondary < 0 ? 37 : (bcon(secondary + 2) >= 0 ? 38 + bcon(secondary + 2) : -1);
        else if (track == 4 && bcon(secondary + 2) >= 0) row = bcon(secondary + 2) * 4 + level - 1;
        std::string text = row > 0 ? game::ObjectString(0x7ffa8f9f, 0x95, row - 1) : "";
        size_t bar = text.find('|');
        it.label = util::CleanForSpeech(bar == std::string::npos ? text : text.substr(0, bar));
        if (bar != std::string::npos) it.detail = util::CleanForSpeech(text.substr(bar + 1));
        if (it.label.empty()) it.label = util::Format(S(Str::LtaLevel), level);
        it.role = Role::Button;
        it.value = owned ? S(Str::LtaOwned) : chosen ? S(Str::LtaChosen) : locked || !game::Enabled(it.widget) ? S(Str::RewardLocked) : "";
        it.rect = game::ScreenRect(it.widget);
        Add(groupKey, it);
        return true;
    }

    // A grid of choices (Create a Sim's heads, hair, clothes: thumbnails whose captions are
    // resource keys, described by nav/cas_words.cpp): "short, gelled, black hair, 3 of 6".
    bool Grid(Ptr k, Ptr groupKey) {
        if (!game::IsKindOf(k, "cGZWinGrid")) return false;
        std::vector<Ptr> buttons;
        for (Ptr cell : game::Children(k)) {
            if (!game::Visible(cell)) continue;
            if (game::IsButton(cell)) buttons.push_back(cell);
            else
                for (Ptr c : game::Children(cell))
                    if (game::Visible(c) && game::IsButton(c)) buttons.push_back(c);
        }
        // A cell may show its name in a text field under the thumbnail (a pet's breed).
        auto cellName = [](Ptr button) -> std::string {
            Ptr cell = game::Parent(button);
            if (!cell) return "";
            for (Ptr c : game::Children(cell))
                if (game::Visible(c) && game::IsTextEdit(c)) return util::CleanForSpeech(game::TextEditText(c));
            return "";
        };
        if (buttons.empty()) return false;
        // A grid of ready-made face shapes: the part of the face it changes (its component's
        // hidden constants, UI 0xcb980e82), which its shapes are described by.
        std::vector<std::string> constants;
        if (Ptr component = game::Parent(k))
            for (Ptr c : game::Children(component))
                if (game::IsText(c)) constants.push_back(game::Caption(c));
        int region = cas::ArchetypeRegion(constants);
        // The jewelry page shows two grids at once for earrings, bracelets and rings, components
        // captioned "Left" (above) and "Right" (UI 0xcb980e85, "LeftRight"), each beside a button
        // of the same caption whose tooltip names the side: both landed in one group as "1 of 3",
        // numbered apart as "1 of 3 1" and "1 of 3 2" (heard 2026-12-07). Their cells without a
        // description of their own (the "no jewelry" one) say the side.
        std::string side;
        if (Ptr component = game::Parent(k)) {
            std::string cap = game::Caption(component);
            if (cap == "Left" || cap == "Right") {
                if (Ptr box = game::Parent(component))
                    for (Ptr c : game::Children(box)) {
                        if (c == component || !game::IsButton(c) || game::Caption(c) != cap) continue;
                        std::string tipTitle, tipRest;
                        SplitTip(game::Tooltip(c), &tipTitle, &tipRest);
                        side = tipTitle;
                    }
                if (side.empty()) side = S(cap == "Left" ? Str::CasJewLeft : Str::CasJewRight);
            }
        }
        std::sort(buttons.begin(), buttons.end(), [](Ptr a, Ptr b) {
            RECT ra = game::ScreenRect(a), rb = game::ScreenRect(b);
            return ra.top / 8 != rb.top / 8 ? ra.top < rb.top : ra.left < rb.left;
        });
        // The face page's cells hold a slider (cGZWinSlider, child 3): a fine adjustment's
        // (UI 0xcb980e52) between its two end buttons, read as one slider item in place of the
        // buttons; a ready-made shape's hidden one (UI 0xcb980e51, how much of the shape is
        // applied), which the shape's button keeps for Left/Right. STRUCTS.md "Create a Sim".
        auto cellSlider = [](Ptr cell) -> Ptr {
            for (Ptr c : game::Children(cell)) {
                if (game::IsKindOf(c, "cGZWinSlider")) return c;
                for (Ptr d : game::Children(c))
                    if (game::IsKindOf(d, "cGZWinSlider")) return d;
            }
            return 0;
        };
        std::map<Ptr, Ptr> sliderOf;     // button -> its cell's slider
        std::set<Ptr> adjustments;       // the first button of each adjustment cell
        {
            std::set<Ptr> cellsSeen;
            std::vector<Ptr> kept;
            for (Ptr b : buttons) {
                Ptr cell = game::Parent(b);
                Ptr s = cell != k ? cellSlider(cell) : 0;
                if (s) {
                    int inCell = 0;
                    for (Ptr o : buttons) inCell += game::Parent(o) == cell;
                    if (inCell >= 2 && game::Visible(s)) {
                        if (!cellsSeen.insert(cell).second) continue;  // its other end
                        adjustments.insert(b);
                        sliderOf[b] = s;
                    } else if (inCell == 1) {
                        sliderOf[b] = s;
                    }
                }
                kept.push_back(b);
            }
            buttons.swap(kept);
        }
        for (size_t i = 0; i < buttons.size(); i++) {
            if (adjustments.count(buttons[i])) {
                Ptr s = sliderOf[buttons[i]];
                std::string title, rest;
                SplitTip(game::Tooltip(buttons[i]), &title, &rest);
                if (title.empty()) title = cas::DescribeThumbnail(game::Caption(buttons[i]), region);
                Item it;
                it.widget = s;
                it.slider = s;
                it.role = Role::Slider;
                it.grid = k;
                it.rect = game::ScreenRect(s);
                it.label = title;
                it.choice = title;
                it.detail = rest;
                it.value = FaceSliderValue(s, title);
                Add(groupKey, it);
                continue;
            }
            Item it;
            it.widget = buttons[i];
            it.role = Role::Toggle;
            it.grid = k;
            it.rect = game::ScreenRect(buttons[i]);
            std::string title, rest;
            SplitTip(game::Tooltip(buttons[i]), &title, &rest);
            it.label = util::Format(S(Str::ValueOfMax), (int)i + 1, (int)buttons.size());
            if (!side.empty()) {
                std::string own = cas::DescribeThumbnail(game::Caption(buttons[i]), region);
                if (own.empty()) it.label = side + ", " + it.label;  // a described piece says its side itself
                else if (title.empty()) title = own;
            }
            if (title.empty()) title = cellName(buttons[i]);
            if (title.empty()) title = cas::DescribeThumbnail(game::Caption(buttons[i]), region);
            if (title.empty()) {
                // Development: what such a thumbnail carries, once each, to find its words.
                static std::set<std::string> logged;
                Ptr cellW = game::Parent(buttons[i]);
                std::string what = game::ClassName(buttons[i]) + " id " + std::to_string(game::WinId(buttons[i])) + " caption '" +
                                   game::Caption(buttons[i]) + "' tip '" + game::Tooltip(buttons[i]) + "' cell " +
                                   game::ClassName(cellW) + " '" + game::Caption(cellW) + "' grid '" + game::Caption(k) + "'";
                if (logged.size() < 400 && logged.insert(what).second) LogVerbose("grid thumbnail without words: %s", what.c_str());
            }
            // A cell with two buttons of one meaning (a face adjustment's two ends, each side of
            // its slider): which end. Not yet seen in the game.
            Ptr cell = game::Parent(buttons[i]);
            if (!title.empty() && cell != k) {
                std::vector<Ptr> pair;
                for (Ptr b : buttons)
                    if (game::Parent(b) == cell) pair.push_back(b);
                if (pair.size() == 2 && cas::DescribeThumbnail(game::Caption(pair[0])) == cas::DescribeThumbnail(game::Caption(pair[1]))) {
                    Ptr other = pair[0] == buttons[i] ? pair[1] : pair[0];
                    bool left = game::ScreenRect(buttons[i]).left < game::ScreenRect(other).left;
                    title += std::string(", ") + S(left ? Str::CasEndLeft : Str::CasEndRight);
                }
            }
            it.choice = title;
            if (!title.empty()) it.label = title + ", " + it.label;
            it.detail = rest;
            // A ready-made shape: how much of it is applied (its hidden slider), when any.
            auto shape = sliderOf.find(buttons[i]);
            if (shape != sliderOf.end()) {
                it.slider = shape->second;
                int value, lo, hi;
                if (game::Slider(it.slider, &value, &lo, &hi) && value > lo) it.value = FaceSliderValue(it.slider);
            }
            Add(groupKey, it);
        }
        return true;
    }

    // A layer of Create a Pet's coat (UI 0xfeedcacc in the "Layers Grid", 0xfeedca05): a "Select
    // Layer" button (0xaa) and a name button (0xcc) holding the layer's name in a text field. One
    // item: the name (else "layer 2"), pressing selects it; the colour and markings grids then
    // change that layer. Not yet seen in the game.
    bool CoatLayer(Ptr k, Ptr groupKey) {
        if (game::WinId(k) != 0xfeedcacc) return false;
        Ptr select = 0, nameButton = 0;
        for (Ptr c : game::Children(k)) {
            if (!game::Visible(c) || !game::IsButton(c)) continue;
            if (game::WinId(c) == 0xaa) select = c;
            else if (game::WinId(c) == 0xcc) nameButton = c;
        }
        if (!select && !nameButton) return false;
        std::string name;
        if (nameButton)
            for (Ptr c : game::Children(nameButton))
                if (game::IsTextEdit(c)) name = util::CleanForSpeech(game::TextEditText(c));
        Ptr list = game::Parent(k);
        int number = 1;
        for (Ptr s : game::Children(list))
            if (s != k && game::WinId(s) == 0xfeedcacc && game::Visible(s) && game::Area(s).top < game::Area(k).top) number++;
        Item it;
        it.widget = select ? select : nameButton;
        it.role = Role::Toggle;
        it.label = name.empty() ? util::Format(S(Str::PetLayer), number) : name;
        std::string title, rest;
        SplitTip(game::Tooltip(nameButton ? nameButton : select), &title, &rest);
        it.detail = rest.empty() ? title : title + ". " + rest;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A personality bar: its value, named by the two traits beside it ("de Gruñón a Cordial").
    // The "total" bar (the points left) is read with the bars, not on its own.
    bool StepBarItem(Ptr k, Ptr parent, Ptr groupKey) {
        int step, steps;
        if (!game::StepBar(k, &step, &steps)) return false;
        if (game::Caption(k) == "total") return true;
        RECT r = game::Area(k);
        std::string left, right, leftRest, rightRest;
        for (Ptr s : game::Children(parent)) {
            if (!game::Visible(s) || !game::IsKindOf(s, "cTSWinTextLabel")) continue;
            RECT l = game::Area(s);
            if (RowBar(s) != k) continue;  // another row
            std::string title, rest;
            SplitTip(game::Tooltip(s), &title, &rest);
            if (title.empty()) title = util::CleanForSpeech(game::Caption(s));
            if (l.right <= r.left + 4) left = title, leftRest = rest;
            else if (l.left >= r.right - 4) right = title, rightRest = rest;
        }
        // Each trait's description after its name, the left one first (the window order put the
        // right one first: a tester heard "the next trait's" description).
        std::string detail;
        if (!leftRest.empty()) util::AppendSentence(detail, left + ": " + leftRest);
        if (!rightRest.empty()) util::AppendSentence(detail, right + ": " + rightRest);
        // A bar without both trait names is a meter (the age's days) or a part of another bar.
        if (left.empty() || right.empty()) return true;
        // Only Create a Sim (where the points left show on a "total" bar) lets them change; the
        // Sim panel's personality page shows them read-only.
        bool editable = false;
        for (Ptr s : game::Children(parent))
            if (game::Visible(s) && game::Caption(s) == "total" && game::ProcClass(s) == "cTSWinProcStepFillBar") editable = true;
        Item it;
        it.widget = k;
        it.role = editable ? Role::Slider : Role::Text;
        it.step = step;
        it.steps = steps;
        it.label = util::Format(S(Str::SliderRange), left.c_str(), right.c_str());
        if (!editable) it.label = util::Format(S(Str::LabelValue), it.label.c_str(), util::Format(S(Str::ValueOfMax), step, steps).c_str());
        it.detail = detail;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A list box (destinations, saved games...): every row, scrolled out of view too; Enter
    // selects one (a press on its row, as a click).
    bool ListBox(Ptr k, Ptr groupKey) {
        std::vector<game::ListRow> rows;
        if (!game::ListBoxRows(k, &rows)) return false;
        for (const game::ListRow& r : rows) {
            if (r.text.empty()) continue;
            Item it;
            it.widget = r.window;
            it.role = Role::ListRow;
            it.label = util::CleanForSpeech(r.text);
            it.on = r.selected;
            it.rect = game::ScreenRect(k);  // all rows share it: the stable sort keeps their order
            Add(groupKey, it);
        }
        return true;
    }

    // The icons of a person on the relationships panel, in the game's words (a tester heard only
    // the numbers): cTSWinProcRelationshipThumbnail (0xa0660f5c and the functions it calls, static
    // analysis 2026-12-08) shows or hides one window per icon. The relationship kinds, 0xa5 crush,
    // 0xa6 friend, 0xa7 married / engaged / going steady / love, 0xa8 best friends forever / best
    // friend / enemy, are cells of one strip, and the game writes each one's name into the
    // window's caption (Live.package STR# 0x84) as it shows it. The others are their own pictures:
    // 0xab family, 0xc0..0xc4 chemistry (bad, none, mild, medium, strong; Live STR# 0xd3), the pet
    // bits (Live STR# 0xe9), a pet's gender (CAS STR# 0x85), 0xf0 / 0xfa Nightlife's furious and
    // contact (the fading strip; the meaning from the strings beside them, not seen).
    static std::string RelationshipIcons(Ptr thumb) {
        struct Icon {
            uint32_t id;
            const char* file;  // 0: the caption the game wrote
            unsigned table;
            int index;
        };
        static const Icon kIcons[] = {
            {0xa5, 0, 0, 0},  {0xa6, 0, 0, 0},  {0xa7, 0, 0, 0},  {0xa8, 0, 0, 0},
            {0xab, "Live.package", 0x84, 34},   {0xc7, "Live.package", 0x84, 34},
            {0xc0, "Live.package", 0xd3, 18},   {0xc2, "Live.package", 0xd3, 15},
            {0xc3, "Live.package", 0xd3, 16},   {0xc4, "Live.package", 0xd3, 17},
            {0xc6, "Live.package", 0xe9, 10},   {0xcb, "Live.package", 0xe9, 14},
            {0xc5, "Live.package", 0xe9, 6},    {0xc8, "Live.package", 0xe9, 18},
            {0xcd, "Live.package", 0xe9, 20},   {0xcc, "Live.package", 0xe9, 0},
            {0xc9, "CAS.package", 0x85, 0},     {0xca, "CAS.package", 0x85, 1},
            {0xf0, "Live.package", 0x84, 37},   {0xfa, "Live.package", 0x84, 36},
        };
        std::vector<Ptr> kids = game::Children(thumb);
        std::string out;
        std::vector<std::string> said;
        for (const Icon& icon : kIcons) {
            for (Ptr c : kids) {
                if (game::WinId(c) != icon.id || !game::Visible(c)) continue;
                std::string name = icon.file ? game::GameString(icon.file, icon.table, icon.index) : game::Caption(c);
                name = util::CleanForSpeech(name);
                if (name.empty() || std::find(said.begin(), said.end(), name) != said.end()) continue;
                said.push_back(name);
                out += (out.empty() ? "" : ", ") + name;
            }
        }
        return out;
    }

    // A person of the relationships panel: the name (its button's tooltip) and the two numbers the
    // thumbnail shows, the daily relationship above the bars and the lifetime one below.
    bool Relationship(Ptr k, Ptr groupKey) {
        if (game::ProcClass(k) != "cTSWinProcRelationshipThumbnail") return false;
        Ptr button = 0;
        std::vector<std::pair<int, std::string>> numbers;  // by height
        for (Ptr c : game::Children(k)) {
            if (!game::Visible(c)) continue;
            if (game::IsButton(c)) button = c;
            else if (game::IsText(c)) numbers.push_back({game::Area(c).top, util::CleanForSpeech(game::Caption(c))});
        }
        if (!button) return true;
        std::sort(numbers.begin(), numbers.end());
        std::string icons = RelationshipIcons(k);
        std::string title, rest;
        SplitTip(game::Tooltip(button), &title, &rest);
        Item it;
        it.widget = button;
        it.role = Role::Button;
        it.label = title;
        if (numbers.size() >= 2)
            it.label = util::Format(S(Str::RelationshipValues), title.c_str(), numbers[0].second.c_str(),
                                    numbers[1].second.c_str());
        if (!icons.empty()) it.label += ", " + icons;
        it.detail = rest;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A slider (cGZWinScrollbar2) with a name: a level bar (the volumes) by the text on its row,
    // a standing one (Suavizar bordes) by the heading above. A list's scroll bar has neither and is
    // left out (its list is read whole).
    bool ScrollSlider(Ptr k, Ptr groupKey) {
        int value, lo, hi, page;
        if (!game::Scrollbar(k, &value, &lo, &hi, &page)) return false;
        RECT r = game::Area(k);
        bool level = r.right - r.left > r.bottom - r.top;
        std::string name = level ? RowLabel(k) : StandingSlider(k) ? HeadingAbove(k, true) : "";
        if (name.empty() || hi <= lo) return true;
        Item it;
        it.widget = k;
        it.role = Role::Slider;
        it.step = value - lo;
        it.steps = hi - lo;
        it.label = name;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A game string with one "%s" or "%d" filled in (the game's own phrasing in every language).
    static std::string FillGameString(std::string text, const std::string& value) {
        size_t at = text.find("%s");
        if (at == std::string::npos) at = text.find("%d");
        if (at != std::string::npos) text.replace(at, 2, value);
        return util::CleanForSpeech(text);
    }

    // Two texts read one after the other, with one full stop between them.
    static std::string JoinSentences(std::string a, const std::string& b) {
        while (!a.empty() && a.back() == ' ') a.pop_back();
        if (a.empty() || b.empty()) return a.empty() ? b : a;
        char last = a.back();
        return a + (last == '.' || last == '!' || last == '?' ? " " : ". ") + b;
    }

    // A Sim's first name, for the game's "%s's ..." texts.
    static std::string SimFirstName(int sim) {
        game::LotObject o;
        if (!game::ReadLotObject(sim, &o)) return "";
        std::string name = world::DisplayName(o);
        size_t space = name.find(' ');
        return space == std::string::npos ? name : name.substr(0, space);
    }

    // The aspiration level's name the meter's popup shows (0xa075a5be): Live.package STR# 0x9a
    // adults, 0x9c teens, 0x9d elders, 0x9b children, 13 entries an aspiration (6 levels, male then
    // female, a blank) from Romance; the primary aspiration (person data 46 without the
    // secondary); the age from person data 58 (the person's slots 40..45: 2, 3..15, 16..18,
    // 19..50, above 50) for humans (186 = 0).
    static std::string AspirationMoniker(int sim, int level) {
        if (level < 0 || level > 5) return "";
        int age = 0, species = 0, gender = 0, bits = 0;
        if (!game::PersonDatum(sim, game::addr::person::kDataAge, &age)) return "";
        game::PersonDatum(sim, game::addr::person::kDataSpecies, &species);
        game::PersonDatum(sim, game::addr::person::kDataGender, &gender);
        game::PersonDatum(sim, game::addr::person::kDataAspiration, &bits);
        if (species != 0) return "";
        int secondary = game::SecondaryAspiration(sim);
        int primary = secondary > 0 ? (bits ^ secondary) : bits;
        unsigned table = 0;
        int base = 0;  // 1-based, as the game's string call takes it
        if (age >= 2 && age <= 15) {
            table = 0x9b;
            base = age == 2 ? 1 : 14;
        } else {
            table = age >= 19 && age <= 50 ? 0x9a : age >= 16 && age <= 18 ? 0x9c : age > 50 ? 0x9d : 0;
            static const struct { int bit, base; } kBases[] = {{1, 1}, {2, 14}, {4, 40}, {0x10, 27}, {0x20, 53}, {0x80, 66}, {0x100, 79}};
            for (const auto& b : kBases)
                if (primary == b.bit) base = b.base;
        }
        if (!table || !base) return "";
        return util::CleanForSpeech(game::GameString("Live.package", table, base - 1 + 2 * level + (gender == 1 ? 1 : 0)));
    }

    // "Lo que Ana más desea en la vida: Alcanzar la cima de la carrera de Medicina. <blurb>": the
    // lifetime want as the aspiration meter's popup names it (Live.package STR# 0x9f [7]).
    static std::string LifetimeWantText(int sim, const game::AspirationState& a) {
        if (a.lifetimeWant.empty()) return "";
        std::string head = FillGameString(game::GameString("Live.package", 0x9f, 7), SimFirstName(sim));
        std::string line = head.empty() ? util::CleanForSpeech(a.lifetimeWant) : head + " " + util::CleanForSpeech(a.lifetimeWant);
        return JoinSentences(line, util::CleanForSpeech(a.lifetimeBlurb));
    }

    // The live panel's aspiration meter (a gradient bar captioned "aspiration bar", -100..100,
    // person data 160): read as a percentage among the panel's items (a tester did not know how
    // the Sim's aspiration stood).
    bool AspirationMeter(Ptr k, Ptr groupKey) {
        if (game::Caption(k) != "aspiration bar") return false;
        int percent;
        if (!game::MeterPercent(k, &percent)) return true;
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.label = util::Format(S(Str::AspirationMeter), percent);
        // The meter's colour is the game's aspiration level ("Aspiration - Get Level", global
        // BHAV 0x351: the score, person data 160, against the global BCON 0x13e [26..30] = 75, 50,
        // 25, 0, -50; levels 6 to 1): platinum, gold, the greens, red. A tester asked for it.
        // From the bar itself (-100..100): person data 160 set by hand left the bar as it was
        // (seen live 2026-12-05), so the level follows what the screen shows.
        int score = percent * 2 - 100;
        static const Str kLevels[] = {Str::AspirationLevel1, Str::AspirationLevel2, Str::AspirationLevel3,
                                      Str::AspirationLevel4, Str::AspirationLevel5, Str::AspirationLevel6};
        int level = score >= 75 ? 5 : score >= 50 ? 4 : score >= 25 ? 3 : score >= 0 ? 2 : score >= -50 ? 1 : 0;
        it.label += std::string(", ") + S(kLevels[level]);
        // What sighted players get by pointing at the meter (its popup, UI 0x4906502a; a tester
        // asked for "the bar's message" as the influence meter's): the level's name ("Don Juan
        // (Gold)"), the lifetime want, the meter's description. Enter says it.
        int sim = game::SelectedSimId();
        game::AspirationState a;
        if (sim && game::ReadAspirationState(sim, &a)) {
            std::string name = SimFirstName(sim);
            std::string moniker = AspirationMoniker(sim, a.level);
            if (!moniker.empty()) {
                if (a.score >= 75) moniker += " " + util::CleanForSpeech(game::GameString("Live.package", 0x91, 38));
                else if (a.score >= 50) moniker += " " + util::CleanForSpeech(game::GameString("Live.package", 0x91, 37));
                it.label += ", " + moniker;
                it.detail = JoinSentences(it.detail,
                                          FillGameString(game::GameString("Live.package", 0x91, 23), name) + " " + moniker);
            }
            it.detail = JoinSentences(it.detail, LifetimeWantText(sim, a));
        }
        it.detail = JoinSentences(it.detail, util::CleanForSpeech(game::GameString("Live.package", 0x91, 32)));
        it.detail = JoinSentences(it.detail, util::CleanForSpeech(game::GameString("Live.package", 0x91, 33)));
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // The live panel's mood meter ("needs meter - collapsed" / "- expanded", 0x49064803 / 04, a
    // gradient bar -100..100 like the aspiration bar): a tester missed the Sims 1 mod's mood ("is
    // the Sim fine, neutral or bad"). "El medidor del estado de ánimo: 70 por ciento, bueno"; Enter
    // says the popup's text (Live.package STR# 0x86 [14] its title, [12] its text; a pet's 0xe8 [29]).
    bool MoodMeter(Ptr k, Ptr groupKey) {
        std::string caption = game::Caption(k);
        if (caption != "needs meter - collapsed" && caption != "needs meter - expanded") return false;
        int percent;
        if (!game::Visible(k) || !game::MeterPercent(k, &percent)) return true;
        int score = percent * 2 - 100;
        std::string title = util::CleanForSpeech(game::GameString("Live.package", 0x86, 14));
        if (title.empty()) title = S(Str::MoodMeterName);
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.label = util::Format(S(Str::MotiveValue), title.c_str(), percent) + ", " +
                   S(score >= 10 ? Str::MoodWordGood : score <= -10 ? Str::MoodWordBad : Str::MoodWordNeutral);
        int sim = game::SelectedSimId(), species = 0;
        bool pet = sim && game::PersonDatum(sim, game::addr::person::kDataSpecies, &species) && species != 0;
        it.detail = pet ? util::CleanForSpeech(game::GameString("Live.package", 0xe8, 29))
                        : JoinSentences(util::CleanForSpeech(game::GameString("Live.package", 0x86, 12)),
                                        util::CleanForSpeech(game::GameString("Live.package", 0x86, 13)));
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // University's influence meter (the live panel's "Influence Bar", one "capacity N influence"
    // bar shown per level): a tester could not read it, nor the name the game gives the Sim's
    // influence ("Manipulador discreto", the popup sighted players get by pointing at it).
    // "El medidor de influencia: Manipulador discreto, 40 por ciento"; Enter says the popup's
    // texts. The name and score from person data (addresses.h person).
    bool InfluenceMeter(Ptr k, Ptr groupKey) {
        if (game::Caption(k) != "Influence Bar") return false;
        int sim = game::SelectedSimId(), level = 0, gender = 0, score = 0, minimum = 0;
        if (!sim || !game::PersonDatum(sim, game::addr::person::kDataInfluenceLevel, &level)) return true;
        game::PersonDatum(sim, game::addr::person::kDataGender, &gender);
        game::PersonDatum(sim, game::addr::person::kDataInfluenceScore, &score);
        game::PersonDatum(sim, game::addr::person::kDataInfluenceMinimum, &minimum);
        level = std::clamp(level, 0, 4);
        int percent = -1;
        for (Ptr c : game::Children(k)) {  // the bar of the Sim's level, its fill
            if (!game::Visible(c)) continue;
            for (Ptr g : game::Children(c))
                if (game::MeterPercent(g, &percent)) break;
            if (percent < 0) game::MeterPercent(c, &percent);
            if (percent >= 0) break;
        }
        if (percent < 0) percent = std::clamp(std::max(score, minimum) * 100 / ((level + 1) * 15), 0, 100);
        std::string title = util::CleanForSpeech(game::GameString("Live.package", 0x9f, 0));
        std::string name = util::CleanForSpeech(game::GameString("Live.package", 0x9e, level * 2 + (gender == 1 ? 1 : 0)));
        if (title.empty()) return true;
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.label = util::Format(S(Str::MotiveValue), (name.empty() ? title : title + ": " + name).c_str(), percent);
        it.detail = FillGameString(game::GameString("Live.package", 0x9f, 10), std::to_string(std::max(score, minimum)));
        std::string about = util::CleanForSpeech(game::GameString("Live.package", 0x9f, 1));
        it.detail = JoinSentences(it.detail, about);
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // FreeTime's lifetime aspiration meter (the live panel's "LTA bar"): the level's name and how
    // full it is, "El medidor de aspiraciones vitales: Aspirante amateur, 40 por ciento"; Enter
    // says the level's description and the benefit points left (the popup's texts).
    bool LifetimeMeter(Ptr k, Ptr groupKey) {
        if (game::Caption(k) != "LTA bar") return false;
        int sim = game::SelectedSimId(), score = 0, points = 0, spent = 0;
        if (!sim || !game::PersonDatum(sim, game::addr::person::kDataLifetimeScore, &score)) return true;
        game::PersonDatum(sim, game::addr::person::kDataLifetimePoints, &points);
        game::PersonDatum(sim, game::addr::person::kDataLifetimeSpent, &spent);
        std::string thresholds = game::GameString("UIText.package", 0x2c1, 0);
        int level = 0, i = 0;
        for (size_t at = 0; at <= thresholds.size(); ++i) {
            size_t comma = thresholds.find(',', at);
            if (comma == std::string::npos) comma = thresholds.size();
            if (comma > at && score >= atoi(thresholds.c_str() + at)) level = i;
            at = comma + 1;
        }
        int percent = std::clamp(score * 100 / 30000, 0, 100);
        std::string title = util::CleanForSpeech(game::GameString("UIText.package", 0xbb41, 20));
        std::string name = util::CleanForSpeech(game::GameString("UIText.package", 0x2c1, 2 * level + 1));
        if (title.empty()) return true;
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.label = util::Format(S(Str::MotiveValue), (name.empty() ? title : title + ": " + name).c_str(), percent);
        it.detail = util::CleanForSpeech(game::GameString("UIText.package", 0x2c1, 2 * level + 2));
        std::string left = FillGameString(game::GameString("UIText.package", 0xbb41, 21), std::to_string(std::max(points - spent, 0)));
        it.detail = JoinSentences(it.detail, left);
        // The lifetime want lives in the aspiration meter's popup; a tester looked for it here.
        game::AspirationState a;
        if (game::ReadAspirationState(sim, &a)) it.detail = JoinSentences(LifetimeWantText(sim, a), it.detail);
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // The live panel's aspiration button (0xcd8b8b11..18, one per aspiration, the primary shown;
    // pressing it opens the wants and fears): it says the primary only, and the wants list mixes
    // both aspirations' (a tester with Romance and Pleasure heard "Aspiraciones románticas"). The
    // secondary is added in the game's words: "Aspiraciones románticas, Aspiración secundaria:
    // Placer" (UIText STR# 0xbb41 [23], the names Live.package STR# 0x91).
    static std::string SecondaryAspirationText(int sim) {
        int bit = sim ? game::SecondaryAspiration(sim) : 0;
        static const struct { int bit, index; } kNames[] = {
            {1, 12}, {2, 8}, {4, 10}, {0x10, 9}, {0x20, 11}, {0x40, 13}, {0x80, 39}, {0x100, 40}};
        for (const auto& n : kNames) {
            if (!(bit & n.bit)) continue;
            std::string name = util::CleanForSpeech(game::GameString("Live.package", 0x91, n.index));
            if (name.empty()) return "";
            return FillGameString(game::GameString("UIText.package", 0xbb41, 23), name);
        }
        return "";
    }

    // A star sign's description and the signs it gets on with, for Create a Sim's sign buttons
    // (0xacdc0000 | sign, 1 Aries .. 12 Pisces): sighted players see the two compatible and two
    // incompatible signs' icons (0xa05ee643, the tables at 0xa10804e8 / 0xa1080548, read from the
    // dump 2026-12-08); the buttons' tooltips are only the name. The description is Live.package
    // STR# 0x90 [sign - 1]'s second field (the Sim panel's sign button shows it as its tooltip).
    static std::string StarSignDetail(int sign) {
        static const int kCompatible[12][2] = {{3, 2}, {1, 7}, {12, 6}, {2, 8}, {9, 4}, {11, 9},
                                               {6, 4}, {12, 5}, {12, 10}, {11, 2}, {10, 9}, {8, 3}};
        static const int kIncompatible[12][2] = {{4, 7}, {6, 4}, {10, 1}, {3, 1}, {10, 3}, {5, 2},
                                                 {12, 8}, {7, 11}, {7, 8}, {5, 3}, {8, 6}, {5, 1}};
        if (sign < 1 || sign > 12) return "";
        std::string entry = game::GameString("Live.package", 0x90, sign - 1), title, about;
        SplitTip(entry, &title, &about);
        auto name = [](int s) { return util::CleanForSpeech(game::GameString("CAS.package", 0x8a, s - 1)); };
        const int* c = kCompatible[sign - 1];
        const int* x = kIncompatible[sign - 1];
        std::string good = name(c[0]) + ", " + name(c[1]), bad = name(x[0]) + ", " + name(x[1]);
        std::string match = util::Format(S(Str::StarSignMatches), good.c_str(), bad.c_str());
        return about.empty() ? match : about + " " + match;
    }

    // The personality page's "Reputation" (0x100e) and "Sim Bio" (0x100d) buttons: the game
    // shows each in a popup (cTSWinProcReputationDialog, cTSWinProcSimBioPopup) a tester could not
    // read ("Enter does nothing, the mouse shows it"). Read-only items here: the reputation's
    // name on the button, the bio on Enter (its details).
    bool PersonalityExtra(Ptr k, Ptr groupKey) {
        uint32_t id = game::WinId(k);
        if ((id != 0x100e && id != 0x100d) || !game::IsButton(k)) return false;
        if (game::ProcClass(game::Parent(k)) != "cTSWinProcPanelPersonality") return false;
        int sim = game::SelectedSimId();
        std::string title, rest;
        SplitTip(game::Tooltip(k), &title, &rest);
        if (!sim || title.empty()) return false;
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.rect = game::ScreenRect(k);
        if (id == 0x100e) {
            int value;
            if (!game::PersonDatum(sim, game::addr::person::kDataReputation, &value)) return false;
            std::string name = ReputationName(value);
            it.label = util::Format(S(Str::LabelValue), title.c_str(), name.empty() ? std::to_string(value).c_str() : name.c_str());
            it.detail = util::CleanForSpeech(game::GameString("Live.package", 0x333, 1));
        } else {
            it.label = title;
            it.detail = util::CleanForSpeech(Bio(sim));
            if (it.detail.empty()) it.detail = S(Str::NoBio);
        }
        Add(groupKey, it);
        return true;
    }

    // The reputation's name: Live.package STR# 0x333 entries 3..13, "name|threshold", the first
    // whose threshold t has value <= t (t < 0) or value < t + 20 (the popup's own rule).
    static std::string ReputationName(int value) {
        for (int i = 0; i <= 10; i++) {
            std::string entry = game::GameString("Live.package", 0x333, 3 + i);
            size_t bar = entry.rfind('|');
            if (bar == std::string::npos) return "";
            int t = atoi(entry.c_str() + bar + 1);
            if ((t < 0 && value <= t) || (t >= 0 && (value < t + 20 || i == 10))) return entry.substr(0, bar);
        }
        return "";
    }

    // A Sim's bio, read again at most every few seconds (the page is collected often).
    static std::string Bio(int sim) {
        static int s_sim = 0;
        static ULONGLONG s_at = 0;
        static std::string s_bio;
        ULONGLONG now = GetTickCount64();
        if (sim != s_sim || now - s_at > 5000) {
            s_bio.clear();
            game::SimBio(sim, &s_bio);
            s_sim = sim;
            s_at = now;
        }
        return s_bio;
    }

    // The job page's family friends (window 0xa8): how many the Sim has (label 0x4c3cc65c) and, in
    // brackets, how many more the next promotion needs (0x4c3cc65d; the game's own tooltip says
    // so). One item: a tester heard only "0", without what it counted nor what was missing.
    bool JobFriends(Ptr k, Ptr groupKey) {
        if (game::WinId(k) != 0xa8 || game::Caption(k) != "Friends") return false;
        std::string have, missing, title, rest;
        for (Ptr c : game::Children(k)) {
            if (!game::Visible(c) || !game::IsKindOf(c, "cTSWinTextLabel")) continue;
            std::string digits;
            for (char ch : game::Caption(c))
                if (ch >= '0' && ch <= '9') digits += ch;
            if (game::WinId(c) == 0x4c3cc65c) have = digits;
            else if (game::WinId(c) == 0x4c3cc65d) missing = digits;
            if (title.empty()) SplitTip(game::Tooltip(c), &title, &rest);
        }
        if (have.empty() || title.empty()) return true;
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.label = !missing.empty() && missing != "0"
                       ? util::Format(S(Str::JobFriendsMissing), title.c_str(), atoi(have.c_str()), atoi(missing.c_str()))
                       : util::Format(S(Str::LabelValue), title.c_str(), have.c_str());
        it.detail = rest;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A meter named by the button over it (the job page's "Performance Bar", a
    // cTSWinProcGradientFillBar under a "Rendimiento" button): "Rendimiento, 87 por ciento". A
    // tester could not read a Sim's performance at work: the button alone said nothing of it.
    bool NamedMeter(Ptr k, Ptr groupKey) {
        if (game::ProcClass(k) != "cTSWinProcGradientFillBar" || game::Caption(k) == "aspiration bar") return false;
        int percent;
        if (!game::MeterPercent(k, &percent)) return false;
        std::string title, rest;
        for (Ptr c : game::Children(k))
            if (game::Visible(c) && game::IsButton(c) && title.empty()) SplitTip(game::Tooltip(c), &title, &rest);
        if (title.empty()) return false;
        Item it;
        it.widget = k;
        it.role = Role::Text;
        it.label = util::Format(S(Str::MotiveValue), title.c_str(), percent);
        it.detail = rest;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A song of a radio station's list (cTSWinProcTrackItem: an "Enable" box and the title): one
    // item, the title, on when the station plays it; Enter switches it.
    bool TrackItem(Ptr k, Ptr groupKey) {
        if (game::ProcClass(k) != "cTSWinProcTrackItem") return false;
        Ptr box = 0;
        std::string title;
        for (Ptr c : game::Children(k)) {
            if (!game::Visible(c) || !game::IsButton(c)) continue;
            if (game::Caption(c) == "Enable") box = c;
            else title = util::CleanForSpeech(game::Caption(c));
        }
        if (!box || title.empty()) return true;
        Item it;
        it.widget = box;
        it.role = Role::Toggle;
        it.label = title;
        it.rect = game::ScreenRect(k);
        Add(groupKey, it);
        return true;
    }

    // A row of unnamed choices between two trait names (a pet's personality: Genio ... Bobo,
    // cTSWinProcRadioGroup): the ends take the names, the others lie "between" them.
    bool RadioRow(Ptr k, Ptr groupKey) {
        if (game::ProcClass(k) != "cTSWinProcRadioGroup") return false;
        std::vector<Ptr> buttons;
        std::vector<std::pair<int, std::string>> names;
        for (Ptr c : game::Children(k)) {
            if (!game::Visible(c)) continue;
            if (game::IsKindOf(c, "cTSWinTextLabel")) {
                std::string title, rest;
                SplitTip(game::Tooltip(c), &title, &rest);
                if (title.empty()) title = util::CleanForSpeech(game::Caption(c));
                names.push_back({game::Area(c).left, title});
            } else if (game::IsButton(c) && game::Tooltip(c).empty()) {
                buttons.push_back(c);
            }
        }
        if (names.size() != 2 || buttons.size() < 2) return false;
        std::sort(names.begin(), names.end());
        std::sort(buttons.begin(), buttons.end(), [](Ptr a, Ptr b) { return game::Area(a).left < game::Area(b).left; });
        for (size_t i = 0; i < buttons.size(); i++) {
            Item it;
            it.widget = buttons[i];
            it.role = Role::Toggle;
            it.rect = game::ScreenRect(buttons[i]);
            if (i == 0) it.label = names[0].second;
            else if (i + 1 == buttons.size()) it.label = names[1].second;
            else it.label = util::Format(S(Str::RadioBetween), names[0].second.c_str(), names[1].second.c_str());
            Add(groupKey, it);
        }
        return true;
    }

    void Walk(Ptr w, int depth) {
        if (depth > 40) return;
        std::vector<Ptr> kids = game::Children(w);
        for (Ptr k : kids) {
            if (!game::Visible(k)) continue;
            // The needs panel repeats the lot view's own needs group (from the Sim's data).
            if (game::ProcClass(k) == "cTSWinProcPanelMotives") continue;
            if (Inventory(k, w)) continue;
            std::vector<Ptr> motiveKids = game::Children(k);
            if (Motive(k, motiveKids, w)) continue;
            if (Product(k, motiveKids, w)) continue;
            if (Reward(k, motiveKids, w)) continue;
            if (Memory(k, motiveKids, w)) continue;
            if (TurnOnCell(k, motiveKids, w)) continue;
            if (PetTraitRow(k, w)) continue;
            if (LtaCell(k, motiveKids, w)) continue;
            if (CoatLayer(k, w)) continue;
            if (Grid(k, w)) continue;
            if (ListBox(k, w)) continue;
            if (Relationship(k, w)) continue;
            if (RadioRow(k, w)) continue;
            if (ScrollSlider(k, w)) continue;
            if (AspirationMeter(k, w)) continue;
            if (MoodMeter(k, w)) continue;
            if (InfluenceMeter(k, w)) continue;
            if (LifetimeMeter(k, w)) continue;
            if (JobFriends(k, w)) continue;
            if (PersonalityExtra(k, w)) continue;
            if (NamedMeter(k, w)) continue;
            if (TrackItem(k, w)) continue;
            if (StepBarItem(k, w, w)) continue;
            std::vector<Ptr> grandKids = game::Children(k);
            if (!grandKids.empty() && Thumbnail(k, grandKids, w)) continue;
            Visit(k, w);
            Walk(k, depth + 1);
        }
    }

    void Visit(Ptr k, Ptr parent) {
        Item it;
        it.widget = k;
        it.rect = game::ScreenRect(k);
        if (it.rect.right <= it.rect.left || it.rect.bottom <= it.rect.top) return;
        if (game::IsKindOf(k, "cTSWinTextLabel")) {
            // The trait names beside a personality bar are read with the bar.
            for (Ptr s : game::Children(parent)) {
                RECT l = game::Area(k), b = game::Area(s);
                if (game::ProcClass(s) == "cTSWinProcStepFillBar" && game::Visible(s) && l.bottom > b.top &&
                    l.top < b.bottom && !StepBarLabels(s).empty())
                    return;
            }
            // A pet's trait names are read with the row of marks between them (PetTraitRow).
            for (Ptr s : game::Children(parent)) {
                if (s == k || !game::Visible(s) || !PetTraitMark(s)) continue;
                Ptr left, right;
                if (PetTraitNames(s, &left, &right) && (left == k || right == k)) return;
            }
            // A value shown as a label (net worth, funds): its tooltip names it.
            std::string title, rest;
            SplitTip(game::Tooltip(k), &title, &rest);
            std::string value = util::CleanForSpeech(game::Caption(k));
            // A label beside a meter of steps (an interest, a skill): the meter is its value.
            if (Ptr bar = MeterFor(k)) {
                int step, steps;
                if (game::StepBar(bar, &step, &steps)) {
                    // Without a tooltip the label's own text names the meter (a hobby's enthusiasm).
                    if (title.empty()) title = value;
                    value = util::Format(S(Str::ValueOfMax), step, steps);
                    // "the next promotion needs 4" (in the Sims 1 mod a tester asked for it).
                    int needs = PromotionNeeds(bar, steps);
                    if (needs > step) value += ", " + util::Format(S(Str::SkillNeededForPromotion), needs);
                }
            }
            if (value.empty()) return;
            // A letter standing for its tooltip (the job's workdays: "L" for Lunes) reads as the word.
            if (!title.empty() && value.size() <= 2 && !MeterFor(k)) value.clear();
            it.label = title.empty() ? value : value.empty() ? title : util::Format(S(Str::LabelValue), title.c_str(), value.c_str());
            // A dimmed label (a day off among the workdays).
            // A meter's label is dimmed by the game when its value is low (a pet's interests,
            // all 0): the value says it; a tester heard "no disponible" after each.
            // The neighborhood's lot panel dims its value label (0xd004 for a lot for sale, 0xa008
            // for a family's, 0x000dN20 for an apartment unit's family): "Valor neto: 18.829
            // simoleones, no disponible" was read.
            bool lotValue = (game::WinId(k) & 0xfff0ffu) == 0x000d0020 && game::ProcClass(parent) == "cTSWinProcFamilyDetails";
            if (game::WinId(k) == 0xd004 || game::WinId(k) == 0xa008)
                for (Ptr p = game::Parent(k), i = 0; p && i < 6; p = game::Parent(p), i++)
                    lotValue |= game::IsKindOf(game::Proc(p), "cTSWinProcLotInfoDialog");
            if (!game::Enabled(k) && !MeterFor(k) && !lotValue) it.label += std::string(", ") + S(Str::Unavailable);
            it.detail = rest;
            it.role = Role::Text;
            Add(parent, it);
        } else if (game::IsButton(k)) {
            std::string title, rest;
            SplitTip(game::Tooltip(k), &title, &rest);
            std::string caption = util::CleanForSpeech(game::Caption(k));
            // An apartment building's lot panel: an empty member slot of a unit's row says nothing,
            // and the button over each row ("choose family button", 0x000dN22) is that unit: its
            // row's family and value ("Aldasoro, Valor neto: 58.297 simoleones", "Apartamento
            // libre"). Both took the building's price range above them as their name (2026-12-12).
            if (title.empty() && game::ProcClass(parent) == "cTSWinProcFamilyDetails") return;
            if (title.empty() && caption == "choose family button" && game::ProcClass(parent) != "cTSWinProcFamilyDetails") {
                uint32_t row = game::WinId(k) & ~0xffu;
                for (Ptr s : game::Children(parent)) {
                    if (game::WinId(s) != row || game::ProcClass(s) != "cTSWinProcFamilyDetails") continue;
                    for (Ptr c : game::Children(s)) {
                        if (!game::Visible(c)) continue;  // a free unit's value label is hidden ("$10,000")
                        uint32_t cid = game::WinId(c);
                        std::string text = util::CleanForSpeech(game::Caption(c));
                        if (cid == (row | 0x21) && !text.empty()) title = text;
                        else if (cid == (row | 0x20) && !text.empty()) {
                            std::string tip = util::CleanForSpeech(game::Tooltip(c));
                            rest = tip.empty() ? text : util::Format(S(Str::LabelValue), tip.c_str(), text.c_str());
                        }
                    }
                }
                if (!title.empty() && !rest.empty()) title += ", " + rest;
                // free units have the same words: their place in the building tells them apart
                else if (!title.empty()) title += " " + std::to_string((row >> 8) & 0xff);
                rest.clear();
            }
            // No tooltip and a caption that is not drawn: the caption is a design-time name
            // ("influence popup / button"), unless a text beside the button shows it.
            if (title.empty() && !game::CaptionShown(k) && !SiblingShows(k, caption)) caption.clear();
            // An unnamed box under a heading ("Me pone" over the turn-on slots) takes the heading.
            if (title.empty() && caption.empty()) title = HeadingAbove(k);
            if (title.empty() && caption.empty()) return;
            it.label = util::WithoutHotkey(title.empty() ? caption : title);
            if (Ptr dialog = !title.empty() ? GrabLeftoverDialog(k) : 0) {
                std::string food = LeftoverFood(dialog, k, title);
                if (!food.empty()) it.label = util::Format(S(Str::LabelValue), it.label.c_str(), food.c_str());
            }
            it.detail = it.label != title && !title.empty() ? title + (rest.empty() ? "" : ". " + rest) : rest;
            uint32_t wid = game::WinId(k);
            if (wid >= 0xacdc0001 && wid <= 0xacdc000c) {
                std::string about = StarSignDetail((int)(wid - 0xacdc0000));
                if (!about.empty()) it.detail = about;
            }
            if (wid >= 0xcd8b8b11 && wid <= 0xcd8b8b18) {
                std::string second = SecondaryAspirationText(game::SelectedSimId());
                if (!second.empty()) it.label += ", " + second;
            }
            // A value drawn on the button (the funds, the clock): "Fondos: 83.947 simoleones".
            if (game::CaptionShown(k) && !caption.empty() && !title.empty() && caption != title)
                it.label = util::Format(S(Str::LabelValue), it.label.c_str(), caption.c_str());
            // A page tab on is the page shown (the clothes' "Mitad superior" carries a bit its two
            // siblings lack, 0x27a1 among 0x780: it was not said chosen).
            it.role = game::ButtonToggles(k) || ChosenAmongOthers(k) || (game::ButtonOn(k) && cas_choices::IsPartTab(k))
                          ? Role::Toggle
                          : Role::Button;
            // A value drawn on a disabled button (the clock, the funds) is text to read (the line
            // came before the role's and was overwritten: the clock said "botón, no disponible").
            // (Not an empty caption: the family bin's delete button, "Borrar", was read as a text
            // each time the bin opened.)
            if (game::CaptionShown(k) && !caption.empty() && !game::Enabled(k)) it.role = Role::Text;
            // An apartment unit's members are portraits the game dims ("Benja Aldasoro, botón,
            // no disponible"): names to read.
            if (!game::Enabled(k) && game::ProcClass(parent) == "cTSWinProcFamilyDetails") it.role = Role::Text;
            // A disabled button on a page of the Sim or pet panel only shows something: the star
            // sign, "Forma física" over its bar. It is text, with the meter it covers ("Forma
            // física: 7 de 10"); a tester heard a pet's page as "no disponible" over and over.
            if (!game::Enabled(k) && OnSimPanelPage(k)) {
                it.role = Role::Text;
                if (Ptr bar = MeterUnder(k)) {
                    int step, steps;
                    // A bar of many steps (fitness: 1000) is a percentage.
                    if (game::StepBar(bar, &step, &steps))
                        it.label = steps > 20 ? util::Format(S(Str::MotiveValue), it.label.c_str(), step * 100 / steps)
                                              : util::Format(S(Str::LabelValue), it.label.c_str(), util::Format(S(Str::ValueOfMax), step, steps).c_str());
                }
            }
            if (it.label.empty()) return;  // icon without a name: logged by the navigator later
            // A want (UI 0x49064901 "want data": the button 0xe beside the padlock 0xd, shown
            // while the want is locked; a press locks or unlocks it, so it stays after the day
            // changes). A tester wanted to lock wants.
            if (game::Caption(parent) == "want data")
                for (Ptr s : game::Children(parent))
                    if (game::WinId(s) == 0xd && game::Visible(s)) it.value = S(Str::WantLocked);
            Add(parent, it);
        } else if (game::IsTextEdit(k)) {
            // The cheat console ("Debug Console"): its output is read as it grows (console.cpp),
            // its input is named.
            if (game::Caption(parent) == "Debug Console") {
                RECT r = game::Area(k);
                if (r.bottom - r.top > 40) return;  // the output: read as it grows
                it.label = util::Format(S(Str::LabelValue), S(Str::CheatConsole),
                                        util::CleanForSpeech(game::TextEditText(k)).c_str());
                it.role = Role::TextField;
                Add(parent, it);
                return;
            }
            std::string raw = game::TextEditText(k);
            it.label = util::CleanForSpeech(raw);
            it.role = game::TextEditEditable(k) ? Role::TextField : Role::Text;
            // An empty field shows its prompt as its text ("Ponle un nombre"), which the first
            // key replaces: the text first seen is the field's name once typing has replaced it
            // (text typed after a real value extends it instead).
            if (it.role == Role::TextField) {
                auto first = g_fieldFirst.emplace(k, it.label).first;
                const std::string& prompt = first->second;
                if (!prompt.empty() && it.label != prompt && it.label.rfind(prompt, 0) != 0)
                    it.label = util::Format(S(Str::LabelValue), prompt.c_str(),
                                            it.label.empty() ? S(Str::Blank) : it.label.c_str());
            }
            if (it.label.empty() && it.role == Role::Text) return;
            Add(parent, it);
        } else if (game::IsText(k)) {
            it.label = util::CleanForSpeech(game::Caption(k));
            if (it.label.empty()) return;
            // The title over a disabled button of the Sim panel that says the same ("Forma
            // física" over its bar's button): the button is read with its value.
            for (Ptr s : game::Children(parent)) {
                if (s == k || !game::Visible(s) || !game::IsButton(s) || game::Enabled(s) || !Overlaps(game::Area(s), game::Area(k))) continue;
                std::string title, rest;
                SplitTip(game::Tooltip(s), &title, &rest);
                if (title == it.label && OnSimPanelPage(s)) return;
            }
            // A turn-on heading ("Me pone:"): each slot under it says it.
            for (Ptr s : game::Children(parent)) {
                if (s == k || !game::Visible(s) || !IsTurnOnCell(s, game::Children(s))) continue;
                std::string heading = NearestHeadingAbove(s);
                if (!heading.empty() && it.label.compare(0, heading.size(), heading) == 0) return;
            }
            it.role = Role::Text;
            Add(parent, it);
        }
    }
};

bool TopToBottom(const Item& a, const Item& b) {
    if (a.rect.top / 8 != b.rect.top / 8) return a.rect.top < b.rect.top;
    return a.rect.left < b.rect.left;
}

// Rows of a group, each read left to right: items whose tops share an 8-pixel band, or that stand
// on the same line (bottoms within 4 pixels, overlapping). Create a Sim's ages are figures of
// different heights standing on one line: by their tops they read "adult, teen, elder, child,
// toddler" (2026-12-12); on their line, toddler to elder as drawn.
void InRows(std::vector<Item>& items) {
    std::stable_sort(items.begin(), items.end(), TopToBottom);
    struct Row {
        LONG band, top, bottom;
        std::vector<Item> items;
    };
    std::vector<Row> rows;
    for (const Item& it : items) {
        Row* into = nullptr;
        for (Row& r : rows) {
            bool sameBand = it.rect.top / 8 == r.band;
            bool sameLine = std::abs(it.rect.bottom - r.bottom) <= 4 && it.rect.top < r.bottom && r.top < it.rect.bottom &&
                            it.rect.bottom > it.rect.top;
            if (sameBand || sameLine) {
                into = &r;
                break;
            }
        }
        if (!into) {
            rows.push_back({it.rect.top / 8, it.rect.top, it.rect.bottom, {}});
            into = &rows.back();
        }
        into->items.push_back(it);
    }
    items.clear();
    for (Row& r : rows) {
        std::stable_sort(r.items.begin(), r.items.end(), [](const Item& a, const Item& b) { return a.rect.left < b.rect.left; });
        items.insert(items.end(), r.items.begin(), r.items.end());
    }
}

// A panel in columns with a column of read-only values (the job page: the job on the left, the
// skills on the right) reads one column after the other, not row by row across them. Columns are
// separated by vertical gaps no item crosses; the order changes only when one column holds four
// values or more, so grids of buttons (a catalog page) keep their rows.
void ColumnsFirst(std::vector<Item>& items) {
    if (items.size() < 8) return;
    std::vector<std::pair<LONG, LONG>> spans;
    for (const Item& it : items) spans.push_back({it.rect.left, it.rect.right});
    std::sort(spans.begin(), spans.end());
    std::vector<LONG> starts = {spans[0].first};  // each column's left edge
    LONG reach = spans[0].second;
    for (size_t i = 1; i < spans.size(); i++) {
        if (spans[i].first >= reach + 2) starts.push_back(spans[i].first);
        reach = std::max(reach, spans[i].second);
    }
    if (starts.size() < 2) return;
    auto column = [&starts](const Item& it) {
        int c = 0;
        while (c + 1 < (int)starts.size() && it.rect.left >= starts[c + 1]) c++;
        return c;
    };
    std::vector<int> count(starts.size()), texts(starts.size());
    for (const Item& it : items) {
        count[column(it)]++;
        if (it.role == Role::Text) texts[column(it)]++;
    }
    bool values = false;
    for (size_t c = 0; c < starts.size(); c++)
        if (count[c] >= 4 && texts[c] == count[c]) values = true;
    if (!values) return;
    std::stable_sort(items.begin(), items.end(), [&column](const Item& a, const Item& b) {
        int ca = column(a), cb = column(b);
        if (ca != cb) return ca < cb;
        return TopToBottom(a, b);
    });
}

}  // namespace

__declspec(noinline) int FirstControlOrNone(const Group& g) {
    const Item* items = g.items.data();
    size_t n = g.items.size();
    for (size_t i = 0; i < n; i++)
        if (items[i].role != Role::Text) return (int)i;
    return -1;
}

Ptr InputRoot() {
    Ptr modal = game::ModalWindow();
    if (modal && game::Visible(modal)) return modal;
    return game::MainWindow();
}

// The interaction menu: its entries (cPieMenuItemWinProc windows, ids 1000 + n in the game's
// order), each named by its text.
// The value the mod last gave each face adjustment, by its name: the game keeps a set 45 as 44
// once it rebuilds the adjustments (its own rounding; read 2026-12-12), and the next step counted
// from 44. A reading one off from it is the value set.
static std::map<std::string, int> g_faceSet;

void RememberFaceSlider(const std::string& label, int value) {
    if (!label.empty()) g_faceSet[label] = value;
}

int FaceSliderReading(Ptr slider, const std::string& label, int value) {
    auto it = label.empty() ? g_faceSet.end() : g_faceSet.find(label);
    if (it != g_faceSet.end() && std::abs(it->second - value) == 1) return it->second;
    return value;
}

std::string FaceSliderValue(Ptr slider, const std::string& label) {
    int value, lo, hi;
    if (!slider || !game::Slider(slider, &value, &lo, &hi)) return "";
    value = FaceSliderReading(slider, label, value);
    if (lo >= 0) return util::Format(S(Str::CasShapeAmount), (value - lo) * 100 / (hi - lo));
    if (value == 0) return S(Str::CasSliderNeutral);
    return util::Format(S(value > 0 ? Str::CasSliderPlus : Str::CasSliderMinus), value > 0 ? value : -value,
                        value > 0 ? hi : -lo);
}

Group PieGroup(Ptr menu) {
    Group g;
    g.key = kPieGroup;
    g.name = S(Str::PieMenu);
    std::vector<std::pair<uint32_t, Item>> entries;
    for (Ptr k : game::Children(menu)) {
        if (!game::Visible(k) || game::ProcClass(k) != "cPieMenuItemWinProc") continue;
        Item it;
        it.widget = k;
        it.role = Role::PieItem;
        it.rect = game::ScreenRect(k);
        for (Ptr c : game::Children(k))
            if (game::IsText(c)) it.label = util::CleanForSpeech(game::Caption(c));
        if (!it.label.empty()) entries.push_back({game::WinId(k), it});
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& e : entries) g.items.push_back(e.second);
    return g;
}

std::vector<Group> Collect(Ptr root) {
    std::vector<Group> out;
    if (!root || !game::Visible(root)) return out;
    if (game::IsKindOf(root, "cTSWinPieMenu")) {
        Group pie = PieGroup(root);
        if (!pie.items.empty()) out.push_back(std::move(pie));
        return out;
    }
    Walker walker;
    walker.root = root;
    walker.Walk(root, 0);
    for (Ptr key : walker.order) {
        Group g = walker.groups[key];
        // A text that only repeats a button's label ("Aprender a jugar" under its button).
        std::vector<Item> kept;
        for (const Item& it : g.items) {
            bool duplicate = false;
            if (it.role == Role::Text)
                for (const Item& other : g.items)
                    if (&other != &it && other.role != Role::Text && other.label == it.label) duplicate = true;
            if (!duplicate) kept.push_back(it);
        }
        g.items = kept;
        if (g.items.empty()) continue;
        // A date's meter draws all seven ratings, the six that do not count dimmed: one line says the
        // one that does, with the time left (live::DateLine).
        if (g.proc == "cTSWinProcDatingScoreMeter") {
            std::string line = live::DateLine();
            if (!line.empty()) {
                Item meter = g.items.front();
                meter.role = Role::Text;
                meter.label = line;
                g.items.erase(std::remove_if(g.items.begin(), g.items.end(), [](const Item& it) { return it.role == Role::Text; }), g.items.end());
                g.items.insert(g.items.begin(), meter);
            }
        }
        InRows(g.items);
        ColumnsFirst(g.items);
        // The catalog's products first, its buttons (enlarge, previous / next page: Left / Right turn
        // the pages) after them: the next page's button came in the middle, between two rows.
        if (g.proc == "cTSWinProcCatalog")
            std::stable_partition(g.items.begin(), g.items.end(), [](const Item& it) { return it.role == Role::Product; });
        // Buy and build mode's categories in the game's own order, their window ids (walls 0xa100,
        // foundations 0xa200, doors and windows 0xa300...; a subcategory's "Back" first): their
        // icons differ in size, and rows by pixels mixed the two rows up.
        if (g.name == S(Str::GroupCategories))
            std::stable_sort(g.items.begin(), g.items.end(),
                             [](const Item& a, const Item& b) { return game::WinId(a.widget) < game::WinId(b.widget); });
        // A text the game wrapped over several windows (the next piece starts in lowercase) is one item.
        std::vector<Item> merged;
        for (const Item& it : g.items) {
            if (!merged.empty() && it.role == Role::Text && merged.back().role == Role::Text && !it.steps &&
                !merged.back().steps && util::StartsLowercase(it.label) && !PetTraitMark(it.widget)) {  // "entre Genio y Bobo" is a pair of its own
                util::AppendSentence(merged.back().label, it.label);
                UnionRect(&merged.back().rect, &merged.back().rect, &it.rect);
            } else {
                merged.push_back(it);
            }
        }
        g.items = merged;
        // Controls that share a label take the heading above them ("Sombras: Bajo", the options'
        // columns of choices) or else the text on their row ("Quitar sonido: Música"); each
        // heading's controls then follow its first one (a column read down, not row by row).
        // The headings so used are dropped as items of their own.
        {
            std::map<std::string, int> shared;
            for (const Item& it : g.items)
                if (it.role != Role::Text && it.role != Role::Slider) shared[it.label]++;
            std::vector<std::string> headings(g.items.size());
            bool any = false;
            // The heading: the nearest item above in the same column that is a text or a control
            // of its own name (the graphics options' "Sombras" is a button), within 120 pixels.
            std::string title;  // the panel's title: its first text, when it comes first
            if (!g.items.empty() && g.items[0].role == Role::Text) title = g.items[0].label;
            auto above = [&](size_t i) -> std::string {
                const RECT& r = g.items[i].rect;
                std::string best;
                int bestGap = 120;
                for (size_t j = 0; j < g.items.size(); j++) {
                    const Item& h = g.items[j];
                    // A control as heading is a word drawn as a button (wide and low), never an
                    // icon (the control panel's "Rotar" pair is no column under "Modo Comprar").
                    bool wordLike = h.rect.right - h.rect.left >= 2 * (h.rect.bottom - h.rect.top);
                    if (j == i || (h.role != Role::Text && (shared[h.label] > 1 || !wordLike))) continue;
                    if (h.label == title) continue;  // the panel's own title is no column's heading
                    if (h.rect.right <= r.left || h.rect.left >= r.right) continue;
                    int gap = r.top - h.rect.bottom;
                    if (gap < -4 || gap >= bestGap || h.label.size() > 40) continue;
                    best = h.label;
                    bestGap = gap;
                }
                return best;
            };
            for (size_t i = 0; i < g.items.size(); i++) {
                Item& it = g.items[i];
                if (it.role == Role::Text || it.role == Role::Slider || shared[it.label] < 2 || !it.widget) continue;
                std::string h = above(i);
                if (h.empty() || util::FoldForSearch(h) == util::FoldForSearch(it.label)) h = RowLabel(it.widget);
                if (h.empty() || util::FoldForSearch(h) == util::FoldForSearch(it.label)) continue;
                headings[i] = h;
                any = true;
            }
            for (size_t i = 0; i < g.items.size(); i++)
                if (!headings[i].empty())
                    g.items[i].label = util::Format(S(Str::LabelValue), headings[i].c_str(), g.items[i].label.c_str());
            if (any) {
                std::map<std::string, size_t> first;
                for (size_t i = 0; i < g.items.size(); i++)
                    if (!headings[i].empty() && !first.count(headings[i])) first[headings[i]] = i;
                std::vector<std::pair<size_t, size_t>> keys;  // (anchor, position)
                std::vector<Item> sorted;
                for (size_t i = 0; i < g.items.size(); i++) {
                    if (g.items[i].role == Role::Text && first.count(g.items[i].label)) {
                        // A grid's panel title (Create a Pet's "Elegir una raza" over the breeds and
                        // the two "Guardar raza" buttons) names the group, which was "botones".
                        bool grid = false;
                        for (const Item& o : g.items) grid |= o.grid != 0;
                        if (grid && g.name.empty()) g.name = g.items[i].label;
                        continue;
                    }
                    keys.push_back({headings[i].empty() ? i : first[headings[i]], i});
                }
                std::stable_sort(keys.begin(), keys.end(),
                                 [](const auto& a, const auto& b) { return a.first < b.first; });
                for (const auto& k : keys) sorted.push_back(g.items[k.second]);
                g.items = sorted;
                // The heading that became the group's name is not said again before each item.
                if (!g.name.empty()) {
                    std::string prefix = util::Format(S(Str::LabelValue), g.name.c_str(), "");
                    for (Item& it : g.items)
                        if (it.label.size() > prefix.size() && it.label.compare(0, prefix.size(), prefix) == 0)
                            it.label = it.label.substr(prefix.size());
                }
            }
        }
        // A grid among three buttons or more of other kinds (the breeds among "save breed", "delete
        // breed", "pack pet"...): the choices first, the buttons after them, as the catalog's.
        {
            int grid = 0, others = 0;
            for (const Item& it : g.items) {
                if (it.grid) grid++;
                else if (it.role != Role::Text) others++;
            }
            if (grid >= 2 && others >= 3)
                std::stable_partition(g.items.begin(), g.items.end(),
                                      [](const Item& it) { return it.grid != 0 || it.role == Role::Text; });
        }
        // Create a Sim's grids: their Previous / Next buttons (hair 0x8cb8c2c3 / 0xacb8c2cf, the face
        // page's 0x4008 / 0x4009) sat among the thumbnails ("Suivant" between 6 and 7 of 9);
        // Left / Right turn the pages. The outfit tabs the game disables while one hair serves every
        // outfit were all "indisponible" (2026-12-07): left out while disabled.
        {
            bool hasGrid = false, clothesGrid = false;
            for (const Item& it : g.items) {
                hasGrid |= it.grid != 0;
                uint32_t gid = it.grid && it.widget ? game::WinId(it.widget) : 0;
                clothesGrid |= gid >= 0x10000000 && gid < 0x10000100;
            }
            // The "Make a Selection" list's Previous / Next (UI 0xcafe7000): Left / Right turn its
            // pages. By id or design caption, beside a scroll bar and the page holding at least two
            // of the group's other buttons (a few levels down: each trait has a cell), so never a
            // tutorial's Next; they stayed among the traits on 2026-12-08.
            std::set<Ptr> pageButtons;
            for (const Item& it : g.items) {
                if (!it.widget || it.grid) continue;
                uint32_t id = game::WinId(it.widget);
                std::string cap = game::Caption(it.widget);
                if (id != 0x1004 && id != 0x1005 && cap != "Next" && cap != "Previous") continue;
                Ptr parent = game::Parent(it.widget);
                bool bar = false;
                for (Ptr s : game::Children(parent)) {
                    int v, lo, hi, page;
                    if (game::Visible(s) && game::Scrollbar(s, &v, &lo, &hi, &page)) bar = true;
                }
                int cells = 0;
                for (const Item& o : g.items) {
                    if (!o.widget || o.widget == it.widget) continue;
                    Ptr a = game::Parent(o.widget);
                    for (int up = 0; a && up < 5; a = game::Parent(a), up++)
                        if (game::Parent(a) == parent) {
                            if (!game::IsButton(a)) cells++;
                            break;
                        }
                }
                static std::set<Ptr> logged;
                if (logged.insert(it.widget).second)
                    Log("page button %p (%s, id %x): scroll bar %d, cells %d", (void*)it.widget, cap.c_str(), id, bar, cells);
                if (bar && cells >= 2) pageButtons.insert(it.widget);
            }
            g.items.erase(std::remove_if(g.items.begin(), g.items.end(),
                                         [&](const Item& it) {
                                             if (!it.widget || it.grid) return false;
                                             uint32_t id = game::WinId(it.widget);
                                             if (hasGrid && (id == 0x8cb8c2c3 || id == 0xacb8c2cf || id == 0x4008 || id == 0x4009))
                                                 return true;
                                             if (pageButtons.count(it.widget)) return true;
                                             // The clothes grid's Previous / Next (0x11f / 0x120; the
                                             // UI script 0xcb980e84 has Previous as 0x121).
                                             if (clothesGrid && (id == 0x11f || id == 0x120 || id == 0x121)) return true;
                                             return id >= 0x921bfda1 && id <= 0x921bfdb0 && id != 0x921bfda7 &&
                                                    !game::Enabled(it.widget) && !game::ButtonOn(it.widget) &&
                                                    game::Caption(game::Parent(it.widget)) == "hair component";
                                         }),
                          g.items.end());
            if (g.items.empty()) continue;
            // A selection list's traits in the order they show, row by row: the game makes the
            // cells again on each page and the window tree's order then differs (after a page turn
            // the focus was not on the page's first trait, 2026-12-08). Texts (the title) stay first.
            if (!pageButtons.empty())
                std::stable_sort(g.items.begin(), g.items.end(), [](const Item& a, const Item& b) {
                    bool ta = a.role == Role::Text, tb = b.role == Role::Text;
                    if (ta != tb) return ta;
                    if (ta) return false;
                    if (a.rect.top / 8 != b.rect.top / 8) return a.rect.top < b.rect.top;
                    return a.rect.left < b.rect.left;
                });
            // Each choice says its place on the page ("Puanteur, 1 sur 6"), as Create a Sim's grids do.
            if (!pageButtons.empty()) {
                int count = 0, at = 0;
                for (const Item& it : g.items) count += it.role != Role::Text;
                for (Item& it : g.items)
                    if (it.role != Role::Text) it.label += ", " + util::Format(S(Str::ValueOfMax), ++at, count);
            }
        }
        // Create a Family's chooser (UI 0xcb980e56): its head ("add sim", id 5) and, once open, its
        // first choice (0xcde6b91f) are both "Créer un Sim"; the player heard "Créer un Sim 1 / 2"
        // and the head closed the choices (2026-12-07). While the choices show, the head is left out.
        {
            bool open = false;
            for (const Item& it : g.items) open |= it.widget && game::WinId(it.widget) == 0xcde6b91f;
            if (open)
                g.items.erase(std::remove_if(g.items.begin(), g.items.end(),
                                             [](const Item& it) {
                                                 return it.widget && game::WinId(it.widget) == 5 && game::Caption(it.widget) == "add sim";
                                             }),
                              g.items.end());
            if (g.items.empty()) continue;
        }
        // Controls that still share a label (four "Tono de piel" swatches, two body shapes) are
        // told apart by their order: "Tono de piel 2".
        std::map<std::string, int> counts, seen;
        // (A slider named as the word above it, "Suavizar bordes", is no other control's double.)
        for (const Item& it : g.items)
            if (it.role != Role::Text && it.role != Role::Slider) counts[it.label]++;
        // Create a Sim's skin swatches share the tooltip "Tono de piel"; their captions are the tone
        // ids "0000000n-0000-0000-0000-000000000000" (1 light ... 4 dark): "Tono de piel: claro".
        for (Item& it : g.items) {
            if (it.role == Role::Text || it.role == Role::Slider || counts[it.label] < 2 || !it.widget) continue;
            std::string c = game::Caption(it.widget);
            if (c.size() != 36 || c.compare(8, 28, "-0000-0000-0000-000000000000") != 0) continue;
            static const Str kSkin[] = {Str::LookSkinLight, Str::LookSkinMedium, Str::LookSkinMediumDark, Str::LookSkinDark};
            int tone = (int)strtoul(c.substr(0, 8).c_str(), nullptr, 16);
            if (tone >= 1 && tone <= 4) it.label = util::Format(S(Str::LabelValue), it.label.c_str(), S(kSkin[tone - 1]));
        }
        // Create a Sim's two body shapes (UI 0xcb980e81, ids 0x2c720000 left, 0x2c720001 right):
        // their tooltips point one string too far (CAS STR# 0x85 12 and 13: the right one reads
        // "Custom skin tones"). Strings 11 and 12 are the two shapes: most languages name both
        // "Fitness", Russian tells them apart ("Стройное телосложение", "Полное телосложение"),
        // so the left one is slim. Where they differ the game's own names are spoken.
        for (Item& it : g.items) {
            if (it.role == Role::Text || !it.widget) continue;
            uint32_t id = game::WinId(it.widget);
            if (id != 0x2c720000 && id != 0x2c720001) continue;
            std::string slim = game::GameString("CAS.package", 0x85, 11), heavy = game::GameString("CAS.package", 0x85, 12);
            std::string name = slim.empty() ? it.label : slim;
            if (!slim.empty() && !heavy.empty() && slim != heavy) it.label = util::CleanForSpeech(id == 0x2c720000 ? slim : heavy);
            else it.label = util::Format(S(Str::LabelValue), name.c_str(), S(id == 0x2c720000 ? Str::CasBodySlim : Str::CasBodyLarge));
            it.detail.clear();
            static std::set<std::string> logged;
            if (logged.insert(it.label).second) LogVerbose("Create a Sim body shape %x: %s", id, it.label.c_str());
        }
        counts.clear();
        for (const Item& it : g.items)
            if (it.role != Role::Text && it.role != Role::Slider) counts[it.label]++;
        for (Item& it : g.items)
            if (it.role != Role::Text && it.role != Role::Slider && counts[it.label] > 1)
                it.label += " " + std::to_string(++seen[it.label]);
        g.bounds = g.items[0].rect;
        for (const Item& it : g.items) UnionRect(&g.bounds, &g.bounds, &it.rect);
        out.push_back(std::move(g));
    }
    // The groups stay in the order the game built its windows (walker.order: the window tree),
    // never sorted by where they are drawn (NAVIGATION.md); position only orders the items
    // inside one group (above). Buy and build mode's categories, a part of their panel, come
    // right after it (build mode's catalog came between them: the press leads there).
    for (size_t i = 0; i < out.size(); i++) {
        if (out[i].name != S(Str::GroupCategories)) continue;
        Ptr panel = game::Parent(out[i].key);
        for (size_t j = 0; j < out.size(); j++) {
            if (out[j].key != panel || j + 1 == i) continue;
            Group moved = std::move(out[i]);
            out.erase(out.begin() + i);
            size_t at = j < i ? j + 1 : j;
            out.insert(out.begin() + at, std::move(moved));
            break;
        }
    }
    // The lot view: the selected Sim's needs and action queue first (from the Sim's data), then
    // the lot's things by kind and by room.
    if (root == game::MainWindow() && world::LotViewActive()) {
        // The camera's zoom and facing, with the clock and the funds.
        std::string camera = live::CameraLine();
        for (Group& g : out) {
            if (g.proc != "cTSWinProcUCP" || camera.empty()) continue;
            Item it;
            it.role = Role::Text;
            it.number = 1;  // a virtual item is found again by its number
            it.label = camera;
            g.items.push_back(std::move(it));
            break;
        }
        Group rooms = world::RoomsGroup();
        if (!rooms.items.empty()) out.insert(out.begin(), std::move(rooms));
        Group kinds = world::KindsGroup();
        if (!kinds.items.empty()) out.insert(out.begin(), std::move(kinds));
        Group queue = live::QueueGroup();
        if (!queue.items.empty()) out.insert(out.begin(), std::move(queue));
        Group needs = live::NeedsGroup();
        if (!needs.items.empty()) out.insert(out.begin(), std::move(needs));
    }
    // The neighborhood view: its lots first (the map is 3D, the houses are no windows).
    if (root == game::MainWindow() && neighborhood::ViewActive()) {
        Group lots = neighborhood::LotsGroup();
        if (!lots.items.empty()) out.insert(out.begin(), std::move(lots));
    }
    // Create a Sim's personality step (UI 0xcb980e83): its two page tabs by what they show (the
    // game's "Préf./Tue-l'amour" is cut short), and the star sign before the personality bars: a
    // sign sets the points, so the player picks it first (2026-12-08, the player's wish).
    // The whole step in the order it is made: its pages, the sign, the personality, the
    // aspiration, then the chosen aspiration's description and rewards (these windows came first
    // of all, before the control panel, in the reports of 2026-12-08).
    {
        int zodiac = -1, bars = -1, tabs = -1, aspiration = -1, panel = -1;
        for (int i = 0; i < (int)out.size(); i++) {
            Group& g = out[i];
            std::string caption = g.key > 0x10000 ? game::Caption(g.key) : "";
            if (caption == "Zodiac") zodiac = i;
            else if (caption == "TAE Aspirations") aspiration = i;
            else if (caption == "CAS PUC" && panel < 0) panel = i;
            for (Item& it : g.items) {
                if (!it.widget) continue;
                uint32_t id = game::WinId(it.widget);
                if (id == 0x6fa06348) it.label = S(Str::CasPageAspiration), tabs = i;
                else if (id == 0x6fa0634e) it.label = S(Str::CasPageTurnOns), tabs = i;
                if (bars < 0 && (game::ProcClass(it.widget) == "cTSWinProcStepFillBar" ||
                                 game::ProcClass(game::Parent(it.widget)) == "cTSWinProcStepFillBar"))
                    bars = i;
            }
        }
        if (bars >= 0) {
            std::vector<int> order;
            for (int i : {tabs, zodiac, bars, aspiration})
                if (i >= 0) order.push_back(i);
            if (aspiration >= 0)
                for (int i = 0; i < panel; i++) order.push_back(i);  // the aspiration's details
            std::vector<bool> moved(out.size(), false);
            for (int i : order) moved[i] = true;
            std::vector<Group> sorted;
            for (int i = 0; i < (int)out.size(); i++) {
                if (i == bars)
                    for (int j : order) sorted.push_back(std::move(out[j]));
                if (!moved[i]) sorted.push_back(std::move(out[i]));
            }
            out = std::move(sorted);
        }
    }
    // The main screen ends with the mod's help: this screen's keys (Control+F1) and the manual
    // (Control+Shift+F1). Not on dialogs (their text and buttons are all there is to them) nor on
    // a screen whose windows are not there yet.
    if (root == game::MainWindow() && !out.empty()) {
        Group help;
        help.key = kModHelpGroup;
        help.name = S(Str::GroupModHelp);
        for (int n : {1, 2}) {  // never 0: a virtual item is found again by its number
            Item it;
            it.role = Role::ModManual;
            it.number = n;
            it.label = S(n == 1 ? Str::KeysButton : Str::ManualButton);
            help.items.push_back(std::move(it));
        }
        out.push_back(std::move(help));
    }
    return out;
}

}  // namespace nav
