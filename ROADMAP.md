# Roadmap

What the mod must eventually cover so a blind player can play The Sims 2 and all its expansions
by keyboard, as the Sims 1 mod does for the Sims 1. Keys follow the Sims 1 mod wherever the same
job exists (PageUp/PageDown + Shift/Ctrl for the lot's objects and rooms, Enter/Ctrl+Enter,
Ctrl+E status, Ctrl+N narrator, Ctrl+L room layout, Ctrl+1..9 Sims, Ctrl+Shift+C cheats,
review buffers on Ctrl+arrows). Screen status lives in `SCREENS.md`.

## Done

- Loader, speech, crash logging, languages (19), game strings from the packages.
- Every GZ window screen and dialog by generic navigation: groups by panel, labels from tooltips,
  values drawn on buttons, text fields the player can edit, modal dialogs, texts a press changes.
- Neighborhood chooser, neighborhood dialogs and story, the neighborhood panel; the lots as a
  list with their families (apartments with their tenants); Enter opens the game's lot panel.
- Live mode HUD: control panel, Sim panel (clock, speed, age, panels), wants and fears, needs
  with their levels (when the needs panel is open), family portraits.
- Interaction menus as lists, chosen by Enter (sub-levels too).
- Object browser: PageUp/PageDown, Shift for the buy categories, Enter for the interactions;
  Ctrl for rooms (named from their contents).
- Live state: pause and speed, clock and funds, Ctrl+E, needs and action queue groups, family
  members (Ctrl+1..9), a narrator for actions, needs, selection and visitors.
- Buy mode: catalog products (name, price, ratings, description), placing a bought object by
  keyboard (spots where it fits, nearest first, by room; arrows; facing; Enter buys), moving and
  selling objects of the lot (Enter on the object browser, Delete sells); moving past the last
  product (or before the first) turns the catalog's page.
- Live mode by ear: pause, speed, clock, funds changes (and money paid or received), Ctrl+E
  state, the action queue (Enter cancels), family members (Ctrl+1..9), the narrator (actions,
  needs, visitors, balloons and relationship headlines, Ctrl+N verbosity), rooms
  (Ctrl+PageUp/PageDown, Ctrl+L layout), walking (Ctrl+Enter, Ctrl+Shift+Enter runs), the camera
  following the selected Sim (Ctrl+Shift+F).
- The Sim panel: needs, relationships (daily and lifetime), job (column by column, workdays),
  skills, personality, interests, hobby enthusiasm, memories, chemistry, rewards and inventory.
- Create a Family / Sim / Pet: names, age, sex, skin, body, grids ("3 of 6"; pet breeds by name),
  personality with the points left, pet trait pairs, aspiration, star sign, turn-ons; accepting;
  the family tree (pick up, drop on another); the family bin; moving in.
- Build mode: walls, fences, rooms, foundations (corners); floors and pools (tiles); doors,
  windows and stairs through placement's spots; the cost of each change; auto roofs (the roof
  page's buttons).
