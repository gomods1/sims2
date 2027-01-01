#include "placement.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <vector>

#include "../game/addresses.h"
#include "../game/buy.h"
#include "../game/gz.h"
#include "../game/rtti.h"
#include "../game/cheats.h"
#include "../game/lotgrid.h"
#include "../game/mouse.h"
#include "../game/objects.h"
#include "../input/keyboard.h"
#include "../speech/speech.h"
#include "../util/log.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "buffers.h"
#include "build.h"
#include "cues.h"
#include "live.h"
#include "map.h"
#include "reach.h"
#include "world.h"

namespace nav::placement {
namespace {

// How long a move waits for the tool's verdict on the mouse's move before the mod asks the tool
// itself (a turn waits for the game's key).
constexpr ULONGLONG kVerdictWait = 150, kTurnWait = 400;
// The scan looks this far from the lot's corner for its edges, and at these floors (0 = the
// terrain; a floor with no tile on the lot ends it).
constexpr int kScanTiles = 80;
constexpr int kScanLevels = 4;

struct Spot {
    int x, y, level;
    int room;
    double distance;  // from the selected Sim (same floor first)
    int dirs = 0;     // the directions it fits in: bit d / 2 for direction d (0 west ... 6 north)
    int serves = 0;   // a seat here, turned to serveDir, is how this thing is used (a computer), 0 none
    int serveDir = 0;
    // The turn (game::SetHeldDirection's direction) that gave each of dirs: the same on the floor; on
    // a surface the game turns the object from the surface's own direction.
    int turn[4] = {-1, -1, -1, -1};
};

struct State {
    bool active = false;
    std::string name;
    int x = 0, y = 0, level = 1;  // the cursor's tile (level as game::LotObject::level)
    bool pending = false;         // a spot was sent; say it once the tool has judged it
    bool sayFacing = false;       // ... with the facing (after a turn)
    uint32_t verdictsBefore = 0;
    ULONGLONG sentAt = 0;
    bool placing = false;         // Enter was pressed: see whether the object went down
    ULONGLONG placedAt = 0;
    bool jitter = false;
    // The spots where the held object fits (in its current direction), found by a scan.
    std::vector<Spot> spots;
    bool scanned = false;
    int scanDirection = -1;
    int spotIndex = -1;           // in the current list (all spots, or one room's)
    bool roomMode = false;
    int roomLevel = 0, roomId = -1;
    // Picking up an object of the lot: the click was sent, see whether the tool holds it.
    bool pickingUp = false;
    uint32_t pickGuid = 0;
    ULONGLONG pickAt = 0;
    bool moving = false;          // the held object came from the lot (no copy follows)
    bool selling = false;         // Delete was pressed
    ULONGLONG sellAt = 0;
    bool removing = false;        // Delete on a door or window: picked up only to be sold
    bool takingOut = false;       // an inventory item's cell was clicked: wait for the hand (pickAt)
    bool door = false;            // Enter put down a door: is it usable? (doorX, doorY, doorDirection)
    int placedId = 0;             // Enter put down this object (not a door): can Sims get to it?
    uint32_t placedGuid = 0;      // and its GUID
    game::Ptr placedObject = 0;   // the object the hand held at Enter: still held after it, nothing went down
    bool direct = false;          // that click was sent again straight to the tool
    POINT mouse = {};             // where the virtual mouse was sent last (client pixels, a free spot of the 3D view)
    int doorX = 0, doorY = 0, doorDirection = 0;
    // The room the last line named (said again when it changes: "leaving X, entering Y").
    int lastRoom = -2, lastRoomLevel = 0;
    std::string lastRoomName;
    bool cueAfter = false;        // an arrow moved it: the tile's sounds after the verdict
    bool sizePending = false;     // the first line says how much floor it takes
    std::string prefix;           // said before the next line ("beside the bed")
    // Ctrl+Shift+PageDown/PageUp: the lot's things nearest the cursor first (ids), and the one
    // the held object was put beside last.
    std::vector<int> things;
    int thing = -1;
    // A moved object: where it stood (its spots come nearest there, as its room).
    bool hasOrigin = false;
    int originX = 0, originY = 0, originLevel = 0;
    std::string wallAfter;        // an arrow stopped at a wall after a few steps: said after the line
    ULONGLONG emptySince = 0;     // the hand holds nothing since (F2 rebuilds buy mode and empties it)
    bool everHeld = false;        // it has held the object since placing began
    bool quiet = false;           // the next copy's first verdict is not said (it stands on the one just put down)
    std::string fundsBefore;      // at Enter, Delete: what it cost or brought
    ULONGLONG enterAt = 0;        // Enter came while a door, snapping to its wall, was out of the hand
    bool answer = false;          // the next line answers a movement key: it cuts off what is being said
};
State g;

bool HandHolds(game::HeldObject* held = nullptr) {
    game::HeldObject h;
    bool holds = game::ReadHeldObject(game::CurrentTool(), &h) && h.holding;
    if (held) *held = h;
    return holds;
}

// ". 140 simoleones, quedan 9.360 simoleones": what the funds did since fundsBefore, "" for nothing.
std::string MoneyPart() {
    std::string line = build::FundsChange(g.fundsBefore);
    return line.empty() ? "" : ". " + line;
}

void Send() {
    game::SetPickOverride(true, g.x + 0.5f, g.y + 0.5f, g.level);
    // The tool picks on mouse moves: move by a pixel so the game sees one.
    // A free point of the 3D view: with one fixed for a 2560x1600 window (1280, 640) neither the moves
    // nor the clicks reached the tool on a smaller one (2026-12-25, a tester's buy mode; measured at
    // 1280x800: nothing arrives from x 1280, the window's edge, nor from y 656, the buy catalog).
    g.jitter = !g.jitter;
    g.mouse = game::ScenePoint();
    if (g.jitter) g.mouse.x++;
    game::MouseMove(g.mouse.x, g.mouse.y);
    game::PlacementVerdict(&g.verdictsBefore);
    g.pending = true;
    g.sentAt = GetTickCount64();
    g.emptySince = 0;  // a door snaps anew with each move
}

// The tool's verdict on the cursor's spot, asked of the tool itself, from a neighbour (a spot judged
// last is not judged again).
void Judge() {
    game::Ptr tool = game::CurrentTool();
    game::HeldObject held;
    if (!tool || !game::ReadHeldObject(tool, &held) || !held.holding) return;
    int px = g.x >= 1 ? g.x - 1 : g.x + 1;
    game::CheckSpot(tool, px + 0.5f, g.y + 0.5f, g.level);
    game::CheckSpot(tool, g.x + 0.5f, g.y + 0.5f, g.level);
}

void Stop() {
    game::SetPickOverride(false);
    game::MouseRelease();
    g = State();
}

int Direction() {
    game::HeldObject held;
    return game::ReadHeldObject(game::CurrentTool(), &held) ? held.direction : 0;
}

// The object's direction as the lot's compass: 0 faces -x (west), 2 +y (south), 4 +x (east),
// 6 -y (north) (verified on a dining set: each chair faces the table).
std::string Facing(int direction) {
    static const Str kNames[] = {Str::DirWest, Str::DirSouth, Str::DirEast, Str::DirNorth};
    return util::Format(S(Str::PlaceFacing), S(kNames[(direction / 2) & 3]));
}

// A door or window: which wall of its room it is on and the room behind it. The object faces its
// direction from the tile in front of the wall; behind it is the tile one step back.
std::string WallPart(int x, int y, int level) {
    game::HeldObject held;
    if (!game::ReadHeldObject(game::CurrentTool(), &held) || (held.objectType != 8 && held.objectType != 9)) return "";
    static const int kDx[] = {-1, 0, 1, 0}, kDy[] = {0, 1, 0, -1};  // 0 -x, 2 +y, 4 +x, 6 -y
    static const Str kSides[] = {Str::DirEast, Str::DirNorth, Str::DirWest, Str::DirSouth};  // behind
    int d = (held.direction / 2) & 3;
    float bx = x + 0.5f - kDx[d], by = y + 0.5f - kDy[d];
    std::string behind = world::RoomNameAt(bx, by, level);
    std::string line = util::Format(S(Str::PlaceWallSide), S(kSides[d]));
    int frontId = game::RoomAt(x + 0.5f, y + 0.5f, level), behindId = game::RoomAt(bx, by, level);
    if (behind.empty() || frontId == behindId) return line;
    // Rooms are named from their contents: two rooms can share a name.
    bool sameName = behind == world::RoomNameAt(x + 0.5f, y + 0.5f, level);
    line += ", " + util::Format(S(sameName ? Str::PlaceLeadsToAnother : Str::PlaceLeadsTo), behind.c_str());
    return line;
}

const int kStepX[] = {-1, 0, 1, 0}, kStepY[] = {0, 1, 0, -1};  // direction / 2: 0 -x, 2 +y, 4 +x, 6 -y

// ---- Seats for what is used sitting down (ported from the Sims 1 mod's tester feedback, 2026-11-06:
// a tester could not get a chair to work for the computer on his desk) ----

// Something used sitting down: standing on a desk or a table (a computer on its desk: its +0xaa,
// the desk's OBJD sub-sort) and sold as electronics, appliances or miscellaneous. A microwave on a
// counter is used standing (it was offered a chair before the sub-sort was read), a lamp on a side
// table is lighting.
bool UsedSitting(const game::LotObject& o) {
    using namespace game::addr::objd;
    if (o.person || !(o.functionFlags & (kFnElectronics | kFnAppliances | kFnMiscellaneous))) return false;
    int container = game::ContainerOf(o.id);
    int sort = container ? game::ObjdField(container, kFieldFunctionSubsort) : -1;
    return sort > 0 && (sort & (kSurfaceDesk | kSurfaceTable)) != 0;
}

// A one-tile seat (a chair, a stool): what can stand at a desk.
bool IsSeat(const game::LotObject& o, const std::vector<game::PlacedPart>& parts) {
    return !o.person && (o.functionFlags & game::addr::objd::kFnComfort) && game::ObjectTiles(o.id, parts).size() <= 1;
}

// The direction from one tile toward another beside it (or nearly): 0 -x, 2 +y, 4 +x, 6 -y.
int DirectionToward(int x, int y, int tx, int ty) {
    int dx = tx - x, dy = ty - y;
    if (std::abs(dx) >= std::abs(dy)) return dx > 0 ? 4 : 0;
    return dy > 0 ? 2 : 6;
}

// The things of a floor used sitting down, with the tiles their seats stand on: the container's
// sitting routing slots (its desk's chair spot), facing the thing's own tile.
struct Sitting {
    int id = 0;
    int x = 0, y = 0;  // the thing's tile
    std::vector<std::pair<int, int>> seatTiles;
};
std::vector<Sitting> SittingThings(int level) {
    std::vector<Sitting> out;
    for (const game::LotObject& o : game::LotObjects()) {
        if (o.level != level || o.x < 0 || !UsedSitting(o)) continue;
        Sitting s;
        s.id = o.id;
        s.x = (int)o.x;
        s.y = (int)o.y;
        int container = game::ContainerOf(o.id);
        std::vector<game::UseSpot> spots = game::UseSpots(o.id);
        if (spots.empty()) spots = game::UseSpots(container);
        for (const game::UseSpot& u : spots)
            if (u.sitting) s.seatTiles.push_back({u.tileX, u.tileY});
        // A desk flags no slot as sitting (read live: eight spots around it): the seat stands on
        // its front spot, facing it (the Contreras' office chair, east of a desk facing east).
        game::LotObject c;
        if (s.seatTiles.empty() && game::ReadLotObject(container, &c)) {
            int d = (c.direction / 2) & 3;
            std::pair<int, int> front = {(int)c.x + kStepX[d], (int)c.y + kStepY[d]};
            for (const game::UseSpot& u : spots)
                if (u.tileX == front.first && u.tileY == front.second) s.seatTiles.push_back(front);
        }
        LogVerbose("used sitting: %s (#%d) at %d,%d, %d seat tiles", o.name.c_str(), o.id, s.x, s.y, (int)s.seatTiles.size());
        if (!s.seatTiles.empty()) out.push_back(s);
    }
    return out;
}

// The thing a seat standing on (x, y) facing `direction` serves, 0 none.
int SeatServes(const std::vector<Sitting>& things, int x, int y, int direction) {
    for (const Sitting& t : things)
        for (const auto& st : t.seatTiles)
            if (st.first == x && st.second == y && DirectionToward(x, y, t.x, t.y) == (direction & 6)) return t.id;
    return 0;
}

std::string NameOfId(int id) {
    game::LotObject o;
    return id && game::ReadLotObject(id, &o) ? world::DisplayName(o) : "";
}

// The held object's own id on the lot (its parts carry it as their lead), 0 when unknown.
int HeldId(const game::HeldObject& held) {
    if (!held.object) return 0;
    for (const game::LotObject& o : game::LotObjects())
        if (o.ptr == held.object) return o.id;
    return 0;
}

// The tiles the held object covers where it stands now: its parts' tiles when they are on the
// cursor's tile with it, else the cursor's tile alone.
std::vector<std::pair<int, int>> HeldTiles(int heldId) {
    std::vector<std::pair<int, int>> tiles = heldId ? game::ObjectTiles(heldId, game::PlacedParts())
                                                    : std::vector<std::pair<int, int>>{};
    if (std::find(tiles.begin(), tiles.end(), std::make_pair(g.x, g.y)) == tiles.end()) {
        // held, it stands nowhere: its parts' offsets from its definition, its lead on the cursor
        game::HeldObject held;
        if (game::ReadHeldObject(game::CurrentTool(), &held) && held.object)
            tiles = game::HeldFootprint(held.object, held.direction, g.x, g.y);
        if (std::find(tiles.begin(), tiles.end(), std::make_pair(g.x, g.y)) == tiles.end()) tiles = {{g.x, g.y}};
    }
    return tiles;
}

// "ocupa 6 casillas: 3 de oeste a este, 2 de norte a sur" (a multi-tile object; a bed "facing
// north" can lie west to east), empty for one tile.
std::string SizeLine(const std::vector<std::pair<int, int>>& tiles) {
    if (tiles.size() < 2) return "";
    int x0 = tiles[0].first, x1 = x0, y0 = tiles[0].second, y1 = y0;
    for (const auto& t : tiles) {
        x0 = std::min(x0, t.first);
        x1 = std::max(x1, t.first);
        y0 = std::min(y0, t.second);
        y1 = std::max(y1, t.second);
    }
    return util::Format(S(Str::ObjectSize), (int)tiles.size(), x1 - x0 + 1, y1 - y0 + 1);
}

// The names of the things standing on these tiles (the held object left out), each once.
std::string NamesOn(const std::vector<std::pair<int, int>>& tiles, int level, int heldId, bool faced = false) {
    std::vector<std::string> names;
    for (const auto& t : tiles)
        for (const game::LotObject& o : world::ThingsAt(t.first, t.second, level)) {
            if (o.id == heldId) continue;
            // What a thing faces stands on the floor: not a ceiling lamp above the tile.
            if (faced && o.name.find("Ceiling") != std::string::npos) continue;
            std::string n = world::DisplayName(o);
            if (!n.empty() && std::find(names.begin(), names.end(), n) == names.end()) names.push_back(n);
        }
    // A door's way through: its parts stand on the tile in front and the one behind, which the
    // game keeps clear (the lists leave doors out of a tile's things; the line named nothing).
    if (!faced)
        for (const game::PlacedPart& p : game::PlacedParts()) {
            if (p.type != 8 || p.level != level || p.lead == heldId || p.id == heldId) continue;
            if (std::find(tiles.begin(), tiles.end(), std::make_pair(p.tileX, p.tileY)) == tiles.end()) continue;
            game::LotObject o;
            if (!game::ReadLotObject(p.lead ? p.lead : p.id, &o)) continue;
            std::string n = world::DisplayName(o);
            if (!n.empty() && std::find(names.begin(), names.end(), n) == names.end()) names.push_back(n);
        }
    std::string out;
    for (const std::string& n : names) out += (out.empty() ? "" : ", ") + n;
    return out;
}

// The tiles just in front of the held object (what a chair would face), in the same room: a
// window in the wall behind is not what it faces.
std::vector<std::pair<int, int>> FrontTiles(const std::vector<std::pair<int, int>>& tiles, int direction) {
    std::vector<std::pair<int, int>> out;
    int d = (direction / 2) & 3;
    for (const auto& t : tiles) {
        std::pair<int, int> n = {t.first + kStepX[d], t.second + kStepY[d]};
        if (std::find(tiles.begin(), tiles.end(), n) != tiles.end()) continue;
        if (game::RoomAt(n.first + 0.5f, n.second + 0.5f, g.level) != game::RoomAt(t.first + 0.5f, t.second + 0.5f, g.level))
            continue;
        out.push_back(n);
    }
    return out;
}

// What the held object looks at further off when nothing stands just in front (a tester turning a
// television heard nothing of the sofa three tiles away): the first thing along its facing, up
// to 8 tiles, in its room and before a wall. Its names, and in *distance the tiles to it.
std::string AheadNames(const std::vector<std::pair<int, int>>& tiles, int direction, int heldId, int* distance) {
    int d = (direction / 2) & 3;
    std::vector<std::pair<int, int>> row;  // the front edge's tiles, walked forward together
    for (const auto& t : tiles) {
        std::pair<int, int> n = {t.first + kStepX[d], t.second + kStepY[d]};
        if (std::find(tiles.begin(), tiles.end(), n) == tiles.end()) row.push_back(t);
    }
    std::vector<int> room(row.size());
    for (size_t i = 0; i < row.size(); i++) room[i] = game::RoomAt(row[i].first + 0.5f, row[i].second + 0.5f, g.level);
    std::vector<bool> alive(row.size(), true);
    for (int k = 1; k <= 8; k++) {
        std::vector<std::pair<int, int>> step;
        for (size_t i = 0; i < row.size(); i++) {
            if (!alive[i]) continue;
            std::pair<int, int> n = {row[i].first + kStepX[d], row[i].second + kStepY[d]};
            if (cues::WallStops(g.level, row[i].first, row[i].second, kStepX[d], kStepY[d], nullptr) ||
                game::RoomAt(n.first + 0.5f, n.second + 0.5f, g.level) != room[i]) {
                alive[i] = false;
                continue;
            }
            row[i] = n;
            step.push_back(n);
        }
        if (step.empty()) return "";
        std::string names = NamesOn(step, g.level, heldId, true);
        if (!names.empty()) {
            *distance = k;
            return names;
        }
    }
    return "";
}

// The lot's compass, 0 north ... 7 north-west (+x is east, +y south).
const Str kCompass[] = {Str::DirNorth, Str::DirNorthEast, Str::DirEast, Str::DirSouthEast,
                        Str::DirSouth, Str::DirSouthWest, Str::DirWest, Str::DirNorthWest};

// "a 3 casillas al este, a 2 casillas al norte": tiles toward each side, the sides in the order
// given (0 north, 2 east, 4 south, 6 west), none for 0.
std::string AwayWords(const std::vector<std::pair<int, int>>& tilesBySide) {
    std::string out;
    for (const auto& t : tilesBySide) {
        if (t.first <= 0) continue;
        const char* dir = S(kCompass[t.second & 7]);
        out += (out.empty() ? "" : ", ") +
               (t.first == 1 ? util::Format(S(Str::OneTileAway), dir) : util::Format(S(Str::TilesAway), t.first, dir));
    }
    return out;
}

// Which part of a held object of several tiles the cursor is on, and where the rest goes from
// there: "cursor en su esquina noroeste, se extiende a 1 casilla al este, a 1 casilla al sur". A
// turn changes it, and nothing else told a player which way it would extend (the Sims 1 mod's
// tester, 2026-11-09). Empty for one tile.
std::string CursorPart(const std::vector<std::pair<int, int>>& tiles, int cx, int cy) {
    if (tiles.size() < 2) return "";
    int x0 = tiles[0].first, x1 = x0, y0 = tiles[0].second, y1 = y0;
    for (const auto& t : tiles) {
        x0 = std::min(x0, t.first);
        x1 = std::max(x1, t.first);
        y0 = std::min(y0, t.second);
        y1 = std::max(y1, t.second);
    }
    // -1 west / north end, +1 east / south end, 0 between, 2 the object is one tile that way
    int ew = x1 == x0 ? 2 : cx <= x0 ? -1 : cx >= x1 ? 1 : 0;
    int ns = y1 == y0 ? 2 : cy <= y0 ? -1 : cy >= y1 ? 1 : 0;
    bool ewEnd = ew == -1 || ew == 1, nsEnd = ns == -1 || ns == 1;
    std::string where;
    if (ewEnd && nsEnd)
        where = util::Format(S(Str::CursorCorner), S(kCompass[ns < 0 ? (ew < 0 ? 7 : 1) : (ew < 0 ? 5 : 3)]));
    else if (ewEnd && ns != 0)
        where = util::Format(S(Str::CursorEdge), S(kCompass[ew < 0 ? 6 : 2]));
    else if (nsEnd && ew != 0)
        where = util::Format(S(Str::CursorEdge), S(kCompass[ns < 0 ? 0 : 4]));
    else
        where = S(Str::CursorMiddle);
    std::string extent = AwayWords({{cy - y0, 0}, {x1 - cx, 2}, {y1 - cy, 4}, {cx - x0, 6}});
    return extent.empty() ? where : where + ", " + util::Format(S(Str::ObjectExtends), extent.c_str());
}

constexpr int kNearestFitRadius = 6;

bool OnLot(int x, int y) {
    int w = 0, h = 0;
    return x >= 0 && y >= 0 && (!game::LotSize(&w, &h) || (x < w && y < h));
}

// Where the held object fits after all when it does not on the cursor's tile facing its way:
// turned on the same tile ("cabe girado, mirando al sur": in the Sims 1 mod a pool ladder was on
// the right tile facing the wrong way), else the nearest tile it fits on, the cursor's room first
// at the same distance. The tool's own check (game::CheckSpot) judges each; the held object is put
// back on the cursor, turned as it was, before returning.
std::string FitHint(int direction) {
    game::Ptr tool = game::CurrentTool();
    if (!tool) return "";
    ULONGLONG start = GetTickCount64();
    int rawRotation = game::HeldRotation(tool);
    int lastX = g.x, lastY = g.y;  // the tool judges only a spot that differs from the last one

    int got = direction;  // what the object faced at the last check (on a surface, not d)
    auto fits = [&](int x, int y, int d) {
        game::SetHeldDirection(tool, d);
        if (x == lastX && y == lastY) {
            int px = OnLot(x + 1, y) ? x + 1 : x - 1;
            game::CheckSpot(tool, px + 0.5f, y + 0.5f, g.level);
        }
        lastX = x;
        lastY = y;
        bool ok = game::CheckSpot(tool, x + 0.5f, y + 0.5f, g.level) == 1;
        game::HeldObject h;
        got = game::ReadHeldObject(tool, &h) ? h.direction : d;
        return ok;
    };
    std::string hint;
    for (int k = 1; k < 4 && hint.empty(); k++) {
        int d = (direction + 2 * k) % 8;
        if (fits(g.x, g.y, d) && got != direction) hint = util::Format(S(Str::FitsTurned), Facing(got).c_str());
    }
    if (hint.empty()) {
        int room = game::RoomAt(g.x + 0.5f, g.y + 0.5f, g.level);
        std::vector<std::pair<int, std::pair<int, int>>> around;
        for (int dy = -kNearestFitRadius; dy <= kNearestFitRadius; dy++)
            for (int dx = -kNearestFitRadius; dx <= kNearestFitRadius; dx++) {
                int x = g.x + dx, y = g.y + dy;
                if ((dx == 0 && dy == 0) || !OnLot(x, y)) continue;
                // the cursor's room first at any distance (the arrows stop at its walls: "1 tile
                // east" through a wall was no help), then the others
                int key = (dx * dx + dy * dy) + (game::RoomAt(x + 0.5f, y + 0.5f, g.level) == room ? 0 : 1000);
                around.push_back({key, {x, y}});
            }
        std::stable_sort(around.begin(), around.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        // each facing in turn (the tile changes between checks), keeping the nearest found
        int bestKey = INT_MAX, bestX = 0, bestY = 0, bestDir = direction;
        for (int k = 0; k < 4; k++) {
            int d = (direction + 2 * k) % 8;
            for (const auto& c : around) {
                if (c.first >= bestKey) break;
                if (!fits(c.second.first, c.second.second, d)) continue;
                bestKey = c.first;
                bestX = c.second.first;
                bestY = c.second.second;
                bestDir = got;
                break;
            }
        }
        if (bestKey != INT_MAX) {
            int dx = bestX - g.x, dy = bestY - g.y;
            std::string offset = AwayWords({{-dy, 0}, {dx, 2}, {dy, 4}, {-dx, 6}});
            hint = util::Format(S(Str::NearestFit), offset.c_str(), Facing(bestDir).c_str());
            if (bestKey >= 1000) hint += ", " + world::RoomNameAt(bestX + 0.5f, bestY + 0.5f, g.level);
        } else {
            hint = util::Format(S(Str::NoFitNearby), kNearestFitRadius);
        }
    }
    // back on the cursor, as it was
    // (always from a neighbour: a spot the tool judged last is not judged again, and the verdict
    // must be the cursor's when the line's sounds and Enter read it)
    game::SetHeldRotation(tool, rawRotation);
    int px = OnLot(g.x + 1, g.y) ? g.x + 1 : g.x - 1;
    game::CheckSpot(tool, px + 0.5f, g.y + 0.5f, g.level);
    int back = game::CheckSpot(tool, g.x + 0.5f, g.y + 0.5f, g.level);
    if (back != 0) Log("fit hint: the cursor's spot judged %d on the way back", back);
    LogVerbose("fit hint after %llu ms: %s", GetTickCount64() - start, hint.c_str());
    return hint;
}

// "no cabe, choca con Sofá, saliendo de cocina, entrando en salón, mirando al norte, hacia
// Televisor, casilla 12, 30": the verdict first, what it runs into, the room when the cursor has
// just entered it (or always: full), the wall or the facing, what it faces; the tile last (in the
// Sims 1 mod a tester found coordinates first hard to follow).
std::string SpotLine(bool withFacing, bool full = false) {
    game::HeldObject held;
    bool tool = game::ReadHeldObject(game::CurrentTool(), &held);
    std::string tile = util::Format(S(Str::PlaceTile), g.x, g.y);
    if (tool && !held.overLot) return std::string(S(Str::PlaceOffLot)) + ", " + tile;
    int heldId = tool ? HeldId(held) : 0;
    std::vector<std::pair<int, int>> tiles = HeldTiles(heldId);
    std::vector<std::string> parts;
    int verdict = game::PlacementVerdict();
    if (verdict >= 0) parts.push_back(S(verdict == 1 ? Str::PlaceFits : Str::PlaceBlocked));
    if (verdict == 0) {  // which object is in the way (a tester: "it can't overlap another object, but which?")
        std::string in = NamesOn(tiles, g.level, heldId);
        // else the game's own reason, as a click would show it ("Debe estar contra una pared")
        int code = 0;
        std::string reason = tool ? util::CleanForSpeech(game::PlacementReason(game::CurrentTool(), &code)) : "";
        // What stands there is the reason only when the game says so: a computer over a coffee table
        // "runs into Coffee Table" hid that it goes on a desk (rugs and lamps were blamed too).
        bool intersects = code == game::kReasonIntersects || reason.empty();
        if (!intersects) parts.push_back(reason);
        else if (!in.empty()) parts.push_back(util::Format(S(Str::CollidesWith), in.c_str()));
        else if (!reason.empty()) parts.push_back(reason);
    }
    int room = game::RoomAt(g.x + 0.5f, g.y + 0.5f, g.level);
    if (full || room != g.lastRoom || g.level != g.lastRoomLevel) {
        std::string name = world::RoomNameAt(g.x + 0.5f, g.y + 0.5f, g.level);
        if (!full && !g.lastRoomName.empty() && g.lastRoomLevel == g.level && !name.empty() && name != g.lastRoomName)
            parts.push_back(util::Format(S(Str::RoomChange), g.lastRoomName.c_str(), name.c_str()));
        else if (!name.empty())
            parts.push_back(name);
        std::string light = name.empty() ? "" : world::RoomLight(g.x, g.y, g.level);
        if (!light.empty()) parts.push_back(light);
        g.lastRoom = room;
        g.lastRoomLevel = g.level;
        g.lastRoomName = name;
    }
    std::string wall = WallPart(g.x, g.y, g.level);
    // What the object faces, its own direction: on a surface (a desk, a table) the game turns it
    // from the surface's facing (read live 2026-12-07: a computer at rotation 2 faced 0 on a table
    // facing 0 and 4 on a desk facing 4, where the line had said west).
    int facing = held.direction;
    // What it stands on (a computer on a desk): the spots of such a thing are all on surfaces.
    if (heldId) {
        game::LotObject surface;
        if (int c = game::ContainerOf(heldId))
            if (game::ReadLotObject(c, &surface)) parts.push_back(util::Format(S(Str::OnSurface), world::DisplayName(surface).c_str()));
    }
    if (!wall.empty()) parts.push_back(wall);
    else {
        std::string edges = cues::EdgesLine(cues::Sense(g.level, g.x, g.y, heldId));  // the walls around it
        if (!edges.empty()) parts.push_back(edges);
        parts.push_back(Facing(facing));
    }
    if (wall.empty()) {
        std::string faced = NamesOn(FrontTiles(tiles, facing), g.level, heldId, true);
        int distance = 0;
        if (faced.empty()) faced = AheadNames(tiles, facing, heldId, &distance);
        if (!faced.empty() && distance > 1)
            parts.push_back(util::Format(S(Str::FacingThingAway), faced.c_str(), distance));
        else if (!faced.empty())
            parts.push_back(util::Format(S(Str::FacingThing), faced.c_str()));
    }
    // which part of it the cursor is on, after a turn or when asked (R) or first (sizePending)
    if (withFacing || full || g.sizePending) {
        std::string part = CursorPart(tiles, g.x, g.y);
        if (!part.empty()) parts.push_back(part);
    }
    parts.push_back(tile);
    std::string line;
    for (const std::string& p : parts) line += (line.empty() ? "" : ", ") + p;
    // last, as its own sentence: where it would fit (its facing must not read as the cursor's)
    if (verdict == 0 && tool && held.objectType != 8 && held.objectType != 9) {
        std::string hint = FitHint(held.direction);
        if (!hint.empty()) line += ". " + hint;
    }
    return line;
}

// The tool's rotation made to agree with what the held object faces, without turning it: a moved
// object keeps its own facing while the rotation is still the last object's (read live 2026-12-12: a
// counter facing north picked up at rotation 2, west), and the mod's turns and the scan's restoring
// write both. Over a surface the rotation counts from the surface's facing.
void SyncRotation() {
    game::Ptr tool = game::CurrentTool();
    game::HeldObject held;
    if (!game::ReadHeldObject(tool, &held) || !held.object || held.facing < 0) return;
    int surface = 0;
    game::LotObject c;
    if (int heldId = HeldId(held))
        if (int container = game::ContainerOf(heldId))
            if (game::ReadLotObject(container, &c)) surface = c.direction;
    int want = ((2 - held.facing + surface) % 8 + 8) % 8;
    int r = game::HeldRotation(tool);
    if (((r % 8) + 8) % 8 == want) return;
    Log("placing: rotation %d made %d (the object faces %d, surface %d)", r, want, held.facing, surface);
    game::SetHeldRotation(tool, want, false);
}

void Say(bool withFacing, bool full = false) {
    if (g.sizePending) SyncRotation();
    // The first line comes before the tool has judged the new object (read live: no verdict, then
    // one for a spot off the lot): judge the cursor's spot now.
    if (g.sizePending || game::PlacementVerdict() < 0) Judge();
    std::string line = SpotLine(withFacing, full);
    game::HeldObject held;
    bool tool = game::ReadHeldObject(game::CurrentTool(), &held);
    int heldId = tool ? HeldId(held) : 0;
    std::string size = SizeLine(HeldTiles(heldId));
    LogVerbose("placing line: held object %p (#%d, type %d), size \"%s\", rotation %d, object facing %d", (void*)held.object,
               heldId, held.objectType, size.c_str(), game::HeldRotation(game::CurrentTool()), held.facing);
    if (g.sizePending && tool && held.object) {  // not before the tool holds it
        g.sizePending = false;
        if (!size.empty()) line = size + ". " + line;
    }
    if (!g.prefix.empty()) {
        line = g.prefix + ": " + line;
        g.prefix.clear();
    }
    if (!g.wallAfter.empty()) {
        line += ". " + g.wallAfter;
        g.wallAfter.clear();
    }
    speech::Say(line);
    std::vector<std::string> details = {line, Facing(Direction()), world::WhereFromSim(g.x + 0.5f, g.y + 0.5f, g.level)};
    if (!size.empty()) details.push_back(size);
    buffers::SetDetails(details);
    if (g.cueAfter) {  // an arrow moved it: the tile's sounds, then whether it fits
        g.cueAfter = false;
        cues::Tile(g.level, g.x, g.y, heldId);
        int verdict = game::PlacementVerdict();
        if (verdict >= 0) cues::Fit(verdict == 1);
    }
}

// An arrow: one tile (Shift five); the verdict, then the line and the tile's sounds. A wall, fence
// or window stops it (a door does not), unless Alt is held: in the Sims 1 mod a tester left a
// room by accident.
// The level the cursor stands on at a tile, coming from `level`: down to the floor below when this
// level has none there (out of a house on a foundation onto the yard, off an upper storey), up onto
// a floor one level up from bare ground (into a house on a foundation: the ground beneath it has no
// floor). A tester moving around the lot heard "does not fit" everywhere, "as if in the air": the
// cursor had kept the Sim's level, the foundation's, over the yard.
int GroundLevel(int x, int y, int level) {
    int l = std::max(level, 0);
    while (l > 0 && !game::FloorPatternAt(l, x, y)) l--;
    if (l == 0 && level <= 0 && !game::FloorPatternAt(0, x, y) && game::FloorPatternAt(1, x, y)) l = 1;
    return l;
}

void MoveBy(int dx, int dy, bool throughWalls = false) {
    g.things.clear();  // "beside" starts again from here
    int steps = std::max(std::abs(dx), std::abs(dy));
    int sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sy = dy > 0 ? 1 : dy < 0 ? -1 : 0;
    int moved = 0, levelBefore = g.level;
    std::string wall;
    for (int i = 0; i < steps; i++) {
        if (cues::Sense(g.level, g.x + sx, g.y + sy).offLot) break;
        if (!throughWalls && cues::WallStops(g.level, g.x, g.y, sx, sy, &wall)) break;
        g.x += sx;
        g.y += sy;
        g.level = GroundLevel(g.x, g.y, g.level);
        moved++;
    }
    if (g.level != levelBefore) g.prefix = util::Format(S(Str::FloorNumber), world::CursorFloor(g.level));
    if (moved == 0) {
        if (!wall.empty()) {
            speech::Say(wall);
            cues::Blocked();
        } else {
            speech::Say(S(Str::MapLotEdge));
            cues::LotEdge();
        }
        return;
    }
    g.wallAfter = wall;
    g.spotIndex = -1;
    g.cueAfter = true;
    Send();
}

// Every tile of the lot on every floor where the held object fits, in each of its four directions
// (the tool's rotation is turned for each pass and put back). The tool judges each spot at once
// (game::CheckSpot), about 0.1 ms each.
void Scan() {
    game::Ptr tool = game::CurrentTool();
    g.spots.clear();
    g.scanned = true;
    g.scanDirection = Direction();
    g.spotIndex = -1;
    if (!tool) return;
    game::LotObject sim;
    int simId = game::SelectedSimId();
    bool haveSim = simId && game::ReadLotObject(simId, &sim) && sim.x >= 0;
    // A moved object's spots come nearest where it stood (its own room first); a new one's
    // nearest the Sim. In the Sims 1 mod a tester's moved furniture "jumped" to another room.
    if (g.moving && g.hasOrigin) {
        sim = game::LotObject{};
        sim.x = g.originX + 0.5f;
        sim.y = g.originY + 0.5f;
        sim.level = g.originLevel;
        haveSim = true;
    }
    ULONGLONG t0 = GetTickCount64();
    int checked = 0;
    // The lot is a rectangle from the corner: its size from the picks along two edges.
    int width = 0, depth = 0;
    for (int x = 0; x < kScanTiles; x++) {
        checked++;
        if (game::CheckSpot(tool, x + 0.5f, 1.5f, 0) == -2) {
            if (width) break;
        } else {
            width = x + 1;
        }
    }
    for (int y = 0; y < kScanTiles; y++) {
        checked++;
        if (game::CheckSpot(tool, 1.5f, y + 0.5f, 0) == -2) {
            if (depth) break;
        } else {
            depth = y + 1;
        }
    }
    std::map<long long, size_t> seen;  // spot -> index in g.spots
    int original = Direction();
    int rawRotation = game::HeldRotation(tool);
    // The tiles worth asking the tool about, by floor (a scan of every tile of every floor took 1.4 s
    // on the Contreras lot, 40 by 30, during which the game stands still): the terrain except under
    // a foundation (no floor there, a floor above), and upstairs a floor's tiles and the tiles beside
    // them (a window snaps to an outer wall from outside).
    std::vector<std::vector<char>> worth(kScanLevels, std::vector<char>((size_t)width * depth, 0));
    for (int level = 0; level < kScanLevels; level++)
        for (int x = 0; x < width; x++)
            for (int y = 0; y < depth; y++) {
                bool floor = game::FloorPatternAt(level, x, y) != 0;
                if (level == 0) {
                    worth[0][(size_t)x * depth + y] = floor || !game::FloorPatternAt(1, x, y);
                } else if (floor) {
                    for (int k = -1; k < 4; k++) {  // the tile itself (-1) and its four neighbours
                        int nx = k < 0 ? x : x + kStepX[k], ny = k < 0 ? y : y + kStepY[k];
                        if (nx < 0 || ny < 0 || nx >= width || ny >= depth) continue;
                        worth[level][(size_t)nx * depth + ny] = 1;
                    }
                }
            }
    // A door or window goes in a wall (each check of one took 0.36 ms, the scan 2.4 s): only tiles
    // with a wall on a side.
    game::HeldObject heldNow;
    if (game::ReadHeldObject(tool, &heldNow) && (heldNow.objectType == 8 || heldNow.objectType == 9)) {
        for (int level = 0; level < kScanLevels; level++)
            for (int x = 0; x < width; x++)
                for (int y = 0; y < depth; y++) {
                    char& w = worth[level][(size_t)x * depth + y];
                    if (!w) continue;
                    bool wall = false;
                    for (int k = 0; k < 4 && !wall; k++) wall = game::WallBetween(level, x, y, x + kStepX[k], y + kStepY[k], 7);  // fences too (gates)
                    w = wall;
                }
    }
    for (int pass = 0; pass < 4; pass++) {
    int direction = (original + 2 * pass) % 8;
    game::SetHeldDirection(tool, direction);
    for (int level = 0; level < kScanLevels; level++) {
        int onLot = 0;
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < depth; y++) {
                if (!worth[level][(size_t)x * depth + y]) continue;
                int v = game::CheckSpot(tool, x + 0.5f, y + 0.5f, level);
                checked++;
                if (v == -2) continue;
                onLot++;
                if (v != 1) continue;
                // Where the tool put it (a door snaps to the nearest wall): several tiles can give
                // the same spot, kept once; and the way it faces there (on a surface the game turns
                // it from the surface's own facing).
                game::HeldObject held;
                int sx = x, sy = y;
                int facing = direction;
                if (game::ReadHeldObject(tool, &held)) {
                    if (held.x >= 0) {
                        sx = (int)std::floor(held.x);
                        sy = (int)std::floor(held.y);
                    }
                    if (held.object) facing = held.direction;
                }
                int bit = (facing / 2) & 3;
                long long key = ((long long)level << 40) | ((long long)(sx & 0xfffff) << 20) | (sy & 0xfffff);
                auto known = seen.find(key);
                if (known != seen.end()) {
                    Spot& k = g.spots[known->second];
                    k.dirs |= 1 << bit;
                    if (k.turn[bit] < 0) k.turn[bit] = direction;
                    continue;
                }
                seen[key] = g.spots.size();
                Spot s = {sx, sy, level, game::RoomAt(sx + 0.5f, sy + 0.5f, level), 0, 1 << bit};
                s.turn[bit] = direction;
                if (haveSim) {
                    s.distance = std::hypot(sx + 0.5 - sim.x, sy + 0.5 - sim.y);
                    if (level != sim.level) s.distance += 1000.0 * std::abs(level - sim.level);
                } else {
                    s.distance = sx + sy;
                }
                g.spots.push_back(s);
            }
        }
        if (!onLot && level > 0) break;
    }
    }
    game::SetHeldRotation(tool, rawRotation);
    // The Sim's room first (a moved object's own), then nearest: the nearest spot was often behind a
    // wall, in a room the arrows do not reach without going round.
    int homeRoom = haveSim ? game::RoomAt(sim.x, sim.y, sim.level) : -1;
    int homeLevel = haveSim ? sim.level : 0;
    std::stable_sort(g.spots.begin(), g.spots.end(), [&](const Spot& a, const Spot& b) {
        bool ah = a.level == homeLevel && a.room == homeRoom, bh = b.level == homeLevel && b.room == homeRoom;
        if (ah != bh) return ah;
        return a.distance < b.distance;
    });
    // A seat: the spots where it would be how something is used sitting down (the chair for the
    // computer on a desk) come first, turned to face it.
    game::HeldObject held;
    game::LotObject heldObject;
    std::vector<game::PlacedPart> parts = game::PlacedParts();
    if (game::ReadHeldObject(tool, &held) && game::ReadLotObject(HeldId(held), &heldObject) && IsSeat(heldObject, parts)) {
        std::map<int, std::vector<Sitting>> byLevel;
        int serving = 0;
        for (Spot& sp : g.spots) {
            if (!byLevel.count(sp.level)) byLevel[sp.level] = SittingThings(sp.level);
            for (int d = 0; d < 4 && !sp.serves; d++) {
                if (!(sp.dirs & (1 << d))) continue;
                if (int id = SeatServes(byLevel[sp.level], sp.x, sp.y, 2 * d)) {
                    sp.serves = id;
                    sp.serveDir = 2 * d;
                    serving++;
                }
            }
        }
        std::stable_partition(g.spots.begin(), g.spots.end(), [](const Spot& a) { return a.serves != 0; });
        Log("placement scan: a seat, %d spots serve something used sitting", serving);
    }
    Log("placement scan: lot %dx%d, %d spots fit of %d checked, direction %d, %llu ms", width, depth,
        (int)g.spots.size(), checked, g.scanDirection, GetTickCount64() - t0);
    Send();  // the held object back on the cursor
}

void EnsureScan() {
    if (!g.scanned) Scan();
}

// The directions a spot fits in, as the lot's compass ("mirando al norte o al este").
std::string Directions(int dirs) {
    static const Str kNames[] = {Str::DirWest, Str::DirSouth, Str::DirEast, Str::DirNorth};
    std::string names;
    for (int d = 0; d < 4; d++) {
        if (!(dirs & (1 << d))) continue;
        if (!names.empty()) names += ", ";
        names += S(kNames[d]);
    }
    return util::Format(S(Str::PlaceFacing), names.c_str());
}

std::vector<const Spot*> CurrentList() {
    std::vector<const Spot*> out;
    for (const Spot& s : g.spots)
        if (!g.roomMode || (s.level == g.roomLevel && s.room == g.roomId)) out.push_back(&s);
    return out;
}

void GoTo(const Spot& s, int index, int count, const std::string& prefix) {
    g.things.clear();
    g.x = s.x;
    g.y = s.y;
    g.level = s.level;
    // Turned to a direction it fits in there (the current one if it does); a seat toward what it serves.
    int now = Direction();
    auto turnTo = [&](int bit) { game::SetHeldDirection(game::CurrentTool(), s.turn[bit] >= 0 ? s.turn[bit] : 2 * bit); };
    if (s.serves) {
        turnTo((s.serveDir / 2) & 3);
    } else if (!(s.dirs & (1 << ((now / 2) & 3)))) {
        for (int d = 0; d < 4; d++)
            if (s.dirs & (1 << d)) {
                turnTo(d);
                break;
            }
    } else if (s.turn[(now / 2) & 3] >= 0) {
        turnTo((now / 2) & 3);  // on a surface the same facing can need another turn than here
    }
    // A room's summary names the room already.
    std::string line = prefix.empty() ? world::RoomNameAt(s.x + 0.5f, s.y + 0.5f, s.level) : "";
    // What it would stand on there (a computer's spots are desks and tables): judged now, so the
    // held object is there to ask.
    {
        game::Ptr tool = game::CurrentTool();
        game::CheckSpot(tool, s.x + 0.5f, s.y + 0.5f, s.level);
        game::HeldObject held;
        int heldId = game::ReadHeldObject(tool, &held) ? HeldId(held) : 0;
        game::LotObject surface;
        if (int c = heldId ? game::ContainerOf(heldId) : 0)
            if (game::ReadLotObject(c, &surface))
                line += (line.empty() ? "" : ", ") + util::Format(S(Str::OnSurface), world::DisplayName(surface).c_str());
    }
    std::string wall = WallPart(s.x, s.y, s.level);
    if (!wall.empty()) line += (line.empty() ? "" : ", ") + wall;
    // The directions it fits in, unless any (doors and windows face their wall); a seat's spot by
    // what it serves ("para usar Ordenador sentado").
    std::string serves = s.serves ? NameOfId(s.serves) : "";
    if (!serves.empty()) line += (line.empty() ? "" : ", ") + Facing(s.serveDir) + ", " + util::Format(S(Str::SeatFor), serves.c_str());
    else if (wall.empty() && s.dirs != 0xf) line += (line.empty() ? "" : ", ") + Directions(s.dirs);
    std::string where = world::WhereFromSim(s.x + 0.5f, s.y + 0.5f, s.level);
    if (!where.empty()) line += (line.empty() ? "" : ", ") + where;
    line += ", " + util::Format(S(Str::ValueOfMax), index + 1, count);
    g.lastRoom = game::RoomAt(s.x + 0.5f, s.y + 0.5f, s.level);  // the spot names its room already
    g.lastRoomLevel = s.level;
    g.lastRoomName = world::RoomNameAt(s.x + 0.5f, s.y + 0.5f, s.level);
    speech::Say(prefix.empty() ? line : prefix + ". " + line);
    buffers::SetDetails({line, util::Format(S(Str::PlaceTile), s.x, s.y), Facing(Direction())});
    Send();
    g.pending = false;  // said already
}

void NextSpot(int delta) {
    EnsureScan();
    std::vector<const Spot*> list = CurrentList();
    if (list.empty()) {
        speech::Say(S(Str::PlaceNoSpot));
        return;
    }
    int n = (int)list.size();
    g.spotIndex = g.spotIndex < 0 ? (delta > 0 ? 0 : n - 1) : (g.spotIndex + delta + n) % n;
    GoTo(*list[g.spotIndex], g.spotIndex, n, "");
}

void NextRoom(int delta) {
    EnsureScan();
    // Rooms that have spots, in the order of their nearest spot (the Sim's own room first).
    std::vector<std::pair<int, int>> rooms;
    for (const Spot& s : g.spots) {
        std::pair<int, int> r = {s.level, s.room};
        if (std::find(rooms.begin(), rooms.end(), r) == rooms.end()) rooms.push_back(r);
    }
    if (rooms.empty()) {
        speech::Say(S(Str::PlaceNoSpot));
        return;
    }
    int at = -1;
    for (int i = 0; i < (int)rooms.size(); i++)
        if (g.roomMode && rooms[i] == std::make_pair(g.roomLevel, g.roomId)) at = i;
    int n = (int)rooms.size();
    int next = at < 0 ? (delta > 0 ? 0 : n - 1) : (at + delta + n) % n;
    g.roomMode = true;
    g.roomLevel = rooms[next].first;
    g.roomId = rooms[next].second;
    std::vector<const Spot*> list = CurrentList();
    const Spot& first = *list[0];
    std::string name = world::RoomNameAt(first.x + 0.5f, first.y + 0.5f, first.level);
    std::string summary = util::Format(S(Str::PlaceRoomSpots), name.c_str(), (int)list.size());
    g.spotIndex = 0;
    GoTo(first, 0, (int)list.size(), summary);
}

// Ctrl+Shift+PageDown/PageUp: the lot's things nearest the cursor first; the held object goes on a
// free tile beside the chosen one, in its room, facing it when it fits that way, else any way it
// fits; when nothing fits there, the first tile beside it, so the line says why (in the Sims 1
// mod a tester's chair at a desk took twenty spots).
void NextThing(int delta) {
    game::Ptr tool = game::CurrentTool();
    game::HeldObject held;
    if (!game::ReadHeldObject(tool, &held) || !held.holding) return;
    int heldId = HeldId(held);
    if (g.things.empty()) {
        std::vector<std::pair<double, int>> byDistance;
        for (const game::LotObject& o : game::LotObjects()) {
            if (o.person || o.id == heldId || o.level != g.level || o.x < 0 || !world::IsListed(o.id)) continue;
            byDistance.push_back({std::hypot(o.x - (g.x + 0.5), o.y - (g.y + 0.5)), o.id});
        }
        std::sort(byDistance.begin(), byDistance.end());
        for (const auto& d : byDistance) g.things.push_back(d.second);
        g.thing = -1;
    }
    if (g.things.empty()) {
        speech::Say(S(Str::NoObjects));
        return;
    }
    int n = (int)g.things.size();
    g.thing = g.thing < 0 ? (delta > 0 ? 0 : n - 1) : ((g.thing + delta) % n + n) % n;
    game::LotObject target;
    if (!game::ReadLotObject(g.things[g.thing], &target)) {
        g.things.clear();
        speech::Say(S(Str::NoObjects));
        return;
    }
    std::vector<std::pair<int, int>> body = game::ObjectTiles(target.id, game::PlacedParts());
    if (body.empty()) body.push_back({(int)target.x, (int)target.y});
    int original = Direction();
    int rawRotation = game::HeldRotation(tool);
    bool found = false;
    int bestX = -1, bestY = -1, bestDir = original;
    // A door or window goes in a wall, not on the floor beside a thing: the nearest spot of a wall
    // of the thing's room (the tool snaps it there), within four tiles of the thing.
    if (held.objectType == 8 || held.objectType == 9) {
        int room = game::RoomAt(target.x, target.y, g.level);
        std::vector<std::pair<int, std::pair<int, int>>> around;
        for (int dy = -4; dy <= 4; dy++)
            for (int dx = -4; dx <= 4; dx++) {
                int x = (int)target.x + dx, y = (int)target.y + dy;
                if (!OnLot(x, y) || game::RoomAt(x + 0.5f, y + 0.5f, g.level) != room) continue;
                bool wall = false;
                for (int k = 0; k < 4 && !wall; k++) wall = game::WallBetween(g.level, x, y, x + kStepX[k], y + kStepY[k], 7);
                if (wall) around.push_back({dx * dx + dy * dy, {x, y}});
            }
        std::stable_sort(around.begin(), around.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& c : around) {
            for (int k = 0; k < 4 && !found; k++) {
                int d = (original + 2 * k) % 8;
                game::SetHeldDirection(tool, d);
                if (game::CheckSpot(tool, c.second.first + 0.5f, c.second.second + 0.5f, g.level) != 1) continue;
                found = true;
                bestX = c.second.first;
                bestY = c.second.second;
                bestDir = d;
            }
            if (found) break;
        }
        if (!found) {
            game::SetHeldRotation(tool, rawRotation);
            speech::Say(util::Format(S(Str::BesideThing), world::DisplayName(target).c_str()) + ": " + S(Str::PlaceBlocked));
            return;
        }
    }
    for (int pass = 0; pass < 2 && !found; pass++)
        for (const auto& f : body) {
            for (int side = 0; side < 4 && !found; side++) {
                int tx = f.first + kStepX[side], ty = f.second + kStepY[side];
                if (std::find(body.begin(), body.end(), std::make_pair(tx, ty)) != body.end()) continue;
                if (game::RoomAt(tx + 0.5f, ty + 0.5f, g.level) != game::RoomAt(f.first + 0.5f, f.second + 0.5f, g.level))
                    continue;  // not through a wall
                int facing = (2 * side + 4) % 8;  // from that tile toward the thing
                if (bestX < 0) {
                    bestX = tx;
                    bestY = ty;
                    bestDir = facing;
                }
                for (int k = 0; k < (pass == 0 ? 1 : 4) && !found; k++) {
                    int d = (facing + 2 * k) % 8;
                    game::SetHeldDirection(tool, d);
                    if (game::CheckSpot(tool, tx + 0.5f, ty + 0.5f, g.level) != 1) continue;
                    found = true;
                    bestX = tx;
                    bestY = ty;
                    bestDir = d;
                }
            }
            if (found) break;
        }
    if (bestX < 0) {
        game::SetHeldRotation(tool, rawRotation);
        speech::Say(util::Format(S(Str::BesideThing), world::DisplayName(target).c_str()) + ": " + S(Str::PlaceBlocked));
        return;
    }
    game::SetHeldDirection(tool, bestDir);
    g.x = bestX;
    g.y = bestY;
    g.spotIndex = -1;
    g.cueAfter = true;
    g.prefix = util::Format(S(Str::BesideThing), world::DisplayName(target).c_str());
    Log("beside %s (%d): tile %d,%d direction %d, %s", world::DisplayName(target).c_str(), target.id, bestX, bestY, bestDir,
        found ? "fits" : "nothing fits");
    Send();
}

}  // namespace

