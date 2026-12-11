// The neighborhood view: its lots and the lot info dialog (what a click on a house opens).
#pragma once

#include <string>
#include <vector>

#include "memory.h"

namespace game {

enum class LotType { Residential = 0, Community = 1, ApartmentBuilding = 8, ApartmentUnit = 9 };

struct LotEntry {
    int id = 0;
    int type = 0;           // LotType values; others exist (dorms, vacation lots...)
    std::string name;       // UTF-8
    int x = 0, y = 0;       // on the neighborhood grid
    int width = 0, depth = 0;
    uint32_t flags = 0;
};

struct FamilyEntry {
    int id = 0;
    int lot = 0;            // 0: not moved in
    std::string name, description;
    int funds = 0;
    int members = 0;
};

// The current neighborhood's lots, by id.
std::vector<LotEntry> Lots();
// Every family the game knows in this neighborhood, townies included.
std::vector<FamilyEntry> Families();

// The dialog's window proc (cTSWinProcLotInfoDialog), found through its window (id 0xcdc02de3).
Ptr LotInfoProc();
// Shows the lot info dialog for a lot, as a click on the house does (Show, interface slot 4).
bool ShowLotInfo(int lotId, int arg2, int mode);

// With a family chosen in the family bin (the move-in tool), a click on a lot as the mouse makes
// it: the game then asks what it asks (buy the lot, move in). False when no family is chosen.
bool ClickLotWithTool(int lotId);
// The lot panel's "Déménager la famille" button arms cTSUserToolEvictFamily.
bool EvictToolArmed();
// With that tool armed: clicks `lotId` for exactly this household (an apartment building holds
// several). The game asks its own question; the player answers it. False when not armed.
bool EvictFamily(int lotId, int familyId);
// Opens the lot panel for this household, chooses its unit in the apartment panel and presses
// "Enter Lot". False, with the panel left open for the player, when the unit is not found once.
bool EnterLotAs(int lotId, int familyId, const std::string& familyName);
void InitNeighborhoodHooks();  // from InitHooks

}  // namespace game
