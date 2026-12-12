// The house as a whole (Ctrl+Shift+L on the lot, ported from the Sims 1 mod's house overview,
// 2026-12-12): its floors and rooms with their size, the tiles indoors and outdoors, then what a
// household needs and lacks (a toilet, a shower or bath, a fridge, a stove, a phone, a smoke alarm,
// beds), rooms no Sim can get into, things no Sim can reach, rooms with no window or lamp. The first
// lines are spoken, every line goes to the details buffer (Ctrl+Up / Down).
#pragma once

namespace nav::house {

void SayOverview();

}  // namespace nav::house