namespace {

// After placing: how it is used sitting down. A seat: what it serves ("para usar Ordenador
// sentado"); a thing used sitting: the seat it is used from ("se usa desde Silla"). Empty otherwise.
std::string UsedHow(int placedId) {
    game::LotObject o;
    if (!game::ReadLotObject(placedId, &o)) return "";
    std::vector<game::PlacedPart> parts = game::PlacedParts();
    std::vector<Sitting> things = SittingThings(o.level);
    if (IsSeat(o, parts)) {
        std::string name = NameOfId(SeatServes(things, (int)o.x, (int)o.y, o.direction));
        return name.empty() ? "" : util::Format(S(Str::SeatFor), name.c_str());
    }
    for (const Sitting& t : things) {
        if (t.id != placedId) continue;
        for (const game::LotObject& seat : game::LotObjects())
            if (seat.level == o.level && seat.x >= 0 && IsSeat(seat, parts) &&
                SeatServes({t}, (int)seat.x, (int)seat.y, seat.direction) == t.id)
                return util::Format(S(Str::UsedFromSeat), world::DisplayName(seat).c_str());
    }
    return "";
}

}  // namespace

bool Active() { return g.active; }

bool CursorTile(int* x, int* y, int* level) {
    if (!g.active || g.pickingUp || g.takingOut) return false;
    *x = g.x;
    *y = g.y;
    *level = g.level;
    return true;
}

