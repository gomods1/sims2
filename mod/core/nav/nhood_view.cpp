#include "nhood_view.h"

#include <algorithm>
#include <map>

#include "../game/gz.h"
#include "../game/neighborhood.h"
#include "../game/rtti.h"
#include "../speech/speech.h"
#include "../util/strings.h"
#include "../util/text.h"
#include "buffers.h"

namespace nav::neighborhood {
namespace {

using game::FamilyEntry;
using game::LotEntry;
using game::LotType;

bool IsLotType(const LotEntry& l, LotType t) { return l.type == (int)t; }

// The families living on a lot: on it, or in an apartment unit of the building.
std::vector<FamilyEntry> Residents(const LotEntry& lot, const std::vector<LotEntry>& lots,
                                   const std::vector<FamilyEntry>& families) {
    std::vector<FamilyEntry> out;
    for (const FamilyEntry& f : families) {
        if (!f.lot) continue;
        if (f.lot == lot.id) out.push_back(f);
        else if (IsLotType(lot, LotType::ApartmentBuilding))
            for (const LotEntry& unit : lots)
                if (unit.id == f.lot && IsLotType(unit, LotType::ApartmentUnit) && unit.x == lot.x && unit.y == lot.y)
                    out.push_back(f);
    }
    return out;
}

std::string FamilyNames(const std::vector<FamilyEntry>& fams) {
    std::string out;
    for (const FamilyEntry& f : fams) {
        if (!out.empty()) out += ", ";
        out += util::Format(S(Str::LotFamily), f.name.c_str());
    }
    return out;
}

std::string Status(const LotEntry& lot, const std::vector<FamilyEntry>& residents) {
    if (IsLotType(lot, LotType::ApartmentBuilding))
        return residents.empty() ? S(Str::LotApartmentsEmpty)
                                 : util::Format(S(Str::LotApartmentsWith), FamilyNames(residents).c_str());
    if (IsLotType(lot, LotType::Community)) return S(Str::LotCommunity);
    if (!residents.empty()) return FamilyNames(residents);
    return S(Str::LotForSale);
}

// The building whose families are listed (Enter on it), 0 when the lots are.
int g_openLot = 0;

std::vector<FamilyEntry> LotResidents(int lotId, const std::vector<LotEntry>& lots,
                                      const std::vector<FamilyEntry>& families) {
    for (const LotEntry& lot : lots)
        if (lot.id == lotId) return Residents(lot, lots, families);
    return {};
}

std::vector<FamilyEntry> LotResidents(int lotId) { return LotResidents(lotId, game::Lots(), game::Families()); }

bool HasProcShown(Ptr w, const char* procClass, int depth) {
    if (!w || depth > 12 || !game::Visible(w)) return false;
    if (game::IsKindOf(game::Rd<Ptr>(w + 0x12c), procClass)) return true;
    for (Ptr c : game::Children(w))
        if (HasProcShown(c, procClass, depth + 1)) return true;
    return false;
}

}  // namespace

bool ViewActive() { return HasProcShown(game::MainWindow(), "cTSWinProcNeighborhoodUCP", 0); }

Group LotsGroup() {
    Group g;
    g.key = kLotsGroup;
    g.name = S(Str::GroupLots);
    std::vector<LotEntry> lots = game::Lots();
    std::vector<FamilyEntry> families = game::Families();
    // A building's families, one level down (Enter on it; Backspace back, as a kind's things).
    if (g_openLot) {
        std::vector<FamilyEntry> residents = LotResidents(g_openLot, lots, families);
        if (residents.size() > 1) {
            for (const LotEntry& lot : lots)
                if (lot.id == g_openLot) g.name = lot.name;
            for (const FamilyEntry& f : residents) {
                Item it;
                it.role = Role::LotFamily;
                it.number = f.id;
                it.family = f.id;
                it.value = f.name;
                it.label = util::Format(S(Str::FamilySummary), f.name.c_str(), f.members, util::Money(f.funds).c_str());
                g.items.push_back(it);
            }
            return g;
        }
        g_openLot = 0;  // one family left (the other moved out): the lots again
    }
    struct Row {
        Item item;
        bool home;
        std::string sortKey;
    };
    std::vector<Row> rows;
    for (const LotEntry& lot : lots) {
        if (IsLotType(lot, LotType::ApartmentUnit) || lot.name.empty()) continue;
        std::vector<FamilyEntry> residents = Residents(lot, lots, families);
        Row r;
        r.item.role = Role::Lot;
        r.item.number = lot.id;
        r.item.family = residents.empty() ? 0 : residents[0].id;
        r.item.label = lot.name + ", " + Status(lot, residents);
        // Its size (in tens of tiles: the Contreras' 4 x 3 lot is 40 by 30 tiles), for a player
        // choosing a lot to buy (a tester heard nothing of it).
        if (lot.width > 0 && lot.depth > 0)
            r.item.label += ", " + util::Format(S(Str::LotSize), lot.width * 10, lot.depth * 10);
        r.home = !residents.empty();
        r.sortKey = r.home ? residents[0].name : lot.name;
        rows.push_back(r);
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (a.home != b.home) return a.home;
        return a.sortKey < b.sortKey;
    });
    for (const Row& r : rows) g.items.push_back(r.item);
    return g;
}

std::vector<std::string> LotDetails(const Item& it) {
    std::vector<std::string> lines;
    std::vector<LotEntry> lots = game::Lots();
    std::vector<FamilyEntry> families = game::Families();
    for (const LotEntry& lot : lots) {
        if (lot.id != it.number) continue;
        lines.push_back(it.label);
        for (const FamilyEntry& f : Residents(lot, lots, families)) {
            lines.push_back(util::Format(S(Str::FamilySummary), f.name.c_str(), f.members, util::Money(f.funds).c_str()));
            for (const std::string& s : buffers::Sentences(f.description)) lines.push_back(s);
        }
    }
    return lines;
}

bool OpenLot(const Item& it) {
    // A family chosen in the family bin: the lot is clicked with the game's move-in tool, which
    // asks whether to move the family there (and at what cost).
    if (game::ClickLotWithTool(it.number)) return false;
    std::vector<FamilyEntry> residents = LotResidents(it.number);
    // Several families in one building: the player chooses one (to play it, or to move it out).
    if (residents.size() > 1) {
        g_openLot = it.number;
        return true;
    }
    // "Déménager la famille" armed on a house: its only family.
    if (game::EvictToolArmed() && residents.size() == 1) {
        game::EvictFamily(it.number, residents[0].id);
        return false;
    }
    game::ShowLotInfo(it.number, it.family, 0);
    return false;
}

void OpenFamily(const Item& it) {
    int lot = g_openLot;
    if (!lot) return;
    if (game::EvictToolArmed()) {
        game::EvictFamily(lot, it.family);
        return;
    }
    // Entering the lot leaves the neighborhood; if the unit is not found the panel stays open
    // and the player chooses there.
    g_openLot = 0;
    if (!game::EnterLotAs(lot, it.family, it.value)) speech::Say(util::Format(S(Str::ChooseFamilyInPanel), it.value.c_str()));
}

int CloseLot() {
    int was = g_openLot;
    g_openLot = 0;
    return was;
}

}  // namespace nav::neighborhood
