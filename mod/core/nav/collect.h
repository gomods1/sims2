// Builds the navigable model of what is on screen from the live window tree.
#pragma once

#include <vector>

#include "model.h"

namespace nav {

// The window that owns input: the innermost modal dialog, else the main window.
Ptr InputRoot();

// Every navigable item under root (visible windows only), grouped by the panel or container
// that holds it; groups in the window tree's order, items inside a group top to bottom, left to
// right (NAVIGATION.md: position never groups nor orders the groups).
std::vector<Group> Collect(Ptr root);

// A face page slider's value in words: an adjustment's "plus 30 of 100" / "neutral" / "minus 30
// of 100" (0 is the face as its shape made it), a ready-made shape's "40 percent"; empty if none.
std::string FaceSliderValue(Ptr slider, const std::string& label = "");
// The value the mod set on a face adjustment (by its name), and a slider's value read through it:
// the game rounds a set value down by one when it rebuilds the adjustments.
void RememberFaceSlider(const std::string& label, int value);
int FaceSliderReading(Ptr slider, const std::string& label, int value);

// A text field's text when the mod first saw it (an empty field shows its prompt), "" not seen.
std::string FieldFirstText(Ptr field);

// The entries of an interaction (pie) menu window, in the game's order.
Group PieGroup(Ptr menu);

}  // namespace nav