void ChangeFloor(int delta) {
    if (!g.active || g.pickingUp || g.removing) return;
    int want = g.level + delta;
    if (want < 0 || want > kScanLevels || !map::FloorExists(want)) {
        speech::Say(want < 0 ? std::string(S(Str::MapNoFloorBelow)) : util::Format(S(Str::MapNoFloor), world::CursorFloor(want)));
        return;
    }
    g.level = want;
    g.answer = true;
    g.things.clear();
    g.spotIndex = -1;
    g.cueAfter = true;
    g.prefix = util::Format(S(Str::FloorNumber), world::CursorFloor(g.level));
    Send();
}

void Move(int dx, int dy, bool throughWalls) {
    if (!g.active || g.pickingUp || g.removing) return;
    g.answer = true;
    MoveBy(dx, dy, throughWalls);
}

void Begin(const std::string& productName) {
    g = State();
    g.active = true;
    g.name = productName;
    // Start where the selected Sim stands (the player knows that place), else the lot's corner.
    game::LotObject sim;
    int id = game::SelectedSimId();
    if (id && game::ReadLotObject(id, &sim) && sim.x >= 0) {
        g.x = (int)std::floor(sim.x);
        g.y = (int)std::floor(sim.y);
        g.level = sim.level;
    } else {
        g.x = g.y = 10;
    }
    g.sizePending = true;
    cues::Reset();
    Log("placing %s from %d,%d floor %d", productName.c_str(), g.x, g.y, g.level);
    speech::Say(util::Format(S(Str::PlaceBegin), productName.c_str()));
    Send();
}

