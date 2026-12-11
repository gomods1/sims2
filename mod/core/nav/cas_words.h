// Create a Sim's thumbnails (heads, hair, clothes, makeup, glasses...) described in words. The
// grids' buttons are captioned with the resource key of what they show ("ac598eac-7f61f940-1");
// the game has no names for them, only property sets (game::CasPropertySet): a face template's
// hair, eye and skin colours, read in the game's own words, or an item's internal English name
// ("afhairshortgel_black") cut into translated words (tools/cas_words.tsv).
#pragma once

#include <string>
#include <vector>

namespace cas {

// "short, gelled, Cheveux noirs"; empty when the caption is no resource key or nothing is known.
// `region`: the part of the face a grid of ready-made shapes changes (0 the whole face, 1 brow,
// 2 eyes, 3 nose, 4 mouth, 5 jaw; -1 not such a grid), what a shape's words are about.
std::string DescribeThumbnail(const std::string& caption, int region = -1);

// The part of the face a grid of ready-made shapes changes, from the constants its component keeps
// (a hidden text "kCAFArchetypeRegionMask=nose"); -1 when it says none.
int ArchetypeRegion(const std::vector<std::string>& constants);

}  // namespace cas