- Travel: taxi from home to a community lot, Options > Barrio back; saving (Options > Guardar).
- Ported from the Sims 1 mod (its commits up to v0.2.0, 2026-11-01), verified in the game on the
  Contreras lot unless noted:
  - The lot's things on PageDown/PageUp in every mode, Shift+ kinds, Ctrl+ rooms.
  - Alt+letter jumps to the group whose name starts with it; Ctrl+Shift+V lights the focused
    control for a sighted helper; the main screen's "mod help" group (keys, manual).
  - The player's manual (`docs/manual`, 20 languages, pandoc; Ctrl+Shift+F1), `tools/build_docs.py
    --check`, `tools/package.py` (zip + the shared installer's new Sims 2 entry, `..\installer`
    `build_offline_sims2.bat`, game 9).
  - The lot map (Ctrl+M) and the sound cues of every cursor, from the lot's real build data
    (`game/lotgrid.cpp`): floors by their catalog material, walls, fences, railings, doors and
    windows by side, stairs, pools; SpeechHost plays them through XAudio2 (Ctrl+Shift+S).
  - Placing: the arrows' line (fits, what it runs into, room changes, walls, facing, what it
    faces, tile), a multi-tile object's size, Ctrl+Shift+PageDown/PageUp beside the lot's things.
  - The build cursor's line (what stands there, room changes, the floor or the walls at the
    corner, a slope, the coordinates last) and its cues (built, not yet tried in the game).
  - Multi-tile furniture (beds, sofas, tables, wide windows) is listed with its catalog name (it
    was missing from the lists).
  - Text fields take the keyboard when focused and speak the character at the caret; Enter on a
    read-only item speaks its tooltip description (built, not yet tried in the game).

- Ported from the Sims 1 mod's commit of 2026-11-02, verified on the Contreras lot unless noted:
  - Ctrl+F finds a thing by typing part of its name; the camera's following moved to Ctrl+Shift+F.
  - The kinds "problems" and "doors, windows and stairs"; broken and dirty said on a thing's line.
  - Delete on a door or window (picked up and sold); after placing a door, whether Sims can use it.
  - The camera's zoom said when it changes, zoom and facing in the control panel.
  - A build tool's press moves to its styles, in a group named after the tool.
  - Left out, because this game already does it or differs: the arrow cursor naming a door's wall
    (`WallPart` already did), the job's hours and carpool (the game's own label and hover text),
    "no menu quits a job" (here the phone has "Phone Call - Work - Quit Job"), the roof panel's colours
    and its "the game builds the roof" hint (this game's roofs have named tools, and can be
    drawn), holding off the object a tool brings back (not seen here). Grass painting has no
    counterpart yet: terrain is not done.

- 2026-11-10, the Sims 1 mod's commit of 2026-11-09 ported and the 2026-11-10 tester feedback
  (Sims 2), with the roadmap's RE (STRUCTS.md "Buy mode", "Light", "Rewards catalogs",
  "SimAntics"); verified live on the Contreras lot unless noted:
  - Catalog products say their size ("3 por 1 casillas", from the object folder's multi-tile
    groups); Left/Right turn the catalog's pages (NAVIGATION.md's key rule changed with it).
  - Placing: the game's own reason when it does not fit ("No puede cruzarse con la pared", the
    tool's error set), the facing or nearest tile that fits, the cursor's part of a multi-tile
    object and where it extends (a held object's tiles from its definition's part offsets).
  - The rooms' light (the game's light map, scored with its own Room thresholds) on the map, the
    build cursor, placing and Ctrl+L; indoors only.
  - Conversation balloons say "habla de" (topics), a crossed-out one "se queja de" (heard:
    "Carlos habla de Crimen", "Carlos se queja de Deportes").
  - The aspiration rewards name each reward with its price ("Árbol del dinero, 3.000 puntos de
    aspiración"), both pages; Backspace presses buy mode's "Atrás" (window 0xb110).
  - Placing speaks the object's real facing: the tool's rotation is not the object's direction
    (the object faces 2 - rotation; every "mirando al ..." while placing, the spots' directions,
    the seats' and "beside a thing" turns were a quarter or half turn off before); after placing,
    the facing is read from the placed object. Room names leave the held object out (a bedroom
    was "sala de estar" while a sofa was tried in it); the first line asks the tool for a verdict.
  - Not yet seen live: "no te alcanza" (Carlos could afford every reward), the career rewards, the
    professor sheet's majors, the job sheet's "unemployed", aspirations02; a Sim's own car
    ("Car Ownable", the outing pickup) in the lists.
  - Not ported: the Sims 1 clock's AM fix (the Spanish game's clock reads "13:01"; check the
    English one), the FPS counter (not seen in this game), simoleons for "$" (the game's money is
    drawn as § and was already spoken as simoleons).

- 2026-11-10, a tester's text and two voice notes (Sims 2), checked live on the Contreras lot
  unless noted:
  - The funds were read from a vending machine's product ("+$2.676.081, quedan Teléfono móvil
    "NOYIN 2680" 149 simoleones"): its rows have the funds' window id 0x3000; the funds are now the
    one whose caption is only an amount (not seen live with the machine).
  - A fulfilled want is named from the game's want simulator for any family Sim, the panel open or
    not (the tester heard only "+1000"); since the game replaces the whole list, the want is the
    one gone worth the points gained. Heard: the four old wants named at once, before the points
    match was added (the match itself not heard yet).
  - Career rewards say their career and whether they are locked; FreeTime's lifetime aspiration
    benefits dialog names its cells (owned, chosen, locked; Enter chooses, Accept buys) and a
    press says the new state; the inventory page lists the Sim's items, Enter takes one out to
    place it with buy mode's keys. None of these seen live (the game was in use; no inventory item
    on the lot): check each, especially the inventory (Escape, placing, the token count after).

- 2026-11-25, a tester's message (Sims 2): once his new cat came onto the lot the lot's lists were
  gone, PageDown/PageUp browsed nothing, the aspiration meter was missing and Ctrl+1..9 did not
  change Sim. A pet selected shows its own live panel, `cTSWinProcLivePetPanel` (RTTI: both it and
  `cTSWinProcLivePanel` derive from `cTSWinProcLivePanelBase`), and `world::LotViewActive` knew
  only the Sim's: every lot key and group was off. It counts now, and is named "Sim panel". Not
  seen live (no pet on the test lot): check a pet's panel pages and needs, and that Ctrl+1..9 gets
  back to a Sim. A pet has no aspiration, so the meter's absence is the game's.

- 2026-11-25, a tester's voice note (both games): could one ask what animation a Sim is running,
  since so much of the game's charm is in them (the idles, how they do things)? Control+Shift+A
  says it for the Sim focused among the lot's things, else the selected one, from the game's own
  choreography queues (STRUCTS.md "Animations"), the internal names cleaned ("Carlos Contreras:
  idle bent spine, idle hobby fitness stretch leg"; walking as one word). Heard live on the
  Contreras lot: idles, a need's distress, getting into bed, walking, the skunk eating, a mascot.
  The user found the cleaned internal names ugly: every Sim animation of both games now has a
  short description in each language (`mod/anims/<tag>.tsv`, about 15,000 keys: the name without
  who does it, `tools/anim_keys.py`, the same key in `nav/anim_names.cpp`, checked equal on all
  33,414 names with `!animkeys`; written by subagents in small resumable chunks after
  `tools/anim_style.md`, the work files in `extracted/anims`). "Carlos Contreras: playing the
  piano" style. An animation the scan missed is said by its key's words.
  2026-12-24: the scan had missed some. Both games are now read exactly instead of by patterns
  (Sims 2: the name inside each ANIM resource of every package; Sims 1: the skills of each .bcf):
  the holiday pack's animations (`Base\TSData\Res\Catalog\Bins\H05`), the ones named as an
  object's that move a body (a Servo being repaired, the living statue, small dogs, womrats), and in
  the Sims 1 the dragons and other names the old filter took for noise. 224 keys written in the 20
  languages; `anim_keys.py check` finds 0 of 26,589 names without one, and the mods' own
  `nav/anim_names.cpp`, compiled outside the game, says the right text for all of them in every
  language. Not heard live (the holiday objects, a Servo's repair, a dragon).
  Two other voice notes in the same batch were about another game (health crystals, a base, a
  battlefield): not this mod.

- 2026-12-24, a tester's message (Germán): building, "as if I were on the ground with the camera", the
  kitchen's kind of floor heard but not its things, and no way up: "nothing is built on floor 1". The
  mod took every lot's floors to start at level -1, as on the Contreras lot (it has a pool); on 340
  of the game's 408 lots they start at 0, so it read the floor above everywhere: the map, the build
  cursor and placing following the floor, the floors' names, reach, the check after a door, the house
  overview. Read from the lot now (STRUCTS.md "The lot grid"). Checked outside the game: the mod's
  `FloorPatternAt` over the 408 lots' own floors, 340 misread before (that message on 110 of the 131
  whose top floor is 1), 0 after. Not seen live: a house on a foundation without a pool.

- 2026-12-05, a tester's messages (Sims 2), found by static analysis, then checked live on the
  Contreras lot the same day (a dog adopted by phone for the pet pages):
  - Chemistry: in Create a Sim he could not be sure which slot took which trait, and the Sim
    panel's Chemistry page named the traits without saying turn-on or turn-off. The game puts
    the trait in the slot button's tooltip, so a filled slot read as the bare trait; each slot
    now says the heading it sits under first ("Me pone: Gafas", "Me corta: vacío";
    `TurnOnCell` in `nav/collect.cpp`, STRUCTS.md "Create a Sim").
  - Pets' stats said "no disponible": a pet's Petology page shows its personality as a row of
    three marks between two trait names (UI 0xfeed2008), and the names were read alone (dimmed
    labels say "unavailable"). Each pair now says the pet's trait, or "entre Genio y Bobo"
    (`PetTraitRow`, from the mark the game shows: STRUCTS.md "Pets"). Heard: "Genio", "entre
    Híper y Perezoso"... in the adoption dialog and on Leroy's Petology page (they were merged
    into one line as a wrapped text at first). He said "most of what makes a Sim": the panel's
    pages had more "no disponible": a disabled button on a Sim or pet panel page only shows
    something (the star sign, "Forma física" over its bar, now "Forma física, 100 por ciento"),
    a meter's dimmed label (a pet's interests, all 0) says its value without it, the clock was
    "botón, no disponible" (a role line overwrote the text role), a puppy's job page is its title
    and description (it was one button). Learned behaviors, memories and needs read fine.
  - Cold and heat (Seasons): he could not tell his Sim was cold; there is no meter, sighted
    players see the Sim shiver. The body temperature is person data 20 (-100..100); the narrator
    says when a family Sim gets cold, freezing, hot or overheating by the game's own thresholds
    (29, 84) and when it passes, and Ctrl+E adds it (`WatchTemperature` in `nav/live.cpp`,
    STRUCTS.md "People"). Heard with the dev command `!setpd 20 <value>`: each band, Ctrl+E
    ("temperatura del cuerpo: frío"), the value drifting back (-50 to -44 in seconds: the game
    simulates it there). Not yet seen: a real winter lot, whether 29 matches the shivering.
  - Also seen: the Chemistry page and Create a Sim's slots ("Me pone: Gordura"), the Memories
    page ("buen recuerdo" / "mal recuerdo", from v0.3.0, first heard now).
  - Create a Family's "Crear un Sim" opened nothing on Enter (its choices, adult, child, dog,
    cat, come only with a click through the window manager): it is clicked with the virtual
    mouse now (`Activate`, cTSWinProcCASSimChooserHead), seen live.

- 2026-12-05, two more of the tester's messages (checked live on the Contreras lot):
  - The aspiration meter says its colour, the game's level ("Aspiration - Get Level", global
    BHAV 0x351: the score against global BCON 0x13e = 75, 50, 25, 0, -50): "Aspiración: 32 por
    ciento, rojo". From the bar, not person data 160 (set by hand to 90, the bar stayed at 33%).
    The colour words for levels 3 and 4 (light and dark green) are a guess: forcing the score
    did not move the bar, so they were not seen; ask the tester.
  - Wants can be held ("Right-click on a Want or Fear to put a Hold on it", the want popup UI
    0x49064903): Shift+Enter right-clicks the focused item with the virtual mouse
    (`nav::RightClick`); a held want says "bloqueado" (its padlock, child 0xd of "want data"),
    the press says "bloqueado" / "desbloqueado". Seen live: the padlock on "Ir a nadar".

- 2026-12-07, a tester heard "Aquí yace %s, Sala de estar...": graves and urns (OBJDs "UrnStone -
  ...", 9 in EP4's objects.package, all named "Here Lies %s") keep the dead Sim's neighbor id in
  attribute 1 ("Original Ghost nID", their STR# 0x100); the mod fills the name from it
  (`FillCatalogName` in `game/objects.cpp`), and a business deed's "Escritura de %s" from its
  attribute 0 (the lot id); otherwise the "%s" is dropped. Not seen live: no grave nor deed on
  the Contreras lot.
- 2026-12-07, the tester's crash putting a computer on a desk: it came from the inventory
  ("Ordenador del señor Humble"). Reproduced on his save and fixed (CLAUDE.md, STRUCTS.md
  "inventory page"): the mod clicks the item's cell, as a player does. Seen live: the computer
  on a new desk, two MP3 players, the inventory emptied, the next item named after each.
  Seen on the way, not followed up: on that lot the first catalog pick after entering buy mode
  left the hand empty ("held object 0") until the camera was turned (with Period) to look
  south; a catalog product the player picks would then go nowhere.

- 2026-12-08, the tester's voice notes of 2026-11-26/27 and 2026-12-05 (Sims 2; static analysis by
  three agents, then checked live on his save: ana's lot and the Contreras lot):
  - The needs' arrows: the needs group and Control+E say "Hambre, 40 por ciento, sube deprisa"
    (the game's own count, STRUCTS.md "Needs' arrows"), and the narrator says when a need of the
    selected Sim starts rising or falling by two arrows or more ("Carlos: Comodidad sube deprisa"),
    the room need left out (it jumps at every door). Heard: reading (fun rising), a bubble bath
    (hygiene rising fast), relaxing (comfort rising fast).
  - The influence meter (University) and the lifetime aspiration meter (FreeTime) were not read at
    all: "El medidor de influencia: Manipulador discreto, 5 por ciento", "El medidor de
    aspiraciones vitales: Inútil deprimente, 24 por ciento"; Enter puts the popups' texts in the
    details ("Influencia actual: 500. El medidor de influencia muestra...", the level's
    description and the benefit points left). Names and texts are the game's (STRUCTS.md
    "People"). Heard on ana (Pringada, 0; Cutre salchichero, 33) and Carlos. The influence
    percentage is the bar's own fill; the 5 per cent with a score of 500 was not compared with
    the popup: ask the tester whether it matches what the mouse shows.
  - The aspiration button said the primary aspiration only ("Aspiraciones románticas"); it is the
    game's (it opens the wants and fears, which mix both aspirations). It now adds the
    secondary, "Aspiración secundaria: Placer", from FreeTime's hidden inventory token. **Not
    seen live**: neither ana nor Carlos has a secondary aspiration.
  - The Relationships page says each person's icons after the numbers: "Silvina Corrales, diaria
    81, de por vida 81, Amigo, Amigos para siempre", "Gretel Menéndez, ..., Mejor amigo, Química
    leve", "Familia" (STRUCTS.md "Relationships"). Heard on Carlos's page. Not seen: love,
    engaged, married, enemy, the pets' icons and gender, Nightlife's "Con furia" / "Contacto"
    (their meaning is a guess from the strings).
  - The star sign's description: already on the Simology page (Enter on the sign, heard: "Los
    Acuario saben cómo hacer amigos..."). Create a Sim's sign buttons only had the name: their
    details now have the description and the signs it gets on with and not, which the game shows
    as icons ("Se lleva bien con Géminis, Tauro; no se lleva bien con Cáncer, Libra"). **Not seen
    live** (Create a Sim not opened).
  - Holding a want (his 2026-11-27 note): done on 2026-12-05 (Shift+Enter). The word, face and
    rhythm minigames worked for him.
- 2026-12-11, the tester's text messages of 2026-12-08 (Sims 2) and his log of that morning (v0.8.0,
  his save). Static analysis only (the game was not run in this session): **none of it seen live**.
  - Chairs he could not put down "at the first try", then "no furniture at all", then a new bed
    after a dog broke his: in the log three chairs on two tiles were judged to fit, Enter clicked,
    and the hand still held the same object (id 509 each time), yet the mod said "colocado". All
    of them were held at rotation -4 (north after the game's own turning keys); the desk (4), the
    computer (2) and a chair at 0 went down. Now Enter wraps the rotation to 0..6 first (the game's
    own setters write it wrapped and apply it mod 8, so the facing is the same), and placing checks
    that the hand let go of the object: if it still holds the same one the mod says "X no se ha
    colocado" with the game's reason (the tool's error set). Check live: a chair turned north with
    the game's , / . keys goes down; if not, the reason now said tells the cause.
  - Mood (Sims 1's "bien, neutral, mal"): the needs panel's mood meter (0x49064803 / 04, a
    gradient bar -100..100) was not read; it is now an item of the needs group, "El medidor de
    ánimo: 70 por ciento, bueno" (the bands good / neutral / bad from +-10 are the mod's), Enter its
    popup's text (Live STR# 0x86).
  - "The aspiration bar's message": the meter's hover popup (cTSWinProcAspirationScorePopup, UI
    0x4906502a) has the level's name ("Don Juan", "(Oro)" / "(Platino)"), the lifetime want with
    its blurb, and the meter's description; the meter's item adds the name, Enter the rest. The
    lifetime want also starts the lifetime aspiration meter's details (he looked for it there).
    STRUCTS.md "People".
  - Pets' stats "entre Híper y Perezoso, but not the number": a pair has no number (the pet has one
    trait of the pair or neither, person data 199); now "ni Híper ni Perezoso".
  - The map "very slow at times": nothing in the log (the map was not used); a step over 100 ms is
    logged now with where the time went ("map: slow step"). Ask for a log after it happens.
  - "Tracking objects in build mode to place things near them no longer works": nothing in the
    log; the keys are unchanged (Ctrl+Shift+PageDown/PageUp while placing). Ask what he pressed.
  - **Done 2027-01-01, simulated only** (a real date still to hear): a date's progress (Nightlife's date / outing score, Live STR# 0xd4 "Horrible"
    .. "Dream Date", "Rockin'" .. "Disaster"; the wants panel UI 0x49064900 has a "Popup Anchor
    Date/outing Score", the want popup 0x49064903 its icons 0xa01a / 0xa01b) and the dean's visit
    (University). Where the panel reads the score was not found statically: look at it live during
    a date.
- 2026-12-12, a pass through buy and build mode, the map's slowness and what read badly, in the
  game on the Contreras lot (Carlos; every item below heard live unless said).
  - **Placing said one facing and put the object down in another** (the tester's chairs): the mod
    wrote the object tool's rotation, but the held object only turns with the game's turn message
    (handler 0xa067c600: the rotation and then slot 75, which calls slot 74 with the object's new
    direction). `game::SetHeldRotation` now turns the held object through slot 74 too; the line
    reads the object's own direction (+0xa8), and a moved object's rotation is synced from it
    (a counter facing north had been said "mirando al oeste"). Heard: a chair said "mirando al
    oeste" went down facing west; a table turned with period went down as said.
  - The spots' scan: 19272 checks in 1.4 s for a chair became 6648 in 0.3 s (only tiles with a
    floor, or terrain, on each level); doors and windows only check tiles beside a wall or fence
    (2.4 s to 1.4 s); spots in the selected Sim's room come first, then the nearest. The tool gave
    no verdict for the same tile turned (its pick had not moved): a repeated spot is judged from a
    neighbour first.
  - Placing says what a held object stands on, in the spots and the arrows' line ("sobre Escritorio
    económico..."); the nearest fit is looked for in the cursor's room first (it had offered "1 tile
    east" through a wall) and names another room. Ctrl+Shift+PageDown with a door or window puts it
    in the nearest wall of the thing's room ("junto a Puerta de nogal: cabe, pared norte"). A door or
    window snapped to a wall leaves the hand empty for a moment: the line waits for it.
  - **The freezes**: finding the live camera scanned the game's memory (1.8 to 2.2 s, on every lot
    load, and again every 10 s while it found none), and picking up a lot object scanned it for the
    object's scene node (1.5 to 1.8 s each). The camera now comes from the scene graph's camera
    manager ([0xa10cc458] +0xb4, its cameras at +0x10), the node from the object ([+0x78] +4, an
    interface of the node); the scans stay as fallbacks. This is the likeliest cause of "the map is
    slow": the map's own steps took 1 to 2 ms on the Contreras lot (`!bench`: things at a tile 0.1
    ms, the room name 0.4 ms, a whole line under 1 ms; the first step loads the floor names, 70 ms).
    A tick over 30 ms is logged with each module's share ("slow tick").
  - Buy and build mode: the panel's category buttons are a group of their own ("categorías"),
    right after the mode's tools, in their window order; the catalog lists its products before its
    page buttons; buy mode's chosen subcategory says "seleccionado"; a tool's press in buy mode no
    longer renames the catalog; Backspace presses build mode's "Atrás" too (0xb310); undo and redo
    were read as news ("Deshacer - Ctrl-Z. Rehacer - Ctrl-Y") after Escape. A new panel says its
    name and size.
  - Rooms with the same name are told apart by their side of the lot ("Baño (este)", "Baño
    (oeste)", "Exterior (noreste), piso 2"); the yard on the terrain and a foundation's porch are
    both floor 1 in the lists, so they are one name group.
  - Money is said "140 simoleones", not "$140" (NVDA read the dollar sign).
  - The build cursor follows the floor as placing's arrows do: out of a house on a foundation it
    went on at level 1 over the yard ("nothing changed" for a wall there); now "piso 0" and on.
  - The live panel's news (mood, influence, aspiration) were said twice when the panel came back:
    the same news within 2 s is said once.
- 2026-12-12, second pass (Create a Sim, Sims' and houses' descriptions; checked live on the
  Contreras lot, Cala Belladonna and Create a Family unless said):
  - **The house overview** (Ctrl+Shift+L on the lot, any mode; ported from the Sims 1 mod's build
    mode overview, `nav/house.cpp`): floors and rooms with their size, tiles indoors and outdoors,
    then what to check: a toilet, a shower or bath, a fridge, a stove, a phone, a smoke alarm
    missing (OBJD sub-sorts and internal names, STRUCTS.md "Buy mode"), beds for fewer Sims than
    the family's children and up, rooms with no way in (the reach flood), things no Sim can reach,
    rooms with no window or lamp. Indoors is a room in a light room of its own (light room 0 is the
    open air: fenced yards are outdoors); the ground under a foundation is left out. Read on the
    Contreras lot in 16 ms: "2 pisos, 10 habitaciones, 288 casillas dentro; 1019 fuera", nothing
    missing, one thing to check: an upstairs dining room without window or lamp. A lot short of
    beds was not tried (a missing fridge was, the next day's pass).
    Rooms under a roof are no longer named "Exterior" (an upstairs study was).
  - Create a Sim: the ages in their row's order (Infante ... Anciano: the row's buttons stand on
    one line but at different heights); the chosen hair colour, sex, body shape and a pet's age
    say "seleccionado" (each hair colour sits in a frame of its own; the hover flag 0x2000 had
    made a chosen button unlike its siblings); the outfit tab shown is a toggle; a group of
    choices under a heading takes its name ("Elegir una raza, 11 elementos"); a new step lands on
    its first group of choices, the face sliders keep the focus while the game rebuilds them, a
    closing picker (turn-ons) gives the focus back where it was and reads only what is new; an
    info popup with only disabled buttons (the aspiration's) is read, not entered; a text field
    has no space before its comma. Ctrl+Shift+E there starts with the first name (it found no
    name: the field's caption is empty, its holder's is "First Name") and types nothing into a
    focused field.
  - Sims on the lot: Ctrl+Shift+E (looks), Ctrl+E (state), the Sims kind and the Sim panel's
    Simology read well; its tabs are "páginas".
  - The neighborhood: the lot panel's value without "no disponible"; a second lot opened while a
    lot panel is up is read (the game reuses the panel's window); the panels are named (family
    bin "familias", "herramientas de familia", "herramientas", "catálogo", the options
    "opciones": they were "Borrar" and "botones"); entering the neighborhood lands on its lots
    (it landed on the expansion info buttons); Create a Family's groups "familia" and "nombre".
  - The lot's options panel takes the focus when it opens (the "Opciones" button the focus was on
    is replaced while it is up: the focus fell to "Modo Vivir").
  - A "label: value" piece is a sentence of its own ("Fondos: 287.628 simoleones cámara: ..." was
    one phrase).
- 2026-12-12, third pass (the roadmap's open items; checked live on the Contreras lot, Cala
  Belladonna and Create a Family unless said):
  - **Wallpaper by keyboard**: Enter on a wall covering starts the build cursor on tiles; Enter
    papers every wall of the room under it on the room's side, Ctrl+Enter strips them (the Sims 1
    mod's way). The tool's wall pick (slot 34) is hooked and answers each face in one drag of the
    game's tool (`game::PaperFaces`, STRUCTS.md "Build mode: wallpaper"). Heard: the living room,
    38 sides for 266 simoleones, stripped for 190; one face asked from each side of a wall showed
    the paper went on the room's side.
  - **Floors went down where the mouse was**, not at the cursor (earlier checks heard only the
    price): the floor tool picks through slot 36, now hooked. A 2 by 2 floor on the yard went on
    its four tiles (`!probe`), Ctrl+Enter after Enter took the same rectangle back (the mark stays
    for floors and pools). Pools (the foundation tool, by corners) were right: a 3 by 3 pool dug
    on its nine tiles. The manual says pools go from corner to corner.
  - The map's cursor follows the floor as placing's does: out of a house on a foundation down onto
    the yard ("piso 0"), paved or not, and back up; the build cursor's rule too (a paved yard kept
    both at the foundation's level).
  - Outdoors says its light: the tile's own light map, daylight with the lamps (1.04 at 13:35,
    0.37 at 23:00): "Exterior (este), luz 100 %" at midday, 0 % at night; fenced yards too.
  - Placing names a door it runs into ("choca con Puerta con cristal "Q-Idadín""); buy mode's
    "must be placed on one of these" reads well ("Debe colocarse en uno de estos lugares: sobre una
    mesa de comedor o escritorio, sobre una mesa auxiliar").
  - The house overview counted a sold fridge (the game keeps it, off the lot, for its undo): objects
    off the lot are left out; "falta: una nevera" heard. Picking up the fridge said "no se puede
    coger" while the hand held it (the tool's GUID field stays 0 for it: the object's own GUID now)
    and the next Delete went to the game, which sold it.
  - Heard: Delete with build mode's hand ("Puerta de nogal quitada"), the camera's facing when the
    game's comma and period turn it ("cámara mirando al este"), the build cursor's lines and cues.
  - The neighborhood: an apartment building's rows say the family and its value ("Aldasoro, Valor
    neto: 58.297 simoleones"; free units "Apartamento libre 2"), the members as names; the family
    bin's "Borrar" is no longer read when it opens and is the last item, "no disponible" (the lot
    catalog's not tried); after the welcome notices the focus lands on the lots.
  - Create a Sim: the empty name warning on "Aceptar Sim", the caret keys in the name field, Ctrl+F
    ranks the choices (starts, a word starts, contains; thumbnails first), grid pages ("página 2
    de 7"), the clothes' words said once each (it had said "sin mangas, camisa, sin mangas"), a face adjustment
    kept at the value set (the game reads 44 after setting 45), the star sign's details ("Se lleva
    bien con Aries, Libra...").
  - Not seen live: wants and fears in balloons (the effect's Temp 4 / 5 and the want simulator,
    `WishName` in `nav/balloons.cpp`), the balloon sheets named this pass (pets' food, Free Time's
    book genres, Bon Voyage's destinations, Apartment Life's stories and complaints, from the
    objects' own STR# and TTAs; `!sheets` logs the names), pets' looks (species, age, sex from
    Create a Pet's words).
- 2026-12-13, the still open checks (Contreras lot; the game was closed by a second Frida attach
  midway, read-only, as CLAUDE.md warns):
  - **A thing no Sim can reach**, heard: a palm walled in on its tile was "Palmera "Palmarés",
    ningún Sim puede llegar" in the lists and "los Sims no llegan a: Palmera" in the house
    overview. Its routing slots lay behind the walls and counted as ways to it: a slot tile a wall
    cuts off from every body tile it touches no longer counts, and an object whose every use tile
    is cut off is unreachable (`CutOff` in `nav/reach.cpp`).
  - **The door check's two warnings**, heard: a door placed over the palm (the game's `moveObjects
    on`) "Aviso: los Sims no pueden usar esta puerta, Palmera "Palmarés" la bloquea"; a door
    between two walled-in cells "Aviso: los Sims no pueden llegar a esta puerta desde la entrada
    del solar". The second had said usable at first: each door part opened its wall to the tile
    behind it, so a west-facing door's far part opened the box's outer wall. A doorway now joins
    only two tiles of the same door. The house overview's "sin forma de entrar" listed both
    cells; windows light the rooms their own parts stand in (the same slip, no change heard).
  - **Things a Sim carries no longer block the flood**: a visitor's "Head Slots Holder" (and a
    Sim's plumb bob, greeting emitter, fork) stand on the Sim's tile as objects and walled the
    fridge's front off: "ningún Sim puede llegar" on the fridge, a plate and two chairs while the
    Social Bunny stood by them. Objects whose container (or its container) is a person on that
    tile are skipped: 0 of 243 again. `!reach` draws the flood around an unreachable thing.
  - **The promotion mark**, heard: Carlos took a beginner job from the newspaper (the offer and
    the warning about losing his job read in full); with his Creativity set below the mark
    (`!setpd 15 0`), "Habilidad 'Creatividad': 0 de 10, el próximo ascenso pide 1". Met
    requirements stay silent, as in the Sims 1 mod.
  - Room names: walled-in cells of the same name and side are numbered ("Sala de estar (noreste)
    3": the empty ones had shared the name of one with things); "1 casilla", not "1 casillas".
  - A dialog named by its message drops its final period before the count ("...si puedo, 3
    elementos"); "está en la puerta esperando que lo saluden" said of a woman: the Spanish,
    Italian, Portuguese and Russian lines have no gender now.
  - The queue names the other Sim of a social from any of the interaction's object ids (+0x0e,
    +0x10, +0x12, +0x0c): "Charlar" with the Social Bunny was said alone. Heard with a visitor
    invited by phone (Josefina): "Carlos: Saludar, con Josefina", "Besar por el brazo, con
    Josefina", "Preguntar sobre deseos, con Josefina" (the bunny not tried again).
  - **Wants and fears Sims talk about**, heard: "¿Cuáles son tus deseos?" gave "Josefina habla de
    Entretener", now "Josefina desea: Entretener" (the game's own dialog says "Mi deseo"), and
    "Josefina teme: ¡Fuego!". The visitor's talk counted as with the family under Ctrl+Shift+N's
    default scope ("quien hable con tu familia"; the four scopes cycle and come back).
  - **Pets' looks**, heard in Create a Pet: "especie: Perro grande. edad: Adulto. sexo: Hembra",
    then "especie: Perro pequeño. edad: Adulto. sexo: Macho" after the choices.
  - Heard on the way: a phone call's answers and the "Call Sim Options" dialog (the game's own
    English caption), the newspaper's job offer, a grill fire ("Carlos: ¡Fuego!", the grill "ya
    no está en el solar"; buy and build mode "no disponible" during it), "Makoto Sanjulián está en
    la puerta, esperando un saludo". No interrupted action came: a visitor's social and the fire
    took the running action's place instead of queueing it.

- 2026-12-25, a tester still could not place a bed (his log of that day, the schlude lot, buy mode).
  Reproduced with v0.14.1 on a 1280x800 window (the second PC, Contreras lot) and fixed; everything
  below checked live there unless said.
  - Every bed bought was judged to fit, Enter clicked, and the hand still held it with no reason
    from the game, indoors and on the open lawn (11 tries); the side table and the table moved in
    build mode went down. The virtual mouse's point, (1280, 640), was made for a 2560x1600 window.
    Measured at 1280x800: nothing arrives from x 1280 (the window's edge) nor from y 656 (the buy
    catalog). His screen is likely 768 high (not known): the point on the catalog in buy mode, free
    in build mode, whose panel is narrower.
  - The verdicts were stale: "cabe" for a bed through an east wall was the one left by the search
    for the nearest fit; v0.14.1 said "cabe" on two tiles of the Contreras lot where the bed ran
    into a door and into the stairs.
  - Now: `game::ScenePoint` (a free point of the 3D view, by the window tree), `Judge` (the tool's
    verdict asked directly when the mouse brings none, and on an Enter pressed before the line),
    and the click sent through the tool's dispatcher when the object stays in the hand without a
    reason. Heard: a single and a double bed (turned), a chair, a door placed; a toilet picked up
    and put back in buy mode; Ctrl+Enter walking; arrows answered in 30 ms (430 before). The
    dispatcher's click heard with a test build that kept the old point. The neighborhood's clicks
    use the point too: not tried.
  - Seen on the way, not fixed: F2 while holding a product empties the hand, and the mod still says
    "cabe" and "colocado" for it, and "no cabe en ningún sitio".

## Next

- The 2026-12-07 tester feedback, still open: the leftovers' pairing of cells with stored dishes
  of the same name by order was not seen with two of a kind (STRUCTS.md "Leftovers"); the
  reputation names in the other languages come from the game, only Spanish was heard.
- A tester was stood up downtown because the car that picks a Sim up was missing from the lists
  (probably an older build: the taxi was listed since 2026-11-08); ask which car it is if it
  happens again.
- The 2026-11-08 tester feedback, still open: eating out (a restaurant lot: the host, waiter and chef are now named;
  the destination dialog does not say a lot's kind); build mode "needs a lot of love". Not seen
  live: a "counter is needed" thought (the sheet lookup is the game's, the cells from the
  texture), "$Subject" in a thought, a fear come true.

- Check in the game what the 2026-11-07 port (the Sims 1 mod's tester feedback of 2026-11-06)
  could not try on the Contreras lot: an interrupted action ("X stopped A for B; it waits in the
  queue": not seen on 2026-12-13, a visitor's socials and a fire replaced the running action;
  perhaps the Sims 2 never requeues one), the pointer moving with Ctrl+Shift+V (the game must be
  in front). Visitors invited by phone leave if nobody greets them: greet at normal speed.
- Not ported from the Sims 1 commit: "Enter on N alike" (the Sims 2 lists never merge identical
  things: each is its own item already); the travel map's filters (no equivalent: the Sims 2
  taxi's "Where would you like to go?" dialog, UI script `a99d8a11_cafe0090`, is a list box, a text
  field and Accept / Cancel; its neighborhood-view form `a99d8a11_49001020` has the usual
  neighborhood buttons and no lot filters); the relationship numbers of pairs without the selected Sim (the
  Sims 2 mod has no relationship watch yet: it speaks the game's headlines instead).

- The panel's Rotar buttons do nothing to a press; the game's comma and period turn the camera.

- Check in the game what the port built but could not try on the Contreras lot: Enter on a skill
  or interest (its description), slopes (the lot is flat: the
  terrain height call returns 0 everywhere) and ponds (the game's water test said no on a pool;
  pools are found by their floor), walls whose layers read `00000100` (one edge upstairs, left out).

- Build mode: drawn roofs, terrain
  (with it the Sims 1 mod's grass under the cursor);
  checks before building walls (done after: a Sim shut in is announced; still: objects cut off);
  ready-made rooms.
- Create a Sim, still to hear (heads, clothes, the face page's groups and fine adjustments, the
  steps, grid pages, Ctrl+F and the Done warning were heard by 2026-12-12): the words of hair,
  makeup and glasses; names like "meg", "gibs", "mob" (a designer's name for a hair) give only
  the hair colour; the skin swatches' tones; Tab on the chosen toggle; the looks said after a
  choice; the archetypes' hidden "inc. slider" and names for archetypes (only codes such as
  "caus", "eeas"); Create a Pet's cells.
- Balloons still unnamed: birdbee01 ("The Talk"), novel-plots (44 pictures, no game names),
  TeachMassage, Bon Voyage's thoughts-ocean (Watch Waves), thoughtPets01's other cells. Named
  2026-12-12 but not yet seen in a balloon: thoughtPets01's food, the book genres, the
  destinations, the stories, the complaints (`!sheets`).
- Expansion content, checked one by one through the generic navigation, dedicated readers where
  it falls short: university (dorms, classes), nightlife (dates, cars), business, seasons,
  vacations, apartments, magic.
- Every new mod string, Keys* help and manual section in all 19 translations in the same change
  (CLAUDE.md "Keys and docs never drift").

## Findings to follow up

- Community lots: the phone booth's "Pedir un taxi" asks "¿Adónde? Casa / Otro solar"; after
  "Casa" (2026-09-23, at ultra speed) no taxi appeared in two game days (not on the object list
  either). Options > Barrio leaves (the game warns the lot's progress is lost). Verify the taxi at
  normal speed.