void BeginMove(game::Ptr object, uint32_t guid, const std::string& name, float x, float y, int level) {
    g = State();
    g.name = name;
    g.x = (int)std::floor(x);
    g.y = (int)std::floor(y);
    g.level = level;
    g.hasOrigin = true;
    g.originX = g.x;
    g.originY = g.y;
    g.originLevel = level;
    if (!game::ForceObjectPick(object)) {
        speech::Say(util::Format(S(Str::PlaceCannotPick), name.c_str()));
        return;
    }
    // The hand picks up what is under the cursor on a click: the object pick answers with this
    // object, the ground pick with its tile.
    game::SetPickOverride(true, g.x + 0.5f, g.y + 0.5f, g.level);
    g.mouse = game::ScenePoint();
    game::MouseClick(g.mouse.x, g.mouse.y);
    g.active = true;
    g.pickingUp = true;
    g.pickGuid = guid;
    g.pickAt = GetTickCount64();
    Log("picking up %s (%p) at %d,%d floor %d", name.c_str(), (void*)object, g.x, g.y, g.level);
}

void BeginRemove(game::Ptr object, uint32_t guid, const std::string& name, float x, float y, int level) {
    BeginMove(object, guid, name, x, y, level);
    g.removing = g.pickingUp;
    if (!g.removing) speech::Say(util::Format(S(Str::PortalNotRemoved), name.c_str()));
}

