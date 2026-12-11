// The neighborhood view: its lots as a list (the houses are 3D, not windows). Enter on a lot
// opens the game's own lot info panel, as a click on the house does.
#pragma once

#include <vector>

#include "model.h"

namespace nav::neighborhood {

bool ViewActive();              // the neighborhood's control panel is on screen
Group LotsGroup();              // kLotsGroup: every lot, homes of families first
std::vector<std::string> LotDetails(const Item& it);
// Enter on a lot: the move-in tool's click, else a building's families listed (true: the lots
// group now lists them), else with "Déménager la famille" armed its family moved out, else the
// lot info panel.
bool OpenLot(const Item& it);
// Enter on one of a building's families: moves it out with "Déménager la famille" armed, else
// plays it (its unit chosen in the apartment panel, then "Enter Lot").
void OpenFamily(const Item& it);
int CloseLot();                 // Backspace: the lots again; the building that was open, 0 none

}  // namespace nav::neighborhood
