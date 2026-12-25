#include "gz.h"

#include <algorithm>

#include "../util/log.h"
#include "addresses.h"
#include "mouse.h"
#include "rtti.h"

namespace game {
namespace {

Ptr g_wm = 0;

template <class Fn>
Fn Slot(Ptr obj, int slot) {
    Ptr vt = Rd<Ptr>(obj);
    return InImage(vt) ? (Fn)Rd<Ptr>(vt + slot * 4) : nullptr;
}

Ptr LookUpWinMgr() {
    Ptr fw = Va(addr::kFramework);
    typedef bool(__thiscall * GetServiceFn)(Ptr, uint32_t, uint32_t, void**);
    auto get = Slot<GetServiceFn>(fw, addr::kFrameworkGetSystemService);
    if (!get || !InImage((Ptr)get)) return 0;
    void* out = nullptr;
    bool ok = false;
    if (!Guarded([&] { ok = get(fw, addr::kWinMgrServiceId, addr::kWinMgrIid, &out); }) || !ok || !out) return 0;
    Ptr wm = (Ptr)out;
    typedef uint32_t(__thiscall * ReleaseFn)(Ptr);
    if (auto release = Slot<ReleaseFn>(wm, 2)) Guarded([&] { release(wm); });  // the service lives on
    return wm;
}

}  // namespace

Ptr WinMgr() {
    if (!g_wm) {
        g_wm = LookUpWinMgr();
        if (g_wm) Log("window manager %p (%s)", (void*)g_wm, ClassName(g_wm).c_str());
    }
    return g_wm;
}

Ptr MainWindow() { return WinMgr() ? Rd<Ptr>(WinMgr() + addr::wm::kMainWindow) : 0; }
Ptr FocusWindow() { return WinMgr() ? Rd<Ptr>(WinMgr() + addr::wm::kFocus) : 0; }
Ptr CaptureWindow() { return WinMgr() ? Rd<Ptr>(WinMgr() + addr::wm::kCapture) : 0; }
Ptr ModalWindow() { return WinMgr() ? Rd<Ptr>(WinMgr() + addr::wm::kModal) : 0; }
int ModalCount() { return WinMgr() ? Rd<int>(WinMgr() + addr::wm::kModalCount) : 0; }

std::vector<Ptr> Children(Ptr w) {
    std::vector<Ptr> out;
    Ptr container = Rd<Ptr>(w + addr::win::kChildren);
    if (!container) return out;
    Ptr head = Rd<Ptr>(container);
    if (!head) return out;
    for (Ptr n = Rd<Ptr>(head); n && n != head && out.size() < 4000; n = Rd<Ptr>(n)) {
        Ptr child = Rd<Ptr>(n + 8);
        if (child) out.push_back(child);
    }
    return out;
}

Ptr Parent(Ptr w) { return Rd<Ptr>(w + addr::win::kParent); }
uint32_t WinId(Ptr w) { return Rd<uint32_t>(w + addr::win::kId); }

RECT Area(Ptr w) {
    RECT r = {};
    Read(w + addr::win::kArea, &r, sizeof r);
    return r;
}

RECT ScreenRect(Ptr w) {
    RECT r = Area(w);
    Ptr main = MainWindow();
    int depth = 0;
    for (Ptr p = Parent(w); p && p != main && depth < 64; p = Parent(p), depth++) {
        RECT pr = Area(p);
        OffsetRect(&r, pr.left, pr.top);
    }
    return r;
}

bool Visible(Ptr w) { return (Rd<uint32_t>(w + addr::win::kFlags) & addr::win::kFlagVisible) != 0; }
bool Enabled(Ptr w) { return (Rd<uint32_t>(w + addr::win::kFlags) & addr::win::kFlagEnabled) != 0; }

bool ShownOnScreen(Ptr w) {
    Ptr main = MainWindow();
    for (int depth = 0; w && depth < 64; w = Parent(w), depth++) {
        if (!Visible(w)) return false;
        if (w == main) return true;
    }
    return false;
}

std::string Caption(Ptr w) { return ReadStdString(w + addr::win::kCaption + 4); }

Ptr CompleteObject(Ptr w) {
    Ptr vt = Rd<Ptr>(w);
    if (!InImage(vt)) return w;
    Ptr col = Rd<Ptr>(vt - 4);
    if (!InImage(col)) return w;
    return w - Rd<uint32_t>(col + 4);
}

bool IsButton(Ptr w) { return IsKindOf(w, "cGZWinBtn"); }

std::string Tooltip(Ptr w) {
    if (!IsButton(w)) return "";
    return ReadStdString(CompleteObject(w) + addr::btn::kTip + 4);
}

bool ButtonOn(Ptr w) {
    return IsButton(w) && (Rd<uint32_t>(CompleteObject(w) + addr::btn::kFlags) & addr::btn::kFlagOn) != 0;
}

uint32_t ButtonFlags(Ptr w) { return IsButton(w) ? Rd<uint32_t>(CompleteObject(w) + addr::btn::kFlags) : 0; }

bool ButtonToggles(Ptr w) {
    if (!IsButton(w)) return false;
    uint32_t f = ButtonFlags(w);
    if (f & addr::btn::kFlagToggle) return true;
    if ((f & addr::btn::kCheckBoxBits) == addr::btn::kCheckBoxBits) return true;
    if (!(f & addr::btn::kFlagChoice)) return false;
    // One of a set of options only beside another alike (a lone dialog button has the bit too).
    // 0x2000 stays on a button the mouse (or the focus shown on screen, Ctrl+Shift+V) went over,
    // 0x1000 while it is held: Create a Sim's "Mujer" stopped being a choice once the focus had
    // been on it (2026-12-12).
    auto kind = [](uint32_t flags) { return (flags | 1) & ~0x3000u; };
    for (Ptr s : Children(Parent(w)))
        if (s != w && Visible(s) && IsButton(s) && kind(ButtonFlags(s)) == kind(f)) return true;
    return false;
}

bool CaptionShown(Ptr w) {
    return IsButton(w) && Rd<uint32_t>(CompleteObject(w) + addr::btn::kCaptionExtent) != 0;
}

std::string ProcClass(Ptr w) {
    Ptr proc = Rd<Ptr>(w + addr::win::kProc);
    std::string c = ClassName(proc);
    return c.find("WinProc") != std::string::npos ? c : std::string();
}

Ptr Proc(Ptr w) {
    Ptr proc = Rd<Ptr>(w + addr::win::kProc);
    return ClassName(proc).find("WinProc") != std::string::npos ? proc : 0;
}

bool MeterPercent(Ptr w, int* percent) {
    Ptr proc = Proc(w);
    if (!IsKindOf(proc, "cTSWinProcGradientFillBar")) return false;
    int v = Rd<int>(proc + addr::fillbar::kValue), lo = Rd<int>(proc + addr::fillbar::kMin),
        hi = Rd<int>(proc + addr::fillbar::kMax);
    if (hi <= lo) return false;
    if (v < lo) v = lo;
    if (v > hi) v = hi;
    *percent = (int)((long long)(v - lo) * 100 / (hi - lo));
    return true;
}

bool IsText(Ptr w) { return IsKindOf(w, "cGZWinText"); }
bool IsTextEdit(Ptr w) { return IsKindOf(w, "cGZWinTextEdit"); }

bool TextEditEditable(Ptr w) {
    return IsTextEdit(w) && (Rd<uint32_t>(w + addr::edit::kFlags) & addr::edit::kFlagEditable) != 0;
}

int TextEditCaret(Ptr w) { return IsTextEdit(w) ? Rd<int>(w + addr::edit::kCaret) : -1; }

bool SetKeyboardFocus(Ptr w) {
    Ptr wm = WinMgr();
    if (!wm || !w) return false;
    if (FocusWindow() == w) return true;
    typedef bool(__thiscall * SetFocusFn)(Ptr, Ptr);
    auto set = Slot<SetFocusFn>(wm, addr::wm::kSlotSetFocus);
    if (!set) return false;
    Guarded([&] { set(wm, w); });
    return FocusWindow() == w;
}

std::string TextEditText(Ptr w) { return IsTextEdit(w) ? ReadStdString(w + addr::edit::kText + 4) : ""; }

uint32_t TextEditLength(Ptr w) { return IsTextEdit(w) ? StdStringSize(w + addr::edit::kText + 4) : 0; }

std::string TextEditTextFrom(Ptr w, uint32_t from, uint32_t max) {
    return IsTextEdit(w) ? ReadStdStringPart(w + addr::edit::kText + 4, from, max) : "";
}

bool ListBoxRows(Ptr w, std::vector<ListRow>* rows) {
    Ptr lb = CompleteObject(w);
    if (!IsKindOf(lb, "cTSWinListBox")) return false;
    rows->clear();
    Ptr rb = Rd<Ptr>(lb + addr::listbox::kRows), re = Rd<Ptr>(lb + addr::listbox::kRows + 4);
    Ptr sb = Rd<Ptr>(lb + addr::listbox::kSelected), se = Rd<Ptr>(lb + addr::listbox::kSelected + 4);
    for (Ptr p = rb; p && p < re && rows->size() < 500; p += 4) {
        ListRow row;
        row.window = Rd<Ptr>(p);
        Ptr cb = Rd<Ptr>(row.window + addr::listbox::kRowCells), ce = Rd<Ptr>(row.window + addr::listbox::kRowCells + 4);
        for (Ptr c = cb; c && c + addr::listbox::kCellSize <= ce && c - cb < 20 * addr::listbox::kCellSize;
             c += addr::listbox::kCellSize) {
            std::string t = ReadStdStringUtf8(c + addr::listbox::kCellFullText);
            if (t.empty()) t = ReadStdStringUtf8(c + addr::listbox::kCellText);
            if (t.empty()) continue;
            if (!row.text.empty()) row.text += ", ";
            row.text += t;
        }
        int index = (int)((p - rb) / 4);
        for (Ptr s = sb; s && s < se && s - sb < 4000; s += 4)
            if (Rd<int>(s) == index) row.selected = true;
        rows->push_back(row);
    }
    return true;
}

bool StepBar(Ptr w, int* value, int* steps) {
    Ptr proc = Rd<Ptr>(w + addr::win::kProc);
    if (ProcClass(w) != "cTSWinProcStepFillBar") return false;
    int max = Rd<int>(proc + addr::stepbar::kMax), n = Rd<int>(proc + addr::stepbar::kSteps);
    if (max <= 0 || n <= 0) return false;
    *steps = n;
    *value = (Rd<int>(proc + addr::stepbar::kValue) * n + max / 2) / max;
    return true;
}

bool SetStepBar(Ptr w, int step) {
    int value, steps;
    if (!StepBar(w, &value, &steps)) return false;
    // What the bar's own step message does (its handler 0xa0624391): SetValue(value, notify, 0)
    // on the proc's +8 interface, which tells Create a Sim (the points left follow).
    Ptr proc = Rd<Ptr>(w + addr::win::kProc);
    Ptr iface = proc + addr::stepbar::kValueInterface;
    int max = Rd<int>(proc + addr::stepbar::kMax);
    typedef void(__thiscall * SetFn)(Ptr, int, int, int);
    auto set = Slot<SetFn>(iface, addr::stepbar::kSlotSetValue);
    if (!set) return false;
    return Guarded([&] { set(iface, step * max / steps, 1, 0); });
}

bool Scrollbar(Ptr w, int* value, int* min, int* max, int* page) {
    if (!IsKindOf(w, "cGZWinScrollbar2")) return false;
    *value = Rd<int>(w + addr::scrollbar::kValue);
    *min = Rd<int>(w + addr::scrollbar::kMin);
    *page = Rd<int>(w + addr::scrollbar::kPage);
    *max = Rd<int>(w + addr::scrollbar::kMax) - *page;
    return *max >= *min;
}

bool SetScrollbar(Ptr w, int value) {
    int v, lo, hi, page;
    if (!Scrollbar(w, &v, &lo, &hi, &page)) return false;
    Ptr iface = w + addr::scrollbar::kInterface;
    typedef bool(__thiscall * SetFn)(Ptr, int, bool);
    auto set = Slot<SetFn>(iface, addr::scrollbar::kSlotSetValue);
    if (!set) return false;
    return Guarded([&] { set(iface, std::clamp(value, lo, hi), true); });
}

bool Slider(Ptr w, int* value, int* min, int* max) {
    if (!IsKindOf(w, "cGZWinSlider")) return false;
    *min = Rd<int>(w + addr::slider::kMin);
    *max = Rd<int>(w + addr::slider::kMax);
    float pos = Rd<float>(w + addr::slider::kPosition);
    if (*max <= *min || !(pos >= 0.0f && pos <= 1.0f)) return false;
    // The interface's GetValue (slot 4, 0xa0957fa3).
    *value = (int)((float)(*max - *min) * pos + 0.5f) + *min;
    return true;
}

bool SetSlider(Ptr w, int value) {
    int v, lo, hi;
    if (!Slider(w, &v, &lo, &hi)) return false;
    value = std::clamp(value, lo, hi);
    if (value == v) return true;
    // SetValue tells the page at once (0x887113a3), as each step of a drag; then the release a
    // mouse button up sends (0x887113a4), which the face page settles the change on.
    Ptr iface = w + addr::slider::kInterface;
    typedef bool(__thiscall * SetFn)(Ptr, int);
    typedef uint32_t(__thiscall * IdFn)(Ptr);
    typedef bool(__thiscall * SendFn)(Ptr, Ptr, int, uint32_t, uint32_t, uint32_t);
    auto set = Slot<SetFn>(iface, addr::slider::kSlotSetValue);
    auto id = Slot<IdFn>(w, addr::slider::kSlotGetId);
    auto send = Slot<SendFn>(w, addr::slider::kSlotSendMessage);
    if (!set || !id || !send) return false;
    bool changed = false;
    if (!Guarded([&] { changed = set(iface, value); })) {
        Log("slider %p: SetValue crashed", (void*)w);
        return false;
    }
    Ptr target = Rd<Ptr>(w + addr::slider::kTarget);
    if (changed && target) {
        uint32_t wid = 0;
        Guarded([&] { wid = id(w); });
        if (!Guarded([&] { send(w, target, 3, addr::slider::kMsgReleased, wid, 0); }))
            Log("slider %p: release message crashed", (void*)w);
    }
    return true;
}

bool PressAt(Ptr w, int x, int y) {
    typedef bool(__thiscall * MouseFn)(Ptr, int, int, uint32_t);
    typedef bool(__thiscall * EnterFn)(Ptr, uint32_t, uint32_t);
    auto enter = Slot<EnterFn>(w, addr::win::kSlotMouseEnter);
    auto down = Slot<MouseFn>(w, addr::win::kSlotMouseDownL);
    auto up = Slot<MouseFn>(w, addr::win::kSlotMouseUpL);
    if (!enter || !down || !up) return false;
    bool ok = Guarded([&] { enter(w, 0, 0); });
    ok = ok && Guarded([&] { down(w, x, y, MK_LBUTTON); });
    ok = ok && Guarded([&] { up(w, x, y, 0); });
    if (!ok) Log("press of %s %p crashed", ClassName(w).c_str(), (void*)w);
    return ok;
}

void Hover(Ptr w) {
    typedef bool(__thiscall * EnterFn)(Ptr, uint32_t, uint32_t);
    if (auto enter = Slot<EnterFn>(w, addr::win::kSlotMouseEnter)) Guarded([&] { enter(w, 0, 0); });
}

void Unhover(Ptr w) {
    typedef bool(__thiscall * ExitFn)(Ptr, uint32_t);
    if (auto exit = Slot<ExitFn>(w, addr::win::kSlotMouseExit)) Guarded([&] { exit(w, 0); });
}

POINT UiToClient(int x, int y) {
    RECT ui = Area(MainWindow());
    RECT client = {};
    GetClientRect(GameWindow(), &client);
    int uw = ui.right - ui.left, uh = ui.bottom - ui.top;
    if (uw <= 0 || uh <= 0 || client.right <= 0) return {x, y};
    return {(int)((long long)x * client.right / uw), (int)((long long)y * client.bottom / uh)};
}

namespace {

// The visible window in front of the 3D view at a UI point, 0 when none. The windows as large as
// the screen are layers (the main window, the 3D view with the panels as its children, the
// transparent ones): what covers the point is a smaller window inside one of them.
Ptr CoverIn(Ptr w, int x, int y, int screenW, int screenH, int depth) {
    for (Ptr c : Children(w)) {
        if (!Visible(c)) continue;
        RECT r = Area(c);
        if (x < r.left || x >= r.right || y < r.top || y >= r.bottom) continue;
        bool layer = (r.right - r.left) * 10 >= screenW * 9 && (r.bottom - r.top) * 10 >= screenH * 9;
        if (!layer) return c;
        if (depth >= 8) continue;
        if (Ptr hit = CoverIn(c, x - r.left, y - r.top, screenW, screenH, depth + 1)) return hit;
    }
    return 0;
}

std::string DescribeCover(Ptr w) {
    if (!w) return "none";
    RECT r = ScreenRect(w);
    char buf[160];
    sprintf_s(buf, " id %08x [%ld,%ld,%ld,%ld] proc ", WinId(w), r.left, r.top, r.right, r.bottom);
    return ClassName(w) + buf + ProcClass(w) + " \"" + Caption(w) + "\"";
}

}  // namespace

POINT ScenePoint() {
    Ptr main = MainWindow();
    RECT ui = main ? Area(main) : RECT{};
    int w = ui.right - ui.left, h = ui.bottom - ui.top;
    if (w <= 0 || h <= 0) {  // no window manager yet: the middle of the client area
        RECT client = {};
        GetClientRect(GameWindow(), &client);
        return {client.right / 2, client.bottom * 2 / 5};
    }
    // Percent of the screen, the middle first (1280, 640 on the 2560x1600 this was written on), away
    // from the edges (the camera scrolls there).
    static const int kX[] = {50, 40, 60, 30, 70, 20, 80}, kY[] = {40, 30, 20, 50, 12, 60};
    static Ptr lastCover = 0;
    for (int py : kY) {
        for (int px : kX) {
            int x = w * px / 100, y = h * py / 100;
            Ptr cover = CoverIn(main, x, y, w, h, 0);
            bool middle = py == kY[0] && px == kX[0];
            if (middle && cover != lastCover) {
                lastCover = cover;
                if (cover) Log("scene point: the middle is covered by %s", DescribeCover(cover).c_str());
            }
            if (!cover) return UiToClient(x, y);
        }
    }
    Log("scene point: no free point of the 3D view");
    return UiToClient(w / 2, h * 2 / 5);
}

std::string CoverAt(POINT client) {
    Ptr main = MainWindow();
    RECT ui = main ? Area(main) : RECT{}, area = {};
    GetClientRect(GameWindow(), &area);
    int w = ui.right - ui.left, h = ui.bottom - ui.top;
    if (w <= 0 || h <= 0 || area.right <= 0 || area.bottom <= 0) return "?";
    int x = (int)((long long)client.x * w / area.right), y = (int)((long long)client.y * h / area.bottom);
    char size[64];
    sprintf_s(size, " (window %ldx%ld)", area.right, area.bottom);
    if (client.x < 0 || client.y < 0 || client.x >= area.right || client.y >= area.bottom) return std::string("outside") + size;
    return DescribeCover(CoverIn(main, x, y, w, h, 0)) + size;
}

bool ClickWindow(Ptr w) {
    RECT r = ScreenRect(w);
    POINT p = UiToClient((r.left + r.right) / 2, (r.top + r.bottom) / 2);
    MouseClick(p.x, p.y);
    return true;
}

bool RightClickWindow(Ptr w) {
    RECT r = ScreenRect(w);
    POINT p = UiToClient((r.left + r.right) / 2, (r.top + r.bottom) / 2);
    MouseClick(p.x, p.y, true);
    return true;
}

bool DragWindow(Ptr from, Ptr to) {
    RECT a = ScreenRect(from), b = ScreenRect(to);
    POINT p = UiToClient((a.left + a.right) / 2, (a.top + a.bottom) / 2);
    POINT q = UiToClient((b.left + b.right) / 2, (b.top + b.bottom) / 2);
    MouseDrag(p.x, p.y, q.x, q.y);
    return true;
}

bool Press(Ptr w) {
    RECT r = Area(w);
    return PressAt(w, (r.right - r.left) / 2, (r.bottom - r.top) / 2);
}

}  // namespace game