void BeginTakeOut(const std::string& name) {
    g = State();
    g.name = name;
    g.active = true;
    g.takingOut = true;
    g.pickAt = GetTickCount64();
}

bool OnKey(WPARAM vk, bool shift, bool ctrl) {
    if (!g.active || g.pickingUp || g.removing || g.takingOut) return false;
    int step = shift ? 5 : 1;
    // What these move is said once the tool has judged it: that line is their answer.
    if (vk != VK_RETURN && vk != VK_DELETE && vk != VK_ESCAPE) g.answer = true;
    switch (vk) {
    case VK_UP: if (ctrl) return false; MoveBy(0, -step); return true;
    case VK_DOWN: if (ctrl) return false; MoveBy(0, step); return true;
    case VK_LEFT: if (ctrl) return false; MoveBy(-step, 0); return true;
    case VK_RIGHT: if (ctrl) return false; MoveBy(step, 0); return true;
    // A spatial tool (NAVIGATION.md): the arrows move in space; its targets (the spots where it
    // fits) on PageDown / PageUp as the lot's things are (Tab too), Ctrl the rooms, Shift turns it.
    case VK_TAB:
        if (ctrl) return false;
        NextSpot(shift ? -1 : +1);
        return true;
    case VK_NEXT: case VK_PRIOR:
        if (ctrl && shift) NextThing(vk == VK_NEXT ? +1 : -1);  // beside the lot's things, nearest first
        else if (ctrl) NextRoom(vk == VK_NEXT ? +1 : -1);
        else if (shift) {  // the game's rotation key, judged again once it has turned (as , and .)
            g.pending = true;
            g.sayFacing = true;
            g.sentAt = GetTickCount64() + 150;
            game::PlacementVerdict(&g.verdictsBefore);
            input::PostGameKey(vk == VK_NEXT ? VK_OEM_PERIOD : VK_OEM_COMMA);
        } else NextSpot(vk == VK_NEXT ? +1 : -1);
        return true;
    case VK_HOME: {
        game::LotObject sim;
        int id = game::SelectedSimId();
        if (!id || !game::ReadLotObject(id, &sim) || sim.x < 0) {
            speech::Say(S(id ? Str::SimNotHere : Str::NoSimSelected));
            return true;
        }
        g.things.clear();
        g.x = (int)std::floor(sim.x);
        g.y = (int)std::floor(sim.y);
        g.level = sim.level;
        g.spotIndex = -1;
        g.roomMode = false;
        Send();
        return true;
    }
    case VK_OEM_COMMA: case VK_OEM_PERIOD:
        // The game turns the held object on the key: judge the spot again once it has.
        g.pending = true;
        g.sayFacing = true;
        g.sentAt = GetTickCount64() + 150;
        game::PlacementVerdict(&g.verdictsBefore);
        return false;
    case 'R':
        if (ctrl) return false;
        Say(true, true);
        return true;
    case VK_RETURN: {
        if (ctrl) return false;
        if (g.pending) Judge();  // Enter right after an arrow: the verdict was still the last tile's
        // Nothing in the hand: the tool's last verdict means nothing (putting it away sets "fits").
        if (!HandHolds()) {
            if (g.everHeld) {  // a door between two walls: it goes down once the hand has it again (Tick)
                g.enterAt = GetTickCount64();
                return true;
            }
            speech::Say(util::Format(S(Str::PlaceHandEmpty), g.name.c_str()));
            return true;
        }
        int verdict = game::PlacementVerdict();
        if (verdict != 1) {
            std::string reason = util::CleanForSpeech(game::PlacementReason(game::CurrentTool()));
            speech::Say(std::string(S(Str::PlaceBlocked)) + (reason.empty() ? "" : ": " + reason));
            return true;
        }
        {
            // A tester's chairs held at rotation -4 (the game's , and . leave it unwrapped) were
            // judged to fit and not put down, three chairs on two tiles, while 0, 2 and 4 went
            // down (2026-12-08 log). The game's own setters write it wrapped (0xa067d1bd,
            // 0xa0680d8b: 0, 2, 4, 6) and applies it mod 8 (slot 74): the same facing, wrapped.
            int r = game::HeldRotation(game::CurrentTool());
            if (r < 0 || r > 7) {
                game::SetHeldRotation(game::CurrentTool(), ((r % 8) + 8) % 8, false);
                Log("placing: rotation %d wrapped to %d", r, ((r % 8) + 8) % 8);
            }
            game::HeldObject h;
            game::ReadHeldObject(game::CurrentTool(), &h);
            Log("placing at %d,%d floor %d, direction %d (rotation %d, object variable %d)", g.x, g.y, g.level, Direction(),
                game::HeldRotation(game::CurrentTool()), h.facing);
        }
        game::HeldObject held;
        g.door = game::ReadHeldObject(game::CurrentTool(), &held) && held.objectType == 8;
        g.doorX = held.x >= 0 ? (int)std::floor(held.x) : g.x;
        g.doorY = held.y >= 0 ? (int)std::floor(held.y) : g.y;
        g.doorDirection = held.direction;
        g.placedId = g.door || held.objectType == 9 ? 0 : HeldId(held);
        g.placedGuid = held.guid;
        g.placedObject = held.holding ? held.object : 0;
        g.direct = false;
        g.fundsBefore = live::FundsText();
        g.mouse = game::ScenePoint();
        game::MouseClick(g.mouse.x, g.mouse.y);
        g.placing = true;
        g.placedAt = GetTickCount64();
        return true;
    }
    case VK_BACK: case VK_END:  // lists' keys: here they would drop the object or read another item
        Say(false);
        return true;
    case VK_DELETE:
        g.fundsBefore = live::FundsText();
        g.selling = true;
        g.sellAt = GetTickCount64();
        return false;  // the game sells the held object
    case VK_ESCAPE:
        Log("placing cancelled");
        Stop();
        speech::Say(S(Str::Cancelled));
        return false;  // the game's Escape drops the held object
    default:
        return false;
    }
}

