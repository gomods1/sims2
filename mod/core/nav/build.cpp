#include "build.h"

#include <algorithm>
#include <cstring>
#include <cmath>
#include <vector>

#include "../game/buy.h"
#include "../game/cheats.h"
#include "../game/gz.h"
#include "../game/hooks.h"
#include "../game/lotgrid.h"
#include "../game/objects.h"
#include "../game/rtti.h"
#include "../speech/speech.h"
#include "../util/log.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "buffers.h"
#include "cues.h"
#include "live.h"
#include "map.h"
#include "world.h"

namespace nav::build {
namespace {

struct State {
    bool active = false;
    std::string name;
    int x = 0, y = 0, level = 1;  // the cursor's corner (level as game::LotObject::level)
    bool marked = false;
    int markX = 0, markY = 0;
    ULONGLONG begunAt = 0;
    int dragStep = 0;             // a drag in progress, one mouse message per tick (0 none)
    bool dragCtrl = false;
    bool dragShift = false;       // the whole room (the game's Shift+click)
    bool keptMark = false;
    int keptX = 0, keptY = 0;
    bool waiting = false;         // a drag was made: say what it cost once the funds show it
    bool removing = false;
    std::string fundsBefore;
    ULONGLONG draggedAt = 0;
    int lastRoom = -2, lastRoomLevel = 0;  // the room the cursor's line named last
    std::string lastRoomName;
    bool toolSeen = false;        // the game gave a tool the cursor knows
    bool introduced = false;      // and its keys were said
};
State g;
ULONGLONG g_undoAt = 0;           // Ctrl+Z or Ctrl+Y went to the game: what it did is said a moment later
bool g_undoRedo = false;
std::string g_undoFunds;

// The dragged tools: walls, fences and rooms, foundations and decks go from corner to corner;
// floors and pools cover tiles; wallpaper goes on the walls of the room under a tile.
enum class Kind { None, Corners, Tiles, Paper };
Kind KindOf(game::Ptr tool) {
    if (game::IsPaperTool(tool)) return Kind::Paper;
    if (game::IsKindOf(tool, "cTSUserToolWall") || game::IsKindOf(tool, "cTSUserToolDeckFoundation"))
        return Kind::Corners;
    if (game::IsKindOf(tool, "cTSUserToolFloorPattern") || game::IsKindOf(tool, "cTSUserToolCurvedPool"))
        return Kind::Tiles;
    return Kind::None;
}
bool IsDragTool(game::Ptr tool) { return KindOf(tool) != Kind::None; }


// The funds as a number, from the control panel's text ("49.129 simoleones"); -1 when unknown.
long long FundsValue(const std::string& text) {
    long long v = 0;
    bool any = false;
    for (char c : text)
        if (c >= '0' && c <= '9') {
            v = v * 10 + (c - '0');
            any = true;
        }
    return any ? v : -1;
}

// What is at the cursor, in the order a builder needs it (in the Sims 1 mod a tester found
// coordinates first hard to follow): what stands on the tile south-east of the corner, the room
// when the cursor has just entered it ("leaving X, entering Y"; always with `full`), the walls,
// doors and windows; the coordinates last. Then the corner's sounds (nav/cues.h).
void SayCorner(bool full = false) {
    Kind kind = KindOf(game::CurrentTool());
    bool tiles = kind == Kind::Tiles || kind == Kind::Paper;
    std::vector<std::string> parts;
    for (const game::LotObject& o : world::ThingsAt(g.x, g.y, g.level)) parts.push_back(world::DisplayName(o));
    int room = game::RoomAt(g.x + 0.5f, g.y + 0.5f, g.level);
    if (full || room != g.lastRoom || g.level != g.lastRoomLevel) {
        std::string name = world::RoomNameAt(g.x + 0.5f, g.y + 0.5f, g.level);
        if (!full && !g.lastRoomName.empty() && g.lastRoomLevel == g.level && !name.empty() && name != g.lastRoomName)
            parts.push_back(util::Format(S(Str::RoomChange), g.lastRoomName.c_str(), name.c_str()));
        else if (!name.empty())
            parts.push_back(name);
        std::string light = name.empty() ? "" : world::RoomLight(g.x, g.y, g.level);
        if (!light.empty()) parts.push_back(light);
        if (kind == Kind::Paper && !name.empty()) parts.push_back(util::Format(S(Str::PaperPlan), name.c_str()));
        g.lastRoom = room;
        g.lastRoomLevel = g.level;
        g.lastRoomName = name;
    }
    cues::TileSense t = cues::Sense(g.level, g.x, g.y);
    if (tiles) parts.push_back(cues::SurfaceWord(t.surface));  // what the floor or pool tool would cover
    std::string edges = tiles ? cues::EdgesLine(t) : cues::CornerEdgesLine(g.level, g.x, g.y);
    if (!edges.empty()) parts.push_back(edges);
    if (t.sloped) parts.push_back(S(Str::TerrainSloped));
    std::string line;
    for (const std::string& p : parts) line += (line.empty() ? "" : ", ") + p;
    line += (line.empty() ? "" : ". ") + util::Format(S(tiles ? Str::PlaceTile : Str::BuildCorner), g.x, g.y);
    speech::Say(line);
    std::vector<std::string> details = {line};
    if (g.marked) details.push_back(util::Format(S(Str::BuildMarked), g.markX, g.markY));
    buffers::SetDetails(details);
    if (tiles) cues::Tile(g.level, g.x, g.y);
    else cues::Corner(g.level, g.x, g.y);
}

// The level the cursor works on at (x, y), coming from `level`, between the yard and a house on a
// foundation: down to the terrain off the foundation's floor (a wall drawn at the foundation's
// height over the yard built nothing: "nothing changed", 2026-12-12), up onto it from the yard. A
// corner touches the four tiles around it; a tile tool's cursor is its tile. Upper floors stay as
// the player chose them (a second storey's walls go up before its floor).
int FollowFloor(int x, int y, int level, bool tiles) {
    int w = 80, h = 80;
    game::LotSize(&w, &h);
    std::vector<std::pair<int, int>> around;
    if (tiles) around = {{x, y}};
    else around = {{x - 1, y - 1}, {x, y - 1}, {x - 1, y}, {x, y}};
    bool at0 = false, at1 = false, any = false;
    for (const auto& t : around) {
        if (t.first < 0 || t.second < 0 || t.first >= w || t.second >= h) continue;
        any = true;
        at0 |= game::FloorPatternAt(0, t.first, t.second) != 0;
        at1 |= game::FloorPatternAt(1, t.first, t.second) != 0;
    }
    if (!any) return level;
    if (level == 1 && !at1) {
        // Off the foundation, onto the yard, paved or not (a paved yard kept the map at the
        // foundation's level, 2026-12-12); not over a house's ground floor, where level 1 is the
        // second storey being built (the ground under it is indoors: a light room of its own).
        bool indoorsBelow = false;
        for (const auto& t : around)
            if (t.first >= 0 && t.second >= 0 && t.first < w && t.second < h &&
                game::FloorPatternAt(0, t.first, t.second) != 0 &&
                game::RoomOfType(t.first + 0.5f, t.second + 0.5f, 0, 0) > 0)
                indoorsBelow = true;
        if (!indoorsBelow) return 0;
    }
    if (level == 0 && !at0 && at1) {           // onto a foundation's floor, all of it around
        for (const auto& t : around)
            if (t.first >= 0 && t.second >= 0 && t.first < w && t.second < h && !game::FloorPatternAt(1, t.first, t.second))
                return 0;
        return 1;
    }
    return level;
}

// An arrow: one corner (Shift five), not past the lot's edge.
void MoveBy(int dx, int dy) {
    int w = 80, h = 80;
    game::LotSize(&w, &h);
    int x = std::clamp(g.x + dx, 0, w), y = std::clamp(g.y + dy, 0, h);  // corners: one more than tiles
    if (x == g.x && y == g.y) {
        speech::Say(S(Str::MapLotEdge));
        cues::LotEdge();
        return;
    }
    g.x = x;
    g.y = y;
    Kind kind = KindOf(game::CurrentTool());
    int level = FollowFloor(x, y, g.level, kind == Kind::Tiles || kind == Kind::Paper);
    if (level != g.level) {
        g.level = level;
        speech::Say(util::Format(S(Str::FloorNumber), world::CursorFloor(g.level)));
    }
    SayCorner();
}

// Enter with the wallpaper tool: every wall face inside the room under the cursor (outdoors, the
// outside walls' faces), papered with the style chosen, or stripped back to the wall's own with
// Ctrl, in one drag of the game's tool (the Sims 1 mod's way: a room at a time).
void PaperRoom(bool strip) {
    game::Ptr tool = game::CurrentTool();
    int room = game::RoomAt(g.x + 0.5f, g.y + 0.5f, g.level);
    int w = 80, h = 80;
    game::LotSize(&w, &h);
    static const int kDx[] = {-1, 0, 1, 0}, kDy[] = {0, 1, 0, -1};  // side 0 -x, 1 +y, 2 +x, 3 -y
    std::vector<game::WallFace> faces;
    for (int tx = 0; tx < w; tx++)
        for (int ty = 0; ty < h; ty++) {
            if (game::RoomAt(tx + 0.5f, ty + 0.5f, g.level) != room) continue;
            for (int d = 0; d < 4; d++)
                if (game::WallBetween(g.level, tx, ty, tx + kDx[d], ty + kDy[d])) faces.push_back({tx, ty, g.level, d});
        }
    std::string name = world::RoomNameAt(g.x + 0.5f, g.y + 0.5f, g.level);
    if (faces.empty()) {
        speech::Say(S(Str::PaperNoWalls));
        return;
    }
    g.fundsBefore = live::FundsText();
    int count = 0, price = 0;
    game::PaperFaces(tool, faces, strip, &count, &price);
    Log("wallpaper %s: room %d (%s), %d faces, %d taken", strip ? "off" : "on", room, name.c_str(), (int)faces.size(), count);
    if (count <= 0) {
        speech::Say(S(Str::BuildNothing));
        return;
    }
    speech::Say(util::Format(S(strip ? Str::PaperStripped : Str::PaperDone), count));
    g.waiting = true;  // the cost, once the funds show it
    g.draggedAt = GetTickCount64();
}

// Shift+Enter with a floor: the whole room under the cursor, whatever its shape (the game's
// Shift+click, its building tip 13); with Ctrl the room's floor is taken away.
void FillRoom(bool remove) {
    g.keptMark = g.marked;  // the player's own start, for after it
    g.keptX = g.markX;
    g.keptY = g.markY;
    g.marked = true;
    g.markX = g.x;
    g.markY = g.y;
    g.fundsBefore = live::FundsText();
    g.removing = remove;
    g.dragCtrl = remove;
    g.dragShift = true;
    g.dragStep = 1;
    Log("build: fill the room at %d,%d floor %d%s", g.x, g.y, g.level, remove ? " (remove)" : "");
}

void Drag(bool remove) {
    if (!g.marked) {
        speech::Say(S(Str::BuildNoMark));
        return;
    }
    game::Ptr tool = game::CurrentTool();
    if (!IsDragTool(tool)) {
        Log("build: the current tool is %s", game::ClassName(tool).c_str());
        g = State();
        return;
    }
    g.fundsBefore = live::FundsText();
    g.removing = remove;
    g.dragCtrl = remove;
    g.dragStep = 1;  // the ticks send the mouse messages, a frame apart as a real drag's are
    Log("build: drag from %d,%d to %d,%d floor %d%s", g.markX, g.markY, g.x, g.y, g.level, remove ? " (remove)" : "");
}

// After a wall is built: a Sim of the family indoors in a room with no door is shut in (the
// game lets it happen; Ctrl+Z undoes the wall).
void CheckShutIn() {
    std::vector<game::WallObject> walls = game::WallObjects();
    static const int kDx[] = {-1, 0, 1, 0}, kDy[] = {0, 1, 0, -1};  // 0 -x, 2 +y, 4 +x, 6 -y
    for (int id : game::FamilySimIds()) {
        game::LotObject sim;
        if (!game::ReadLotObject(id, &sim) || sim.x < 0) continue;
        int room = game::RoomAt(sim.x, sim.y, sim.level);
        if (room < 0) continue;
        std::string outside = world::RoomNameAt(sim.x, sim.y, sim.level);
        bool door = false;
        for (const game::WallObject& w : walls) {
            if (w.type != 8 || w.level != sim.level) continue;
            int d = (w.direction / 2) & 3;
            if (game::RoomAt(w.x, w.y, w.level) == room || game::RoomAt(w.x - kDx[d], w.y - kDy[d], w.level) == room) door = true;
        }
        LogVerbose("shut-in check: sim %d in room %d (%s), door %d", id, room, outside.c_str(), door ? 1 : 0);
        if (door) continue;
        // A room open to the outside (no walls all round) is the lot itself: RoomAt gives the
        // outdoors a room of its own, which never has doors of its own either; skip rooms
        // bigger than a house could be.
        int tiles = 0;
        for (int tx = 0; tx < 80 && tiles < 400; tx++)
            for (int ty = 0; ty < 80; ty++)
                if (game::RoomAt(tx + 0.5f, ty + 0.5f, sim.level) == room) tiles++;
        if (tiles >= 400) continue;
        std::string first, last;
        game::SimName(id, &first, &last);
        buffers::Event(util::Format(S(Str::BuildShutIn), first.c_str(), outside.c_str()));
    }
}

}  // namespace

int FloorAt(int x, int y, int level) { return FollowFloor(x, y, level, true); }

bool Active() { return g.active; }

bool PaperCursor() { return g.active && KindOf(game::CurrentTool()) == Kind::Paper; }

void CheckShutInNow() { CheckShutIn(); }

bool CursorTile(int* x, int* y, int* level) {
    if (!g.active) return false;
    *x = g.x;
    *y = g.y;
    *level = g.level;
    return true;
}

void Begin(const std::string& toolName) {
    g = State();
    g.active = true;
    g.name = toolName;
    g.begunAt = GetTickCount64();
    game::LotObject sim;
    int id = game::SelectedSimId();
    if (id && game::ReadLotObject(id, &sim) && sim.x >= 0) {
        g.x = (int)std::lround(sim.x);
        g.y = (int)std::lround(sim.y);
        g.level = sim.level;
    } else {
        g.x = g.y = 10;
    }
    Log("build cursor for %s from %d,%d floor %d", toolName.c_str(), g.x, g.y, g.level);
}

// Said once the game has given the tool: a style whose tool the cursor does not know never teaches
// keys that would not work.
void Introduce() {
    g.introduced = true;
    speech::Say(util::Format(S(Str::BuildBegin), g.name.c_str()));
    cues::Reset();
    // Where it starts, as an arrow says it (the first line said nothing of the place).
    SayCorner(true);
}

std::string FundsChange(const std::string& beforeText) {
    std::string funds = live::FundsText();
    long long before = FundsValue(beforeText), after = FundsValue(funds);
    if (funds == beforeText || before < 0 || after < 0 || before == after) return "";
    std::string change = (after < before ? "-" : "+") + util::Money((int)std::llabs(after - before));
    return util::Format(S(Str::FundsChanged), change.c_str(), funds.c_str());
}

// The panel's own button, by its design-time caption ("Undo" in buy mode, "undo" in build mode).
game::Ptr UndoButton(game::Ptr w, const char* caption, int depth = 0) {
    if (!w || depth > 25 || !game::Visible(w)) return 0;
    if (game::IsButton(w) && _stricmp(game::Caption(w).c_str(), caption) == 0) return w;
    for (game::Ptr c : game::Children(w))
        if (game::Ptr found = UndoButton(c, caption, depth + 1)) return found;
    return 0;
}

void NoteUndo(bool redo) {
    game::Ptr button = UndoButton(game::MainWindow(), redo ? "redo" : "undo");
    if (button && !game::Enabled(button)) {
        speech::Say(S(redo ? Str::NothingToRedo : Str::NothingToUndo));
        return;
    }
    g_undoAt = GetTickCount64();
    g_undoRedo = redo;
    g_undoFunds = live::FundsText();
}

bool OnKey(WPARAM vk, bool shift, bool ctrl) {
    if (!g.active) return false;
    int step = shift ? 5 : 1;
    switch (vk) {
    case VK_UP: if (ctrl) return false; MoveBy(0, -step); return true;
    case VK_DOWN: if (ctrl) return false; MoveBy(0, step); return true;
    case VK_LEFT: if (ctrl) return false; MoveBy(-step, 0); return true;
    case VK_RIGHT: if (ctrl) return false; MoveBy(step, 0); return true;
    case VK_PRIOR: case VK_NEXT:
        // Level 0 is the terrain, 1 the floor of a house on a foundation (or the floor above).
        // One floor above what is built, for its walls; no further.
        if (vk == VK_PRIOR && g.level >= 1 && !map::FloorExists(g.level) && !map::FloorExists(g.level + 1)) {
            speech::Say(util::Format(S(Str::MapNoFloor), world::CursorFloor(g.level + 1)));
            return true;
        }
        g.level = std::max(0, g.level + (vk == VK_PRIOR ? 1 : -1));
        speech::Say(util::Format(S(Str::FloorNumber), world::CursorFloor(g.level)));
        SayCorner(true);
        return true;
    case VK_TAB:  // no list to walk here, and the focus stays: Enter builds
        SayCorner(true);
        return true;
    case VK_SPACE:
        if (KindOf(game::CurrentTool()) == Kind::Paper) {
            speech::Say(S(Str::PaperNoStart));
            return true;
        }
        g.marked = true;
        g.markX = g.x;
        g.markY = g.y;
        speech::Say(util::Format(S(Str::BuildMarked), g.x, g.y));
        return true;
    case VK_RETURN:
        if (KindOf(game::CurrentTool()) == Kind::Paper) PaperRoom(ctrl);
        else if (shift && game::IsKindOf(game::CurrentTool(), "cTSUserToolFloorPattern")) FillRoom(ctrl);
        else Drag(ctrl);
        return true;
    case VK_HOME: {
        game::LotObject sim;
        int id = game::SelectedSimId();
        if (id && game::ReadLotObject(id, &sim) && sim.x >= 0) {
            g.x = (int)std::lround(sim.x);
            g.y = (int)std::lround(sim.y);
            g.level = sim.level;
        }
        SayCorner();
        return true;
    }
    case 'R':
        if (ctrl) return false;
        SayCorner(true);
        return true;
    case VK_ESCAPE:
        g = State();
        speech::Say(S(Str::Cancelled));
        return false;
    default:
        return false;
    }
}

void Tick() {
    if (g_undoAt && GetTickCount64() - g_undoAt > 600) {  // the game's Ctrl+Z / Ctrl+Y: what it did with the money
        g_undoAt = 0;
        std::string money = FundsChange(g_undoFunds);
        buffers::Event(std::string(S(g_undoRedo ? Str::Redone : Str::Undone)) + (money.empty() ? "" : ". " + money));
    }
    if (game::g_shutInCheckRequested) {
        game::g_shutInCheckRequested = false;
        CheckShutIn();
    }
    if (!g.active) return;
    if (!world::LotViewActive()) {
        g = State();
        return;
    }
    // The tool changed (another style, another build tool, buy mode): the cursor is done.
    game::Ptr tool = game::CurrentTool();
    if (GetTickCount64() - g.begunAt > 1000 && !IsDragTool(tool)) {
        // A tool the cursor does not know yet (roofs, terrain, railings): its keys would die in silence.
        Log("build cursor ends: tool %s", game::ClassName(tool).c_str());
        bool known = g.toolSeen;
        g = State();
        speech::Say(S(known ? Str::BuildCursorEnd : Str::ToolNotYet));
        return;
    }
    g.toolSeen = g.toolSeen || IsDragTool(tool);
    if (!g.introduced && g.toolSeen) Introduce();
    if (g.dragStep) {
        // 1: move to the start, 2: press, 3-4: move to the end, 5: release.
        int step = g.dragStep++;
        bool atEnd = step >= 3;
        float centre = KindOf(tool) == Kind::Tiles ? 0.5f : 0.0f;  // tiles by their centre, corners exactly
        game::SetPickOverride(true, (atEnd ? g.x : g.markX) + centre, (atEnd ? g.y : g.markY) + centre, g.level);
        if (g.dragCtrl) game::SetSyntheticModifier(VK_CONTROL, true);
        if (g.dragShift) game::SetSyntheticModifier(VK_SHIFT, true);
        int message = step == 2 ? 4 : step == 5 ? 5 : 3;
        int picks = game::PickCount();
        bool sent = game::ToolMessage(tool, step == 1 ? 0 : 1, message, 1280 + step, 640);
        LogVerbose("build drag step %d: message %d %s, %d picks", step, message, sent ? "sent" : "failed", game::PickCount() - picks);
        if (step == 5) {
            if (g.dragCtrl) game::SetSyntheticModifier(VK_CONTROL, false);
            bool filled = g.dragShift;
            if (filled) {
                game::SetSyntheticModifier(VK_SHIFT, false);
                g.dragShift = false;
                g.marked = g.keptMark;
                g.markX = g.keptX;
                g.markY = g.keptY;
            }
            game::SetPickOverride(false);
            g.dragStep = 0;
            g.waiting = true;
            g.draggedAt = GetTickCount64();
            // The next wall usually starts where this one ended; a floor's or a pool's rectangle
            // keeps its mark, so Ctrl+Enter takes away what Enter just laid (it took the
            // cursor's tile only).
            if (KindOf(tool) != Kind::Tiles) {
                g.markX = g.x;
                g.markY = g.y;
            }
        }
        return;
    }
    if (g.waiting && GetTickCount64() - g.draggedAt > 400) {
        g.waiting = false;
        std::string funds = live::FundsText();
        long long before = FundsValue(g.fundsBefore), after = FundsValue(funds);
        if (funds == g.fundsBefore || before < 0 || after < 0) {
            buffers::Event(S(Str::BuildNothing));
        } else {
            // What it cost (or what came back), then the funds left.
            std::string change = util::Money((int)std::llabs(after - before));
            buffers::Event(util::Format(S(after < before ? Str::BuildDone : Str::BuildRemoved), change.c_str(), funds.c_str()));
            if (KindOf(game::CurrentTool()) == Kind::Corners) CheckShutIn();
        }
    }
}

}  // namespace nav::build
