// Create a Sim's (and a Pet's) choices as the player made them: what each group has chosen, kept
// while the screen is up, so the whole Sim can be said (Ctrl+Shift+E) and a part's colour and shape
// together after a choice ("couleur des cheveux : Noirs. coiffures : nattes, long"). Read from the
// screen (the toggles that are on), not from the Sim object: reading "the newest person" gave
// another Sim in the game on 2026-12-02 (a stale "Adrien Briand" after every choice).
#pragma once

#include <string>
#include <vector>

#include "model.h"

namespace nav::cas_choices {

// Records the chosen toggle of each group shown; forgets everything when Create a Sim is gone.
void Update(const std::vector<Group>& groups);

// A choice pressed (Enter): recorded at once, also for plain buttons that never show "on" (the
// body shapes).
void Pressed(const Group& g, const Item& it);

// What an item would be a choice of (its slot), for PartLine.
std::string SlotOf(const Group& g, const Item& it);

// A tab that shows a page of a Create a Sim step (the face's parts, the clothes' tops / bottoms /
// outfits, the makeup page's kinds): no choice of the Sim's, but the one on is the page shown.
bool IsPartTab(Ptr w);

// Every choice seen, in the order first seen ("Âge : Adulte. Corpulence : mince. ...").
std::string Summary();

// The choices of the part of the body the group belongs to (the hair: its colour and its style),
// or that slot's own choice; empty when nothing is known.
std::string PartLine(Ptr groupKey, const std::string& slot);

}  // namespace nav::cas_choices
