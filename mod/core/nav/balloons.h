// The narrator's balloons: what the game draws over the Sims (thought, speech and scream balloons,
// the relationship headlines), from the SimAntics effect primitive (game/simantics.h).
#pragma once

namespace nav::balloons {

void Tick();  // from live::Tick, in the lot view
void LogSheetNames();  // dev !sheets: the names of the sheets few lots show (logged)

}  // namespace nav::balloons
