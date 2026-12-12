# Screens (Sims 2 Legacy Collection, Spanish game)

What each screen does with the mod now. "Generic" means the navigator reads the GZ window tree
(groups by panel, labels from tooltips, values, dialogs); "dedicated" means code for that screen.
Tested live unless marked **not yet seen**.

## Start and neighborhoods

| Screen | Status |
|---|---|
| Loading screens, EA/Maxis intro | generic: texts read as they appear |
| Neighborhood chooser | generic: thumbnails read by name, their tooltip as detail |
| Neighborhood view | dedicated: the lots as the first group (homes first, with their families; community lots; for sale; apartment buildings with tenants); Enter opens the game's lot panel, or with a family chosen in the family bin asks to move it in; the neighborhood panel (families, lots and houses, decorations, story, options) generic |
| Lot panel (Información del solar) | generic: name, value, size, zone, family; Entrar en solar, Empaquetar, Cambiar nombre |
| Family bin | generic: families as buttons; choosing one starts the game's move-in |
| Neighborhood story, options, game tips | generic |
| Move-in question ("¿Mudar a la familia ...?") | generic dialog |

## Create a Family / Create a Sim

| Screen | Status |
|---|---|
| Family screen | generic: Crear un Sim (Sim, child, dog, cat), surname field, Aceptar / Cancelar familia, Editar <Sim> |
| Step 1: name, age, sex, skin, body | generic plus: typing echoed, field named by its prompt, choices say "seleccionado", repeated labels numbered (Tono de piel 1-4) |
| Steps 2-5: heads, hair, face, clothes | grids read "3 de 6" with their selection, each thumbnail described from its property set (`nav/cas_words.cpp`): heads by hair, eye and skin colour in the game's words, the rest by the words of their internal names (2026-12-02, tried outside the game on the packages; not yet heard in the game). Face page (each part a `cGZWinFlatRect` 'Brow', 'Eye', 'Nose'..., UI 0xcb980e82): the "archetype component" grid (ready-made shapes, only designer codes: numbered) and the "modifier component" grid (cells of UI 0xcb980e52: two end buttons and a `GZWinSlider`) named "<part>: ready-made shapes / fine adjustments" (the part by its tab), each a group of its own; each end button says the adjustment's name and its end (`tools/cas_modifiers.tsv`); the slider itself is **not yet** handled (`GZWinSlider` needs RE). Ctrl+Shift+E reads the Sim being made (hypothesis: the newest person object) |
| Step 6: personality, aspiration, star sign | dedicated: personality bars as sliders ("de Gruñón a Cordial, 6 de 10", Left/Right with the points left); aspirations, signs (the chosen one said); group names from design captions |
| Turn-ons / turn-offs (Nightlife) | dedicated slots: the heading above, then the trait ("Me pone: Gordura", "Me corta: vacío", `TurnOnCell`, seen live); the trait list is a generic modal |
| Family tree (Relaciones de familia) | dedicated: Enter on a Sim picks it up, Enter on another drags it there with the virtual mouse; the game's question (roommate, sibling, spouse...) is a generic dialog (verified: spouses) |
| Pets (Create a Pet, dog verified) | generic steps like a Sim's; breeds read by name from the text under each thumbnail ("Akita, 3 de 6"); step 6 personality: five trait pairs in group "rasgos", each three choices "Genio", "entre Genio y Bobo", "Bobo" (the game's radio group, `cTSWinProcRadioGroup`), Enter chooses. Since 2026-12-02 (not seen live): coats, colours, markings, fur accessories and collars described from their internal names (pets start "du", "lu", "fu"; coat codes fl/fr/sm/cr/sh as whole pieces, `kPieces`), the shapes by type ("dufacearchwolf"), the adjustments by name (pets' modifiers come in pairs, one per end of a slider, `validrange` 1 / 2, sharing `image0id`), groups "coat colour" and "markings" |

## Lot: live mode

| Screen | Status |
|---|---|
| Control panel, Sim panel, wants and fears, family portraits | generic plus: funds and clock values, speed and pause said as they change |
| Needs | dedicated group from the Sim's data (panel open or not) |
| Action queue | dedicated group; Enter cancels |
| Interaction (pie) menus | dedicated: a list of the game's entries; Enter chooses (sub-levels too) |
| Objects of the lot | dedicated browser: PageUp/PageDown, Shift categories, Ctrl rooms; Enter menus; Ctrl+Enter walks there |
| Relationships panel | generic plus: each person with the daily and lifetime values and the icons ("Silvina Corrales, diaria 81, de por vida 81, Amigo, Amigos para siempre"; `RelationshipIcons`, seen live); filters, family tree |
| Job panel | generic plus: skills as values ("Habilidad 'Cocina': 0 de 10"); job details **not yet seen** (the test Sim is unemployed) |
| Simology: personality, interests, hobbies, memories, chemistry | generic plus: personality and interests as values; memories say good or bad (the cell's green or red background, `Memory` in `nav/collect.cpp`, seen live); chemistry: each trait under its heading ("Me pone: Trajes de baño", seen live); a pet's Petology page: each trait pair as the pet has it (`PetTraitRow`, seen live), its interests, job, learned behaviors; the star sign and fitness as text; hobbies **not yet checked** |
| Game tips, notices (visitors, clubs), dialogs | generic; notices' buttons (Trasladar, Centrar, Cerrar) |
| Seasons indicator | generic buttons (the season's days left) |
| Narrator | dedicated: actions started / finished, needs low / urgent, selection, visitors; balloons **not yet** |

## Lot: buy mode

| Screen | Status |
|---|---|
| Buy panel, categories and subcategories | generic |
| Catalog | dedicated: products (name, price, ratings; description in the details), pages turned by moving past either end |
| Placing a product, moving and selling objects | dedicated (`nav/placement.cpp`) |

## Lot: build mode

| Screen | Status |
|---|---|
| Build panel and its tool pages | generic ("Atrás" goes back to the categories) |
| Walls, fences, rooms, foundations | dedicated corner cursor (`nav/build.cpp`) |
| Floors, pools | dedicated tile cursor |
| Doors, windows | dedicated: buy placement's spots (the tool snaps them to walls; duplicates dropped), each with the wall side and the room behind ("Cocina, pared sur, da a Exterior") |
| Stairs | buy placement's spots (verified: a straight staircase found its one spot and was placed) |
| Wallpaper | build cursor, a room at a time (`game::PaperFaces`, `STRUCTS.md` "Build mode: wallpaper") |
| Roofs, terrain | **not yet** |

## Other

| Screen | Status |
|---|---|
| Options (graphics, audio, game, camera) | generic plus: option buttons say which is chosen, check boxes |
| Main menu, save / quit dialogs | generic |
| Cheat console | typing echoed; the game's own console |
| Travel: phone > Llamar... > Pedir taxi, the taxi, "¿Adónde te gustaría ir?" | generic plus: the destination lists (list boxes) read and selectable, Aceptar travels; arrival works |
| List boxes anywhere (cTSWinListBox) | dedicated: every row (scrolled out too), selected ones said, Enter selects |
| University, business, vacations, apartments, hobbies, magic | **not yet seen** |
