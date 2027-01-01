# Reviews

What the independent reviews found (the playbook's 17.8), one part per area. "Fixed" means its builder fixed it
and heard it in the running game on 2027-01-01 unless it says otherwise; a reviewer closes it.

## Buy mode and build mode
Reviewed 2027-01-01 from code and data by an agent that did not build it.

- F2 with a product in hand: "fits" and "placed" with an empty hand. Fixed, cause in CLAUDE.md.
- The sledgehammer on, Enter on a thing would destroy it. Fixed (the mod says another tool is in hand). That the click destroys was read in the code, not tried.
- Styles whose tool has no cursor taught keys that died in silence. Fixed: "the keyboard cannot use this tool yet" (heard with the terrain tool). Open: those tools themselves (roofs, terrain, ponds, awnings, connecting stairs, fireplaces, railings).
- Backspace from 2 of 9 and 2 of 12 categories only. Fixed (heard: surfaces, roofs, floors, terrain).
- Refusals blamed what stood there. Fixed ("must be against a wall").
- Money, selling and undo. Fixed. A refused sale not heard.
- "Nothing changed" without the reason in build mode. Open (one hook on `0xa078e94f` would give it).
- Two floors called "floor 1" in a house without a foundation. Fixed (Verdoso house: 1, 2, 3; Romarote, on a foundation: unchanged).
- "Beside the lot's things" kept an old list. Fixed in code.
- Tab moved the focus under the build cursor. Fixed.
- No way to floor a whole room. Fixed (Shift+Enter).
- Open: a product's colour variants (two swatch grids in its popup); the first catalog pick that leaves the hand empty now says so, its cause is unknown; Ctrl+F does not search the catalog; product descriptions carry the game's mouse instructions.

## Live mode: HUD, Sim panel, narrator, expansion meters, dialogs
Reviewed 2027-01-01 from code and data by an agent that did not build it.

- Moving focus never cut speech; Ctrl+Up after a focus change. Fixed; not judged by ear.
- Every Sim had the adult human's needs. Fixed in code for the nine layouts; heard for an adult only. The Servo test (person data 104) is a hypothesis.
- A date read seven ratings and no current one. Fixed with simulated values; a real date, and the meter as one line, not seen.
- Notices took the focus and did not give it back. Fixed (a skill point's notice).
- "Selected" on the speeds and on a small family's portraits. Fixed for portraits; the speeds not heard.
- Ctrl+E on a Sim at work. Fixed in code, not heard.
- "Run here" taken by position. Fixed in code, not heard.
- Open: University's class performance, roommate satisfaction, customers' stars and the cash flow (values drawn as pictures).
- Open: headlines of the expansions (customer loyalty, class grades, badges) are not said.
- Open: a Sim in the lists does not say what it is doing (the Sims 1 mod does); "warnings only" still says every arrival; only the selected Sim's needs are watched.

Found while testing: live mode's panels were read out whole each time they came back from buy or build mode
(fixed: `IsHud`).

## Second round: the fixes themselves
Reviewed 2027-01-01 from the code by another agent that built neither. Of the findings above it read as done every
one marked fixed, except: filling a room is for floors only (not wall coverings or fences), Home in the build cursor without a
Sim repeats the corner, and a balcony still lifts the cursor. It found slips in the fixes, all fixed the same day:
a quick Enter on a door that was snapping to its wall was refused; a refused sale gave placing's last reason;
Backspace and End while placing dropped the object or read another item; the focus moved in silence when its
item went as a notice came; filling a room left a start mark; a Servo's needs could pass to another
neighborhood's Sim; a big garage could shift the floor numbers.
