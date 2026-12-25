#include "neighborhood.h"

#include "../util/log.h"
#include "addresses.h"
#include "buy.h"
#include "hooks.h"
#include "mouse.h"
#include "rtti.h"
#include "gz.h"
#include "rtti.h"

namespace game {
namespace {

Ptr FindWindowById(Ptr w, uint32_t id, int depth) {
    if (!w || depth > 30) return 0;
    if (WinId(w) == id) return w;
    for (Ptr c : Children(w))
        if (Ptr found = FindWindowById(c, id, depth + 1)) return found;
    return 0;
}

Ptr Globals() { return Rd<Ptr>(Va(addr::globals::kInstance)); }

void WalkMap(Ptr node, Ptr head, std::vector<std::pair<int, Ptr>>& out, int depth) {
    if (!node || node == head || depth > 64 || out.size() > 5000) return;
    if (Rd<uint8_t>(node + 0xd)) return;  // the nil node
    WalkMap(Rd<Ptr>(node), head, out, depth + 1);
    out.push_back({Rd<int>(node + 0x10), Rd<Ptr>(node + 0x14)});
    WalkMap(Rd<Ptr>(node + 8), head, out, depth + 1);
}

}  // namespace

std::vector<LotEntry> Lots() {
    std::vector<LotEntry> out;
    Ptr g = Globals();
    Ptr nh = g ? Rd<Ptr>(g + addr::globals::kNeighborhood) : 0;
    if (!IsKindOf(nh, "cTSNeighborhood")) return out;
    Ptr head = Rd<Ptr>(nh + addr::nhood::kLotMap);
    std::vector<std::pair<int, Ptr>> entries;
    WalkMap(Rd<Ptr>(head + 4), head, entries, 0);  // root = head's parent link
    for (const auto& e : entries) {
        Ptr lot = e.second - addr::lot::kInterface;
        if (!IsKindOf(lot, "cTSLotInfo")) continue;
        Ptr base = Rd<Ptr>(lot + addr::lot::kBase) - addr::baselot::kInterface;
        LotEntry l;
        l.id = e.first;
        l.x = Rd<int>(lot + addr::lot::kX);
        l.y = Rd<int>(lot + addr::lot::kY);
        l.type = Rd<int>(base + addr::baselot::kType);
        l.width = Rd<int>(base + addr::baselot::kWidth);
        l.depth = Rd<int>(base + addr::baselot::kDepth);
        l.flags = Rd<uint32_t>(base + addr::baselot::kFlags);
        l.name = ReadStdString(base + addr::baselot::kName + 4);
        out.push_back(l);
    }
    return out;
}

std::vector<FamilyEntry> Families() {
    std::vector<FamilyEntry> out;
    Ptr g = Globals();
    Ptr fm = g ? Rd<Ptr>(g + addr::globals::kFamilyManager) : 0;
    if (!IsKindOf(fm, "cTSFamilyManager")) return out;
    Ptr b = Rd<Ptr>(fm + addr::familymgr::kBegin), e = Rd<Ptr>(fm + addr::familymgr::kEnd);
    for (Ptr p = b; p && p < e && out.size() < 2000; p += 4) {
        Ptr f = Rd<Ptr>(p);
        if (!IsKindOf(f, "cTSFamily")) continue;
        FamilyEntry fe;
        fe.id = Rd<int>(f + addr::family::kId);
        fe.lot = Rd<int>(f + addr::family::kLot);
        fe.name = ReadStdString(f + addr::family::kName + 4);
        fe.description = ReadStdString(f + addr::family::kDescription + 4);
        fe.funds = Rd<int>(f + addr::family::kFunds);
        fe.members = (int)((Rd<Ptr>(f + addr::family::kMembersEnd) - Rd<Ptr>(f + addr::family::kMembersBegin)) / 4);
        out.push_back(fe);
    }
    return out;
}

Ptr LotInfoProc() {
    Ptr win = FindWindowById(MainWindow(), addr::lotinfo::kWindowId, 0);
    if (!win) return 0;
    Ptr proc = Rd<Ptr>(win + addr::win::kProc);
    return IsKindOf(proc, "cTSWinProcLotInfoDialog") ? proc : 0;
}

namespace {
int g_forcedLot = -1;
typedef char(__fastcall* LotAtScreenFn)(Ptr self, void* edx, int* pos, int* lot, Ptr name);
LotAtScreenFn g_lotAtScreen = nullptr;
char __fastcall LotAtScreenDetour(Ptr self, void* edx, int* pos, int* lot, Ptr name) {
    if (g_forcedLot >= 0 && lot) {
        *lot = g_forcedLot;
        return 1;
    }
    return g_lotAtScreen(self, edx, pos, lot, name);
}
}  // namespace

void InitNeighborhoodHooks() {
    HookGame("cTSUserToolNeighborhood::LotAtScreen", addr::nhoodtool::kLotAtScreen, (void*)LotAtScreenDetour,
             (void**)&g_lotAtScreen);
}

namespace {

// A click of the tool on `lotId`, as the mouse makes it: down (4), then up (5), through the
// tools' dispatcher (ToolMessage, its 4 stack arguments; the 3 passed before 2026-11-29 left the
// stack 4 bytes off). LotAtScreen answers with the lot. A dialog the click opens runs its loop
// inside this call; the mod keeps ticking meanwhile, so the player hears and answers it.
bool ClickLot(Ptr tool, int lotId) {
    const POINT p = ScenePoint();
    const int x = p.x, y = p.y;
    MouseMove(x, y);  // the tool reads mouse input only while a cursor shows
    g_forcedLot = lotId;
    bool ok = ToolMessage(tool, 0, addr::nhoodtool::kMsgDown, x, y);
    ok = ok && ToolMessage(tool, 0, addr::nhoodtool::kMsgUp, x, y);
    g_forcedLot = -1;
    return ok;
}

void FindWindows(Ptr w, bool (*match)(Ptr), std::vector<Ptr>& out, int depth) {
    if (!w || depth > 30 || !Visible(w)) return;
    if (match(w)) out.push_back(w);
    for (Ptr c : Children(w)) FindWindows(c, match, out, depth + 1);
}

// The apartment panel's units (UI script 0x08000600, ids 0x000dN00 for unit N): its family name
// and size text is 0x000dN21 ("Dupont (3)"), its "choose family button" 0x000dN22.
bool IsUnitName(Ptr w) {
    uint32_t id = WinId(w);
    uint32_t unit = (id >> 8) & 0xff;
    return (id & 0xffff00ff) == 0x000d0021 && unit >= 1 && unit <= 0x20;
}

bool NameMatches(const std::string& caption, const std::string& name) {
    return !name.empty() &&
           (caption == name || (caption.size() > name.size() + 1 && caption.compare(0, name.size(), name) == 0 &&
                                caption[name.size()] == ' ' && caption[name.size() + 1] == '('));
}

}  // namespace

bool ClickLotWithTool(int lotId) {
    Ptr tool = CurrentTool();
    // The neighborhood's tool is always this one; it moves a family only once one is chosen.
    if (!IsKindOf(tool, "cTSUserToolNeighborhoodMoveIn") || !Rd<int>(tool + addr::nhoodtool::kChosenFamily)) return false;
    Log("move-in tool %p: click on lot %d", (void*)tool, lotId);
    return ClickLot(tool, lotId);
}

bool EvictToolArmed() { return IsKindOf(CurrentTool(), "cTSUserToolEvictFamily"); }

bool EvictFamily(int lotId, int familyId) {
    Ptr tool = CurrentTool();
    if (!IsKindOf(tool, "cTSUserToolEvictFamily") || familyId <= 0) return false;
    // The game's own click (slot 17, message 3) writes the household under the mouse to +0x78;
    // the mod writes the one the player chose, then clicks. The game then asks its own question
    // ("Oui" / "Non"), which the player answers: the mod never confirms an eviction itself.
    if (!WriteU32(tool + addr::nhoodtool::kEvictChosenFamily, (uint32_t)familyId)) return false;
    Log("evict tool %p: family %d, click on lot %d (mode %d)", (void*)tool, familyId, lotId,
        Rd<uint8_t>(tool + addr::nhoodtool::kEvictMode));
    return ClickLot(tool, lotId);
}

bool EnterLotAs(int lotId, int familyId, const std::string& familyName) {
    // With the family's id the dialog opens on its building; which unit "Entrer" plays is the one
    // chosen in it (left alone, the game takes the last hovered one: Ruy instead of Dupont).
    if (!ShowLotInfo(lotId, familyId, 0)) return false;
    Ptr dialog = FindWindowById(MainWindow(), addr::lotinfo::kWindowId, 0);
    std::vector<Ptr> names;
    FindWindows(dialog, IsUnitName, names, 0);
    Ptr unit = 0;
    int matches = 0;
    for (Ptr w : names)
        if (NameMatches(Caption(w), familyName)) {
            unit = w;
            matches++;
        }
    if (matches != 1) {
        Log("enter lot %d as %s: %d of %d units match, the panel stays open", lotId, familyName.c_str(), matches,
            (int)names.size());
        return false;
    }
    Ptr choose = FindWindowById(dialog, (WinId(unit) & 0xffffff00) | 0x22, 0);
    Ptr enter = FindWindowById(dialog, addr::lotinfo::kApartmentEnter, 0);
    if (!choose || !Visible(choose) || !enter || !Visible(enter)) {
        Log("enter lot %d as %s: choose %p, enter %p not shown, the panel stays open", lotId, familyName.c_str(),
            (void*)choose, (void*)enter);
        return false;
    }
    bool chosen = Press(choose);
    bool entered = chosen && Enabled(enter) && Press(enter);
    Log("enter lot %d as family %d %s: choose %s, enter %s", lotId, familyId, familyName.c_str(),
        chosen ? "pressed" : "refused", entered ? "pressed" : "refused");
    return entered;
}

bool ShowLotInfo(int lotId, int arg2, int mode) {
    Ptr proc = LotInfoProc();
    if (!proc) {
        Log("lot info dialog not found");
        return false;
    }
    Ptr iface = proc + addr::lotinfo::kInterface;
    typedef void(__thiscall * ShowFn)(Ptr, int, int, int);
    auto show = (ShowFn)Va(addr::lotinfo::kShow);
    bool ok = Guarded([&] { show(iface, lotId, arg2, mode); });
    Log("ShowLotInfo(%d, %d, %d): %s", lotId, arg2, mode, ok ? "ok" : "crashed");
    return ok;
}

}  // namespace game
