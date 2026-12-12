#include "reach.h"

#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>

#include "../game/lotgrid.h"
#include "../game/objects.h"
#include "../util/log.h"
#include "world.h"

namespace nav::reach {
namespace {

const int kStepX[] = {-1, 0, 1, 0}, kStepY[] = {0, 1, 0, -1};  // direction / 2: 0 -x, 2 +y, 4 +x, 6 -y

// One floor of the lot as a Sim walks it.
struct Floor {
    int w = 0, h = 0, level = 0;
    std::vector<int> blocked;                 // the whole object in the way, by its id (0 free)
    std::vector<char> stairs;                 // stairs on this floor or coming up from below
    std::set<std::pair<int, int>> doorways;   // a door's two sides, by their cells, the lower first
    std::vector<char> reached;                // the flood from the entrance

    bool Inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    int At(int x, int y) const { return x * h + y; }
    bool Standable(int x, int y) const {
        return Inside(x, y) && !blocked[At(x, y)] && (level == 0 || game::FloorPatternAt(level, x, y) != 0);
    }
    // A wall, fence or railing between two neighbouring tiles that is not a door's opening.
    bool WallBetween(int x0, int y0, int x1, int y1) const {
        return game::WallBetween(level, x0, y0, x1, y1) && !doorways.count(std::minmax(At(x0, y0), At(x1, y1)));
    }
    // The lot's entrance: its edge on the ground, beside the stairs upstairs.
    bool IsEntrance(int x, int y) const {
        if (level == 0) return x == 0 || y == 0 || x == w - 1 || y == h - 1;
        for (int ax = x - 1; ax <= x + 1; ax++)
            for (int ay = y - 1; ay <= y + 1; ay++)
                if (Inside(ax, ay) && stairs[At(ax, ay)]) return true;
        return false;
    }
};

Floor Read(int level, const std::vector<game::PlacedPart>& parts) {
    Floor f;
    f.level = level;
    f.w = f.h = 80;
    game::LotSize(&f.w, &f.h);
    if (f.w < 1 || f.h < 1 || f.w > 256 || f.h > 256) f.w = f.h = 0;
    f.blocked.assign(f.w * f.h, 0);
    f.stairs.assign(f.w * f.h, 0);
    // A door's parts stand on both sides of its wall: a doorway joins two tiles of the same door
    // along its facing. Only those: the far part of a door facing west stepped on through the
    // next wall out (a door inside a walled-in box was said to be reachable, 2026-12-13).
    std::set<std::pair<int, int>> doorCells;  // (door, cell)
    for (const game::PlacedPart& p : parts)
        if (p.type == 8 && p.level == level && f.Inside(p.tileX, p.tileY))
            doorCells.insert({p.lead ? p.lead : p.id, f.At(p.tileX, p.tileY)});
    // What a Sim carries stands on the Sim's tile and goes with it: the head slots holder, the
    // plumb bob on it, the greeting emitter, a fork. A visitor's helper walled the fridge's front
    // off (2026-12-13); they are the Sim's (their container, or its container, is a person).
    std::set<int> people;
    std::set<std::pair<int, int>> simCells;  // (level, cell)
    for (const game::PlacedPart& p : parts)
        if (p.person && f.Inside(p.tileX, p.tileY)) {
            people.insert(p.id);
            simCells.insert({p.level, f.At(p.tileX, p.tileY)});
        }
    auto carried = [&](int id) {
        for (int i = 0; i < 4 && id; i++) {
            id = game::ContainerOf(id);
            if (people.count(id)) return true;
        }
        return false;
    };
    for (const game::PlacedPart& p : parts) {
        if (!f.Inside(p.tileX, p.tileY)) continue;
        if (p.stairs && (p.level == level || p.level == level - 1)) f.stairs[f.At(p.tileX, p.tileY)] = 1;
        if (p.level != level || p.person) continue;
        if (simCells.count({p.level, f.At(p.tileX, p.tileY)}) && carried(p.id)) continue;
        if (p.type == 8) {
            int door = p.lead ? p.lead : p.id, pd = (p.direction / 2) & 3;
            for (int sign : {1, -1}) {
                int bx = p.tileX - sign * kStepX[pd], by = p.tileY - sign * kStepY[pd];
                if (f.Inside(bx, by) && doorCells.count({door, f.At(bx, by)}))
                    f.doorways.insert(std::minmax(f.At(p.tileX, p.tileY), f.At(bx, by)));
            }
        }
        if (!p.walkThrough && !p.stairs) f.blocked[f.At(p.tileX, p.tileY)] = p.lead ? p.lead : p.id;
    }
    return f;
}

// Every tile a Sim can get to from the entrance.
void Flood(Floor& f) {
    f.reached.assign(f.w * f.h, 0);
    std::vector<std::pair<int, int>> queue;
    for (int x = 0; x < f.w; x++)
        for (int y = 0; y < f.h; y++)
            if (f.IsEntrance(x, y) && f.Standable(x, y)) {
                f.reached[f.At(x, y)] = 1;
                queue.push_back({x, y});
            }
    for (size_t i = 0; i < queue.size(); i++) {
        int tx = queue[i].first, ty = queue[i].second;
        for (int k = 0; k < 4; k++) {
            int nx = tx + kStepX[k], ny = ty + kStepY[k];
            if (!f.Inside(nx, ny) || f.reached[f.At(nx, ny)] || !f.Standable(nx, ny)) continue;
            if (f.WallBetween(tx, ty, nx, ny)) continue;
            f.reached[f.At(nx, ny)] = 1;
            queue.push_back({nx, ny});
        }
    }
}

// The floors read and flooded, kept a few seconds (the lists describe every thing of the lot).
struct Cache {
    ULONGLONG at = 0;
    game::Ptr world = 0;
    std::map<int, Floor> floors;
    std::vector<game::PlacedPart> parts;
    std::map<int, int> answers;  // object id -> CanUse's answer
} g_cache;
constexpr ULONGLONG kCacheMs = 3000;

Floor& FloorOf(int level) {
    ULONGLONG now = GetTickCount64();
    if (!g_cache.at || now - g_cache.at > kCacheMs || g_cache.world != game::WorldDB()) {
        g_cache.floors.clear();
        g_cache.answers.clear();
        g_cache.parts = game::PlacedParts();
        g_cache.world = game::WorldDB();
        g_cache.at = now;
    }
    auto it = g_cache.floors.find(level);
    if (it != g_cache.floors.end()) return it->second;
    ULONGLONG t0 = GetTickCount64();
    Floor f = Read(level, g_cache.parts);
    Flood(f);
    LogVerbose("reach: floor %d, %dx%d, flooded in %llu ms", level, f.w, f.h, GetTickCount64() - t0);
    return g_cache.floors.emplace(level, std::move(f)).first->second;
}

// A tile beside the object's body (four ways or across a corner) that a wall cuts off from every
// body tile it touches: a Sim there cannot reach it (a palm walled in on its tile, 2026-12-13).
bool CutOff(const Floor& f, const std::vector<std::pair<int, int>>& body, int x, int y) {
    bool touches = false;
    for (const auto& t : body) {
        int dx = x - t.first, dy = y - t.second;
        if (std::abs(dx) > 1 || std::abs(dy) > 1 || (dx == 0 && dy == 0)) continue;
        touches = true;
        if (dx == 0 || dy == 0) {
            if (!f.WallBetween(t.first, t.second, x, y)) return false;
        } else if ((!f.WallBetween(t.first, t.second, x, t.second) && !f.WallBetween(x, t.second, x, y)) ||
                   (!f.WallBetween(t.first, t.second, t.first, y) && !f.WallBetween(t.first, y, x, y))) {
            return false;  // across the corner, round one side or the other
        }
    }
    return touches;
}

// The tiles a Sim would use an object from: its routing slots (a computer: its desk's), else each
// tile beside it, not through a wall. `walledIn`: every such tile was behind a wall.
std::vector<std::pair<int, int>> UseTiles(const Floor& f, int objectId, const std::vector<std::pair<int, int>>& body,
                                          bool* walledIn) {
    std::vector<std::pair<int, int>> out;
    bool cut = false;
    int container = game::ContainerOf(objectId);
    std::vector<game::UseSpot> spots = game::UseSpots(objectId);
    if (spots.empty() && container) spots = game::UseSpots(container);
    for (const game::UseSpot& u : spots) {
        if (!f.Inside(u.tileX, u.tileY) || std::find(out.begin(), out.end(), std::make_pair(u.tileX, u.tileY)) != out.end())
            continue;
        if (!container && CutOff(f, body, u.tileX, u.tileY)) {  // a slot behind a wall (a container's are its own)
            cut = true;
            continue;
        }
        out.push_back({u.tileX, u.tileY});
    }
    if (!out.empty() || (cut && spots.size())) {
        *walledIn = out.empty();
        return out;
    }
    for (const auto& t : body)
        for (int k = 0; k < 4; k++) {
            std::pair<int, int> n = {t.first + kStepX[k], t.second + kStepY[k]};
            if (!f.Inside(n.first, n.second) || std::find(body.begin(), body.end(), n) != body.end()) continue;
            if (std::find(out.begin(), out.end(), n) != out.end()) continue;
            if (f.Inside(t.first, t.second) && f.WallBetween(t.first, t.second, n.first, n.second)) {
                cut = true;
                continue;
            }
            out.push_back(n);
        }
    *walledIn = out.empty() && cut;
    return out;
}

int CanUseOn(Floor& f, int objectId) {
    game::LotObject o;
    if (!game::ReadLotObject(objectId, &o) || o.person || o.x < 0 || o.type == 8 || o.type == 9 || f.w == 0) return 0;
    std::vector<std::pair<int, int>> body = game::ObjectTiles(objectId, g_cache.parts);
    if (body.empty()) body.push_back({(int)o.x, (int)o.y});
    bool open = false, walledIn = false;
    std::vector<std::pair<int, int>> use = UseTiles(f, objectId, body, &walledIn);
    if (walledIn) return 2;  // walls all round it: nobody gets to it
    for (const auto& u : use) {
        if (f.reached[f.At(u.first, u.second)]) return 1;
        // A tile beside it taken by furniture is how it is used (a chair at a desk): only open
        // floor nobody can get to makes it unusable.
        open |= f.Standable(u.first, u.second);
    }
    return open ? 2 : 0;
}

}  // namespace

int TileReach(int level, int x, int y) {
    Floor& f = FloorOf(level);
    if (!f.Standable(x, y)) return -1;
    return f.reached[f.At(x, y)] ? 1 : 0;
}

int CanUse(int objectId) {
    game::LotObject o;
    if (!game::ReadLotObject(objectId, &o)) return 0;
    return CanUseOn(FloorOf(o.level), objectId);
}

bool Unreachable(int objectId) {
    game::LotObject o;
    if (!game::ReadLotObject(objectId, &o) || o.person) return false;
    Floor& f = FloorOf(o.level);  // refreshes the cache when it is old
    auto known = g_cache.answers.find(objectId);
    if (known != g_cache.answers.end()) return known->second == 2;
    int answer = CanUseOn(f, objectId);
    g_cache.answers[objectId] = answer;
    return answer == 2;
}

void Forget() { g_cache.at = 0; }

int CheckDoor(int x, int y, int direction, int level, std::string* blocker) {
    Forget();
    Floor& f = FloorOf(level);
    if (f.w == 0) return 0;
    int d = (direction / 2) & 3;
    int bx = x - kStepX[d], by = y - kStepY[d];
    for (auto side : {std::make_pair(x, y), std::make_pair(bx, by)}) {
        if (!f.Inside(side.first, side.second) || f.Standable(side.first, side.second)) continue;
        int id = f.blocked[f.At(side.first, side.second)];
        game::LotObject o;
        if (blocker) *blocker = id && game::ReadLotObject(id, &o) ? world::DisplayName(o) : "";
        return id ? 1 : 2;  // no floor on that side: no way through it either
    }
    // From the door outward: the flood from the entrance reaches its front.
    return f.Inside(x, y) && f.reached[f.At(x, y)] ? 0 : 2;
}

}  // namespace nav::reach
