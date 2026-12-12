#include "house.h"

#include <windows.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../game/addresses.h"
#include "../game/buy.h"
#include "../game/lotgrid.h"
#include "../game/objects.h"
#include "../speech/speech.h"
#include "../util/log.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "buffers.h"
#include "reach.h"
#include "world.h"

namespace nav::house {
namespace {

std::string Join(const std::vector<std::string>& items) {
    std::string out;
    for (const std::string& s : items) out += (out.empty() ? "" : ", ") + s;
    return out;
}

bool Has(const std::string& name, const char* word) { return name.find(word) != std::string::npos; }

// The floor a level is said as: level 0 (the terrain) and 1 (a foundation's floor) are both the
// first floor, as in the lists and on the map.
int ShownFloor(int level) { return std::max(level, 1); }

// What a household needs, from the objects' buy catalog place (OBJD function and its sub-sort,
// field 94, read live on the Contreras lot 2026-12-12: plumbing 1 toilet, 2 shower or bath, 4 sink,
// 8 hot tub; appliances 1 cooking, 2 fridge, 4 small; comfort 8 beds) and, where the sub-sort
// mixes kinds (electronics 8 holds the phone and the burglar alarm), the internal English names
// ("Phone - Base - Wall", "Alarm - Smoke").
struct Essentials {
    bool toilet = false, wash = false, fridge = false, stove = false, phone = false, smokeAlarm = false;
    int bedPlaces = 0;
};

Essentials FindEssentials(const std::vector<game::LotObject>& objects) {
    Essentials e;
    for (const game::LotObject& o : objects) {
        if (o.person) continue;
        const std::string& n = o.name;
        int sort = (o.functionFlags & (0x10 | 0x4 | 0x1)) ? game::ObjdField(o.id, game::addr::objd::kFieldFunctionSubsort) : -1;
        if (o.functionFlags & 0x10) {  // plumbing
            if (sort == 1 || Has(n, "Toilet")) e.toilet = true;
            if (sort == 2 || Has(n, "Shower") || (Has(n, "Tub") && !Has(n, "Hot Tub"))) e.wash = true;
        }
        if (o.functionFlags & 0x4) {  // appliances
            if (sort == 2 || Has(n, "Fridge")) e.fridge = true;
            if (sort == 1 || Has(n, "Stove")) e.stove = true;
        }
        if (Has(n, "Phone") && !Has(n, "Handset") && !Has(n, "Cell")) e.phone = true;
        if (Has(n, "Smoke")) e.smokeAlarm = true;
        if ((o.functionFlags & 0x1) && (sort == 8 || n.rfind("Bed", 0) == 0) && !Has(n, "Bedside") && !Has(n, "Crib"))
            e.bedPlaces += Has(n, "Double") ? 2 : 1;
    }
    return e;
}

// The family's Sims who need a bed: people (not pets) from childhood on (babies and toddlers sleep
// in cribs; person data 58 is the age, 3 and up a child, STRUCTS.md "People").
int SimsNeedingBeds() {
    int n = 0;
    for (int id : game::FamilySimIds()) {
        int species = 0, age = 0;
        game::PersonDatum(id, game::addr::person::kDataSpecies, &species);
        if (species != 0) continue;
        if (game::PersonDatum(id, game::addr::person::kDataAge, &age) && age < 3) continue;
        n++;
    }
    return n;
}

struct Room {
    int level = 0, room = 0, tiles = 0, x = 0, y = 0;
    int standable = 0, reached = 0;
    bool covered = true;     // every tile under a floor of the level above
    std::vector<int> cells;  // x * h + y
};

std::string Label(const Room& r) {
    std::string name = world::RoomNameAt(r.x + 0.5f, r.y + 0.5f, r.level);
    // inside a floor's list the floor is said once, not after every room
    std::string floor = ", " + util::Format(S(Str::FloorNumber), ShownFloor(r.level));
    if (name.size() > floor.size() && name.compare(name.size() - floor.size(), floor.size(), floor) == 0)
        name.erase(name.size() - floor.size());
    return name.empty() ? util::Format(S(Str::HouseRoomItem), "?", r.tiles) : util::Format(S(Str::HouseRoomItem), name.c_str(), r.tiles);
}

}  // namespace

void SayOverview() {
    if (!world::LotViewActive()) {
        speech::Say(S(Str::NotOnLot));
        return;
    }
    ULONGLONG t0 = GetTickCount64();
    int w = 0, h = 0;
    if (!game::LotSize(&w, &h) || w < 1 || h < 1 || w > 256 || h > 256) {
        speech::Say(S(Str::NotOnLot));
        return;
    }
    // Objects off the lot (x < 0) are left out, as the lists leave them: a sold fridge stays in
    // the game's objects for its undo, and the overview found no fridge missing (2026-12-12).
    std::vector<game::LotObject> objects = game::LotObjects();
    objects.erase(std::remove_if(objects.begin(), objects.end(),
                                 [](const game::LotObject& o) { return o.x < 0 || o.y < 0; }),
                  objects.end());

    // The indoor rooms, by the floor they are said on: a room (RoomAt) in a light room of its own
    // (light room 0 is the open air: the yards a fence closes off read 0, read live 2026-12-12);
    // RoomAt numbers the rooms of each level apart;
    // upstairs, tiles with no floor (the opening over a staircase) are nowhere to stand.
    std::map<int, std::map<std::pair<int, int>, Room>> floors;  // shown floor -> (level, room)
    std::set<int> indoorGround;  // x * h + y of the first floor's indoor tiles
    for (int level = 0; level <= 5; level++) {
        bool any = false;
        for (int x = 0; x < w; x++)
            for (int y = 0; y < h; y++) {
                if (level > 0 && game::FloorPatternAt(level, x, y) == 0) continue;
                any = true;
                int room = game::RoomAt(x + 0.5f, y + 0.5f, level);
                if (room <= 0 || game::RoomOfType(x + 0.5f, y + 0.5f, level, 0) == 0) continue;
                Room& r = floors[ShownFloor(level)][{level, room}];
                if (!r.tiles) {
                    r.level = level;
                    r.room = room;
                    r.x = x;
                    r.y = y;
                }
                r.tiles++;
                r.cells.push_back(x * h + y);
                if (level > 0 || game::FloorPatternAt(1, x, y) == 0) r.covered = false;
                int reach = reach::TileReach(level, x, y);
                if (reach >= 0) r.standable++;
                if (reach == 1) r.reached++;
            }
        if (!any && level > 1) break;
    }
    // The ground under a foundation is walled in by it: a room for the game (a 222-tile "living
    // room" nobody could enter, then the 12 under the porch, paved: 2026-12-12). A room of the
    // ground all under an upper floor, with no door and nothing in it, is that.
    std::vector<game::PlacedPart> parts = game::PlacedParts();
    for (auto& [shown, rooms] : floors)
        for (auto it = rooms.begin(); it != rooms.end();) {
            const Room& r = it->second;
            bool keep = !r.covered || r.level != 0;
            for (const game::LotObject& o : objects)
                if (!keep && !o.person && o.level == 0 && o.room == r.room) keep = true;
            for (const game::PlacedPart& p : parts)
                if (!keep && p.type == 8 && p.level == 0 && game::RoomAt(p.tileX + 0.5f, p.tileY + 0.5f, 0) == r.room) keep = true;
            if (keep) ++it;
            else {
                LogVerbose("house: level 0 room %d (%d tiles from %d,%d) is under a foundation", r.room, r.tiles, r.x, r.y);
                it = rooms.erase(it);
            }
        }
    for (auto it = floors.begin(); it != floors.end();) it = it->second.empty() ? floors.erase(it) : std::next(it);
    for (const auto& [floor, rooms] : floors)
        for (const auto& [key, r] : rooms)
            if (r.level <= 1) indoorGround.insert(r.cells.begin(), r.cells.end());
    int outside = w * h - (int)indoorGround.size();
    int indoor = 0, roomCount = 0;
    for (const auto& [floor, rooms] : floors)
        for (const auto& [key, r] : rooms) indoor += r.tiles, roomCount++;

    std::vector<std::string> lines;
    if (!roomCount) {
        lines.push_back(util::Format(S(Str::HouseNone), w * h));
    } else {
        if (floors.size() > 1)
            lines.push_back(util::Format(S(Str::HouseSummary), (int)floors.size(), roomCount, indoor, outside));
        else if (roomCount > 1)
            lines.push_back(util::Format(S(Str::HouseSummaryOneFloor), roomCount, indoor, outside));
        else
            lines.push_back(util::Format(S(Str::HouseSummaryOneRoom), indoor, outside));
        for (const auto& [floor, rooms] : floors) {
            std::vector<std::pair<int, std::string>> items;  // biggest first
            for (const auto& [key, r] : rooms) items.push_back({-r.tiles, Label(r)});
            std::stable_sort(items.begin(), items.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            std::vector<std::string> names;
            for (const auto& i : items) names.push_back(i.second);
            lines.push_back(util::Format(S(Str::HouseFloorRooms), floor, Join(names).c_str()));
        }
    }
    int spoken = (int)lines.size();

    // What is missing.
    std::vector<std::string> problems;
    Essentials e = FindEssentials(objects);
    std::vector<std::string> missing;
    if (!e.toilet) missing.push_back(S(Str::NeedToilet));
    if (!e.wash) missing.push_back(S(Str::NeedWash));
    if (!e.fridge) missing.push_back(S(Str::NeedFridge));
    if (!e.stove) missing.push_back(S(Str::NeedStove));
    if (!e.phone) missing.push_back(S(Str::NeedPhone));
    if (!e.smokeAlarm) missing.push_back(S(Str::NeedSmokeAlarm));
    if (!missing.empty()) problems.push_back(util::Format(S(Str::HouseMissing), Join(missing).c_str()));
    int sims = SimsNeedingBeds();
    if (sims > 0 && e.bedPlaces < sims) problems.push_back(util::Format(S(Str::HouseBeds), e.bedPlaces, sims));

    // Windows (their parts stand on both sides of their wall) and lamps, by the room they light.
    std::set<std::pair<int, int>> lit;  // (level, room)
    for (const game::PlacedPart& p : parts) {
        if (p.type != 9) continue;
        static const int kDx[] = {-1, 0, 1, 0}, kDy[] = {0, 1, 0, -1};
        int d = (p.direction / 2) & 3;
        for (int side = 0; side < 2; side++) {
            int x = p.tileX - side * kDx[d], y = p.tileY - side * kDy[d];
            lit.insert({p.level, game::RoomAt(x + 0.5f, y + 0.5f, p.level)});
        }
    }
    for (const game::LotObject& o : objects)
        if (!o.person && (o.functionFlags & 0x80) && o.room > 0) lit.insert({o.level, o.room});

    std::vector<std::string> closed, dark;
    for (const auto& [floor, rooms] : floors)
        for (const auto& [key, r] : rooms) {
            std::string name = Label(r);
            if (floors.size() > 1) name += ", " + util::Format(S(Str::FloorNumber), floor);
            if (r.standable > 0 && r.reached == 0) closed.push_back(name);
            if (!lit.count(key)) dark.push_back(name);
        }
    for (const auto& [floor, rooms] : floors)
        for (const auto& [key, r] : rooms)
            LogVerbose("house: level %d room %d, %d tiles from %d,%d, %d to stand on, %d reached%s", r.level, r.room, r.tiles,
                       r.x, r.y, r.standable, r.reached, lit.count(key) ? ", lit" : "");
    if (!closed.empty()) problems.push_back(util::Format(S(Str::HouseClosedRooms), Join(closed).c_str()));
    std::vector<std::string> unreachable;
    for (const game::LotObject& o : objects) {
        if (o.person || o.x < 0 || !world::IsListed(o.id) || !reach::Unreachable(o.id)) continue;
        std::string name = world::DisplayName(o);
        if (std::find(unreachable.begin(), unreachable.end(), name) == unreachable.end()) unreachable.push_back(name);
    }
    if (!unreachable.empty()) problems.push_back(util::Format(S(Str::HouseUnreachable), Join(unreachable).c_str()));
    if (!dark.empty()) problems.push_back(util::Format(S(Str::HouseDark), Join(dark).c_str()));

    lines.insert(lines.end(), problems.begin(), problems.end());
    if (problems.empty()) lines.push_back(S(Str::HouseAllGood));
    buffers::SetDetails(lines);
    std::string say;
    for (int i = 0; i < spoken && i < (int)lines.size(); i++) say += (say.empty() ? "" : ". ") + lines[i];
    say += ". " + (problems.empty()          ? std::string(S(Str::HouseAllGood))
                   : problems.size() == 1 ? std::string(S(Str::HouseToCheckOne))
                                          : util::Format(S(Str::HouseToCheck), (int)problems.size()));
    speech::Say(say);
    Log("house overview: %d floors, %d rooms, %d indoor, %d outdoor tiles, %d problems, %llu ms", (int)floors.size(),
        roomCount, indoor, outside, (int)problems.size(), GetTickCount64() - t0);
}

}  // namespace nav::house