void Tick() {
    if (game::g_doorCheckRequested) {
        game::g_doorCheckRequested = false;
        for (const game::WallObject& w : game::WallObjects()) {
            if (w.type != 8) continue;
            std::string blocker;
            int check = reach::CheckDoor((int)w.x, (int)w.y, w.direction, w.level, &blocker);
            Log("  door %s at %.1f,%.1f direction %d floor %d: check %d (%s)", w.name.c_str(), w.x, w.y, w.direction, w.level, check, blocker.c_str());
        }
    }
    if (game::g_reachCheckRequested) {
        game::g_reachCheckRequested = false;
        reach::Forget();
        int unreachable = 0, checked = 0;
        ULONGLONG t0 = GetTickCount64();
        for (const game::LotObject& o : game::LotObjects()) {
            if (o.person || !world::IsListed(o.id)) continue;
            checked++;
            int use = reach::CanUse(o.id);
            if (use == 2) unreachable++;
            Log("  reach %s (#%d) at %.1f,%.1f floor %d: %d, %s", world::DisplayName(o).c_str(), o.id, o.x, o.y, o.level, use,
                UsedHow(o.id).c_str());
            if (use == 2) {
                // the flood around it: '.' reached, 'o' floor nobody gets to, '#' taken or no floor
                for (int y = (int)o.y - 3; y <= (int)o.y + 3; y++) {
                    std::string row;
                    for (int x = (int)o.x - 3; x <= (int)o.x + 3; x++) {
                        int r = reach::TileReach(o.level, x, y);
                        row += (x == (int)o.x && y == (int)o.y) ? '@' : r < 0 ? '#' : r ? '.' : 'o';
                    }
                    Log("    %3d %s", y, row.c_str());
                }
            }
        }
        Log("reach: %d of %d things no Sim can reach, %llu ms", unreachable, checked, GetTickCount64() - t0);
    }
    if (!g.active) return;
    ULONGLONG now = GetTickCount64();
    if (!world::LotViewActive()) {
        Stop();
        return;
    }
    if (g.takingOut) {
        if (game::InventoryToolActive()) {
            std::string name = g.name;
            Begin(name);
        } else if (now - g.pickAt > 2000) {
            std::string name = g.name;
            Log("inventory: the hand took nothing");
            Stop();
            speech::Say(util::Format(S(Str::PlaceCannotPick), name.c_str()));
        }
        return;
    }
    if (g.pickingUp) {
        if (now - g.pickAt < 400) return;
        game::HeldObject held;
        bool holding = game::ReadHeldObject(game::CurrentTool(), &held) && held.holding && held.guid == g.pickGuid;
        // A big object can take longer to come into the hand (a fridge: "cannot be picked up",
        // then the hand held it and the next Delete went to the game, which sold it; 2026-12-12).
        if (!holding && now - g.pickAt < 1500) return;
        game::ClearObjectPick();
        g.pickingUp = false;
        Log("pick up: tool %p (%s) holding %d guid %08x after %llu ms", (void*)game::CurrentTool(), game::ClassName(game::CurrentTool()).c_str(), held.holding, held.guid, now - g.pickAt);
        if (!holding) {
            std::string name = g.name;
            bool removing = g.removing;
            Stop();
            speech::Say(util::Format(S(removing ? Str::PortalNotRemoved : Str::PlaceCannotPick), name.c_str()));
            return;
        }
        if (g.removing) {  // the game sells what the hand holds on its own Delete, and refunds it
            g.fundsBefore = live::FundsText();
            input::PostGameKey(VK_DELETE);
            g.selling = true;
            g.sellAt = now;
            return;
        }
        g.moving = true;
        g.sizePending = true;
        cues::Reset();
        speech::Say(util::Format(S(Str::PlaceMoving), g.name.c_str()));
        Send();
        return;
    }
    if (g.selling) {
        if (now - g.sellAt < 400) return;
        g.selling = false;
        game::HeldObject held;
        bool still = game::ReadHeldObject(game::CurrentTool(), &held) && held.holding;
        if (g.removing) {
            std::string name = g.name, money = MoneyPart();
            Stop();
            if (still) input::PostGameKey(VK_ESCAPE);  // put it back
            if (still) speech::Say(util::Format(S(Str::PortalNotRemoved), name.c_str()));
            else buffers::Event(util::Format(S(Str::PortalRemoved), name.c_str()) + money);
            return;
        }
        if (!still) {  // a product not bought yet is only put away: nothing was sold
            std::string money = MoneyPart();
            buffers::Event(g.moving || !money.empty() ? util::Format(S(Str::PlaceSold), g.name.c_str()) + money : std::string(S(Str::Cancelled)));
            Stop();
        } else {  // refused ("there is something on it": the game keeps that reason to itself, 0xa067b37d)
            speech::Say(util::Format(S(Str::PlaceNotSold), g.name.c_str()));
        }
        return;
    }
    if (g.placing) {
        if (now - g.placedAt < 500) return;
        // The game hands over another copy right away: placing goes on until Escape.
        game::HeldObject held;
        bool holding = game::ReadHeldObject(game::CurrentTool(), &held) && held.holding;
        Log("after placing: tool %p holding %d", (void*)game::CurrentTool(), holding ? 1 : 0);
        // A placed object leaves the hand: a buy hands over a new copy, a move or the inventory's
        // last item empties it. The same object still held went nowhere (a tester's chairs,
        // 2026-12-08: the click left them in the hand and the mod said "placed"): say so, with the
        // reason the game shows the sighted player on the click.
        if (holding && g.placedObject && held.object == g.placedObject) {
            std::string reason = game::PlacementReason(game::CurrentTool());
            Log("not placed: still holding %p (%s), clicked at %ld,%ld, in front of the 3D view there: %s", (void*)held.object,
                reason.c_str(), g.mouse.x, g.mouse.y, game::CoverAt(g.mouse).c_str());
            // Judged to fit, no reason against it and still in the hand: the click did not reach the
            // tool. Down and up go to the tool itself, as build mode's drags do (the tool's own
            // handlers place and charge). A dialog the click opens runs its loop inside this call.
            if (reason.empty() && !g.direct) {
                g.direct = true;
                Judge();
                reason = game::PlacementReason(game::CurrentTool());
                if (game::PlacementVerdict() == 1) {
                    game::Ptr tool = game::CurrentTool();
                    g.placedAt = now;
                    bool sent = game::ToolMessage(tool, 1, 4, g.mouse.x, g.mouse.y) &&
                                game::ToolMessage(tool, 1, 5, g.mouse.x, g.mouse.y);
                    Log("placing: the click sent to the tool itself, %s", sent ? "sent" : "failed");
                    return;
                }
            }
            std::string line = util::Format(S(Str::PlaceNotPlaced), g.name.c_str());
            if (!reason.empty()) line += ": " + util::CleanForSpeech(reason);
            speech::Say(line);
            g.placing = false;
            g.door = false;
            g.placedId = 0;
            g.placedObject = 0;
            Send();
            return;
        }
        g.placedObject = 0;
        std::string line = util::Format(S(Str::PlacePlaced), g.name.c_str()) + MoneyPart();
        if (g.door) {
            std::string blocker;
            int check = reach::CheckDoor(g.doorX, g.doorY, g.doorDirection, g.level, &blocker);
            Log("door at %d,%d direction %d floor %d: check %d (%s)", g.doorX, g.doorY, g.doorDirection, g.level, check, blocker.c_str());
            line += ". " + (check == 1 ? util::Format(S(Str::DoorBlocked), blocker.c_str())
                                       : std::string(S(check == 2 ? Str::DoorNoWay : Str::DoorUsable)));
            g.door = false;
        } else if (g.placedId) {
            // How it can be used, as the door check says for doors: in the Sims 1 mod a tester could
            // not tell whether his Sim would reach what he had placed.
            reach::Forget();
            // The facing it was put down with, read from the object: the game may turn it as it
            // goes down (read live 2026-11-10: a sofa held facing east beside a window was put
            // down facing north).
            game::LotObject placed;
            if (game::ReadLotObject(g.placedId, &placed)) line += ", " + Facing(placed.direction);
            std::string with = UsedHow(g.placedId);
            int use = reach::CanUse(g.placedId);
            Log("placed object %d: reach %d, %s", g.placedId, use, with.c_str());
            if (!with.empty()) line += ". " + with;
            else if (use == 2) line += ". " + std::string(S(Str::NobodyReaches));
            else if (use == 1) line += ". " + std::string(S(Str::SimsCanUse));
            g.placedId = 0;
        }
        // From the inventory the game hands over the next item, not another copy (read live
        // 2026-12-07: the computer put down, the hand held the MP3 player): say what it holds now.
        if (holding && held.guid && g.placedGuid && held.guid != g.placedGuid) {
            std::string next = game::CatalogName(held.guid);
            if (!next.empty() && next[0] != '*') {
                g.name = util::CleanForSpeech(next);
                line += ". " + util::Format(S(Str::PlaceBegin), g.name.c_str());
            }
        }
        // The next copy stands on the one just put down: "does not fit, runs into" it would be
        // the next thing heard. That another one is in hand is what matters.
        if (holding && !g.moving && held.guid == g.placedGuid) {
            line += ". " + std::string(S(Str::AnotherInHand));
            g.quiet = true;
        }
        buffers::Event(line);
        g.placing = false;
        g.scanned = false;  // that spot is taken now
        g.things.clear();   // and the things beside it changed
        if (!holding) Stop();
        else Send();
        return;
    }
    // The hand went empty: F2, F1, F3 and the other tools' keys put the object away, and the mod
    // went on saying "fits" and "placed" (a tester, 2026-12-25). A door that snaps to a wall lets go
    // for under a second.
    if (HandHolds()) {
        g.emptySince = 0;
        g.everHeld = true;
        if (g.enterAt) {
            g.enterAt = 0;
            OnKey(VK_RETURN, false, false);
            return;
        }
    } else if (!g.emptySince) {
        g.emptySince = now;
    } else if (now - g.emptySince > (g.everHeld ? 1300u : 2500u)) {
        std::string line = util::Format(S(g.everHeld ? Str::PlaceHandEmpty : Str::PlaceCannotPick), g.name.c_str());
        Log("placing ends: nothing in the hand, tool %s", game::ClassName(game::CurrentTool()).c_str());
        Stop();
        speech::Say(line);
        return;
    }
    if (g.pending && now > g.sentAt) {
        uint32_t n = 0;
        game::PlacementVerdict(&n);
        // A door or window turned and snapped to a wall leaves the hand empty for a moment (read
        // live 2026-12-12: "held object 0" right after the verdict, held again a second later): the
        // line waits for it, or it reads as furniture with nothing named.
        game::HeldObject h;
        if (game::ReadHeldObject(game::CurrentTool(), &h) && !h.holding) return;  // (or for good: the end is said above)
        if (n != g.verdictsBefore || now - g.sentAt > (g.sayFacing ? kTurnWait : kVerdictWait)) {
            g.pending = false;
            // No verdict from the mouse's move: the last one is another tile's (a tester heard "fits"
            // facing east against an east wall, a verdict left by the search for the nearest fit).
            if (n == g.verdictsBefore) Judge();
            if (g.quiet) {
                g.quiet = g.sayFacing = false;
                return;
            }
            speech::Reply reply(g.answer);
            g.answer = false;
            Say(g.sayFacing);
            g.sayFacing = false;
        }
    }
}

}  // namespace nav::placement
