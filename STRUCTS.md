# Memory layouts (Sims2EP9.exe 1.18.0.187, SHA-256 24041f83...)

Preferred-base VAs (0xA0000000). Offsets are from the pointer named. Evidence in brackets.
The code's single source of truth is `mod/core/game/addresses.h`.

## Framework and services

- `cCTGFramework` static at `0xa10fdb50`. Slot 5 `GetSystemService(serviceId, iid, void**)`,
  thiscall, ret 0xc [disasm 0xa01428e2; console uses it at 0xa01d0979].
- Window manager service: id `0xa417445e`, iid `0x5a4` -> `cGZWinMgrW32` [live: returns the
  manager]. Also cached at `[0xa10f51ac]` (getter 0xa09c5bd6).
- Cheat system service: id `0x2a4915ea`, iid `0x4a490e00`; slot 7 `Execute(const char* line)`
  -> bool [0xa0cbe460; the console calls it with the typed line; `help -all` output verified].
- `cTSGlobals` at `[0xa10cc288]` (getter 0xa020ddfb): +0x20 simulator (`cTSSimulator` +4),
  +0x2c `cTSLot`, +0x30 current `cTSNeighborhood`, +0x38 `cTSNeighborhoodManager`, +0x40
  `cTSCatalog`, +0x44 `cTSUIBridge`, +0x5c `cTSGameStateController`, +0x60 `cTSFamilyManager`,
  +0x64 `cTSNeighborManager`, +0x70 `cTSObjectFolder` (+4), +0x78 `cEdithObjectModule`,
  +0x8c `cTSInventory`, +0x94 `cTSWeatherInfo` [memtool, vtable getters slots 3-33].
- Message server `cGZMessageServer2` at `[0xa10f519c]` (getter 0xa09c5a89); slot 4 posts
  (msg, 0). `cRZMessage2Standard` (0x2c bytes, ctor 0xa01c033d, allocated by 0xa01be3b0):
  +0xc type (slot 5 sets), +0x10/+0x14/+0x18/+0x1c data 1-4 (slots 11/16/21/26 set, 9/14/19/24
  get, 8/13/18/23 "has"), +8 flags of which are set.

## GZ windows (cIGZWin pointer = what child lists hold)

| Offset | Meaning |
|---|---|
| +0x04 | window manager |
| +0x10 | id (slot 78) |
| +0x54 | -> child container: `[container]` = std::list head; node: next +0, prev +4, cIGZWin* +8 (front to back) |
| +0x58 | parent (slot 11) |
| +0x60 | caption `cRZString`; its std::string (UTF-8) at +0x64 (slot 89) |
| +0xc8 | area l, t, r, b in the parent's coordinates (slots 51-54) |
| +0xe8 | flags: 1 visible (slot 86), 2 enabled (slot 88) |
| +0x12c | window proc (`cTSWinProc*`) for windows that have one [live: proc classes match the screens] |

Virtual slots: 6 GetWindowManager, 10 GetMainWindow, 11 GetParentWin, 13 GetChildCount,
49/50 width/height, 78 GetID, 86 IsVisible, 89 GetCaption, 151 key down, 155 mouse down left
(x, y, flags in window coordinates), 157 mouse up left (the button's click fires here), 161 mouse
enter, 162 mouse exit [vtable 0xa0e52f54; button overrides decompiled 0xa09357ef, 0xa09359f1].

### cGZWinMgrW32
+0x34 capture (slot 29), +0x38 focus (slot 37), +0x3c **the innermost modal window**
(DoModalWin 0xa0972f48 saves/restores it; 0 when none), +0x40 window under the mouse, +0x44 main
window (slot 3), +0x190 modal nesting count (slot 44).

### cGZWinBtn (complete object; the cGZWin part is at +4)
+0xfc button flags (GetBtnFlag 0xa0936a5c): 1 on, 2 toggles on click, 4 one of a choice, 0x1000
held down, 0x2000 set for good once the pointer (or the mod's show-focus highlight) has been over it
(read live 2026-12-12: Create a Sim's "Mujer" lost "seleccionado" against its sibling after a hover;
siblings are compared with 0x3000 masked), 0x20 extra on Create a Sim's clothes tab;
+0x124 non-zero while the caption is drawn (hypothesis from comparing shown and hidden captions);
+0x160 style; +0x188 tooltip `cRZString` (std::string at +0x18c). `cTSWinTextLabel` is a button
subclass used for labels showing a value (tooltip names it).

### cGZWinTextEdit (from the cIGZWin pointer)
+0xfc text `cRZString` (std::string at +0x100); +0x160 flags (cIGZWinTextEdit at +0xf8, IsFlagSet
0xa09504ec): 1 editable (SimCity 4's TextEditFlags).
An empty field shows its prompt as its text (the UI script's captionres, "Ponle un nombre" for
{7f549c7f, 0x820002}); the window's own caption is then empty. Create a Sim's (and a pet's) first
name field is the text edit whose holder (a cGZWinGen, id 0x8c6b1eb9 / 0xc001) has the design-time
caption "First Name" (UI 0xcb980e81, 0xfeed8005).

### cTSWinProcGradientFillBar (a meter; the window's proc)
+0x70 value, +0x74 min, +0x78 max (needs: -100..100) [live: matched the needs panel].

## Neighborhood

- `cTSNeighborhood` +0x5c: `std::map<int lotId, cTSLotInfo*>` head node (MSVC tree: left +0,
  parent +4, right +8, isnil byte +0xd, key +0x10, value +0x14); the value points at the
  cTSLotInfo interface at +8. Slot 57 looks a lot up by id.
- `cTSLotInfo`: +0x18/+0x1c position on the neighborhood grid, +0x24 resource name ("E001_Lot68"),
  +0x44 lot id, +0x80 -> `cTSBaseLotInfo` (+8).
- `cTSBaseLotInfo`: +0x18/+0x1c size (hypothesis: 10-tile units), +0x20 type (0 residential,
  1 community, 8 apartment building, 9 apartment unit; getter 0xa04c9c20 maps 5 to 1 without the
  pack), +0x28 name `cRZString` (+0x2c text), +0x48 description, +0x68 flags (0x1000/0x2000/0x4000
  lot class, 0x10 on apartment units; hypothesis), +0x9c value (hypothesis).
- `cTSFamilyManager` +0x14/+0x18: `std::vector<cTSFamily*>`. `cTSFamily`: +0x14 name (+0x18 text),
  +0x34 description (+0x38), +0x54 id, +0x58 home lot (0 = not moved in), +0x70 funds,
  +0x7c/+0x80 members (4 bytes each).
- Lot info panel: window id 0xcdc02de3, proc `cTSWinProcLotInfoDialog`; its interface at +12,
  `Show(lotId, familyId, mode)` = 0xa07b7b27 (slot 4; mode 3 keeps the previous mode). The game
  reuses the panel's window for the next lot shown. Its value label is dimmed: id 0xd004 for a lot
  for sale, 0xa008 for a family's (0xa006 name, 0xa007 address, 0xa002 enter the lot, 0xa00a
  close); an apartment building's rows are `cTSWinProcFamilyDetails` (one per unit). The value
  shown is the panel's own (lot 319: 18,829 shown, cTSBaseLotInfo +0x9c 16795).
- The neighborhood's panels: `cTSWinProcNeighborhoodUCPSubPanelFamilies` (university, new family,
  move a family), `cTSWinProcFamilyCatalog` (the family bin), `cTSWinProcNeighborhoodUCPSubPanelTools`
  and `cTSWinProcLotCatalog` (lots and houses, decorations), `cTSWinProcOptionsPanel` (also the
  lot's; the lot's "Opciones" button stays, the lot's live groups hide while it is up).
- An apartment building's lot panel (read live 2026-12-12, Tecnoterraza): the flat rect
  'Apartment Info' holds a row per unit, window id 0x000dN00 (`cTSWinProcFamilyDetails`; N the
  unit): 0xdN21 the family's name, 0xdN20 a label whose tooltip is "Valor neto" and caption the
  value (hidden on a free unit, with a stale "$10,000"), 0xdN01-08 the member buttons (disabled,
  empty ones without a caption), 0xdN11.. their thumbnails; 0xdN22, the 'choose family button',
  covers the row and is what the player presses. 0xd0007 is the building's name, 0xd0008 its rents
  ("2.517 § a 2.833 §"). The mod reads a row's button as "name, Valor neto: value" (a free unit
  "Apartamento libre N"), the members as texts.
- The family bin's delete button: `cGZWinBtn` id 0xc, tooltip "Borrar", in the flat rect 0x100a;
  disabled until a family is chosen (its caption is drawn, so a disabled one had been read as a
  text: the mod reads a disabled shown caption as text only when it is not empty).

## Lot

- `cEdithObjectModule` (globals +0x78): +0x1a24/+0x1a28 `std::vector<cTSObject*>` by id - 1
  (slot 29, 0xa04281f0); +0x1a70 the family's Sims (cTSPerson interface at +752); slot 39 the
  selected Sim (first with flag 2), as that interface. Multi-tile parts are `cEdithMTObject`.
- `cTSObject` slots: 92 name (const char*, internal English), 33 -> {x, y} 16.16 tiles, 36 floor
  [Lua GetObjectName 0xa0566100, GetObjectLocation 0xa0566030]: 0 the terrain, 1 the ground floor
  of a house on a foundation (a patio set reads 0, the rooms 1). +0xa8 short SimAntics direction:
  0 faces -x, 2 +y, 4 +x, 6 -y (a dining set: each chair faces its table; +0x98 held the same on
  loaded objects but not on new ones). +0x238 -> OBJD resource: +0x20 GUID, +0x28 price, +0x52
  room flags, +0x54 function flags (buy categories, u16), +0xa8 s16[7] ratings (OBJD fields 82..88:
  hunger, comfort, hygiene, bladder, energy, fun, room; the data's u16 fields start at +4).
- Catalog name by GUID [Lua GetCatalogName 0xa0561640]: globals slot 24 (object folder) -> slot 14
  (guid) -> entry; entry slot 48 fills a `cIGZString*`; its slot 5 is the text. Internal objects'
  names start with `*`.
- Scene graph nodes (`nTSSG::cObject`, `cAnimatable`, `cLocomotable`, `cPerson`): +0x88 the lot
  object. The tools' object pick returns the node's 135-slot interface, at +324 / +432 / +860 /
  +912 by class. No pointer back from the object was found: the mod scans memory for a node
  whose +0x88 is the object (about 0.4 s) and caches it.
- Interaction menu builder 0xa0621f50 (thiscall(objectId, second)): the main toolbar calls it for
  message 0xC0 (handler 0xa061b99c) with the object in data 1, the second id in data 2.

- Object variables: shorts from `cTSObject + 0xa6` (1 the direction at +0xa8, 8 the flags at +0xb6, 11
  the id at +0xbc: read live on 665 objects). The global trees say what they mean: "Repair - X is
  Broken?" (0x207) tests 15 > 0; "Dirty - Set To Dirty" (0x265) and "Set To Clean" (0x2e0) write 39;
  "Clean - Interaction TEST" (0x125) offers cleaning from BCON 0x138 ("G - Cleaning Tuning") entry 7,
  200 (100 for neat Sims). 39 also holds how overgrown a shrub is (800 read live). Flags & 0x1c: a Sim
  walks over or through it (a rug 0x4, a door 0x2490, a staircase 0x90; a chair 0, a table 0x100).
  Messes are objects outside the catalog ("*..." names): Puddle, Puddle - Chocolate, Puddle - Rain, Ashes,
  Fire, Roaches, Trash - Trash Pile / Furniture Debris Pile / Electronic Debris Pile, Dirt Pile.
- Action queue: an icon (`cTSWinActionQueueIcon`, from the cIGZWin pointer) has its `cTSInteraction` at
  +0xfc, whose +0x0e is the short id of the object it is done with (slot 16 finds the object by it;
  read live: "Usar" gave the toilet). Short ids also at +0x0c (slot 17), +0x10 (slots 63-65),
  +0x12 (slots 61, 62); slot 73 gives the icon (+0x38, a definition GUID looked up in the object
  folder, cTSGlobals slot 24 = +0x70, and +0x3c handed to the face drawing when that definition
  is a person; the icon refresh 0xa07ade06). "Charlar" with the Social Bunny gave no Sim at +0x0e
  (2026-12-13): the mod takes any of the four that is another person (heard with a visitor's
  socials, "Saludar, con Josefina"). The person interface's slots 126 and 129 (Lua's
  getNumQueuedInteractions, getQueuedInteractionObjectId) read a deque at its +0x2a8 that was empty
  with an action running: not what the icons show.
- Camera: `nTSSG::cCameraLive` (vtable 0xa0dba6fc, three instances; the lot's has the most zoom steps,
  and it stays in use in buy and build mode, `cCameraBuild` stays at the origin). The path from the
  globals (2026-12-12, from the main toolbar's "Center on active Sim" 0xa061b36c): [0xa10cc458]
  (nTSSG::cTSSGSystem) +0xb4 (its slot 53) is the `cTSCameraControllerManager`; its +0x10 is a
  std::vector of 29 camera interfaces (live, build, neighborhood, Create a Sim's...), +0x1c the
  current one's index (slot 37 returns it); the first was the live camera's `cCameraLive@1192`
  interface. Before that `game::CameraView` scanned memory for the vtable (1.8 to 2.2 s, every
  lot load: the scan is only the fallback now). +0x2c float x, y, z (tiles;
  z up); +0x38 float x, y, z, w orientation, the view's direction being it turning +y: (2(xy - wz),
  1 - 2(x^2 + z^2), 2(yz + wx)), checked against the motion a zoom makes; +0x70 std::vector<float> zoom
  distances (70, 40, 25, 15, 8, 3); +0xe0 the distance it is going to. Keys Z and X; the accelerators have
  no key to turn it.
- Camera centring (disassembly 2026-11-07, verified live: `!camera 19 13 1` put the Contreras desk in
  the middle of the screen, `!camera 27 18` glided to the fridge): the live panel's "Center on active
  Sim" (command 0xaceca4ee, `cTSWinProcLivePanel` slot 3 0xa07786ed, branch 0xa07787a4) calls the main
  toolbar's slot 38 (0xa061b36c, thiscall(object)): the floor shown (toolbar slot 27), the follow node
  (controller slot 2, "root_trans"), the bone's world position, then event 0xbb661105 to the camera.
  The camera's events: E = camera + 0x4a0 (vbtable at +4: its +4 holds 0x49c, its +0x14 0x4c4, the
  controller interface at +0x4c8), bool thiscall E->vt[4](id, 0, event*) (0xa0358ba6 -> 0xa0b48110,
  synchronous), the event 16 bytes {vtable 0xa0db5e70 cVectorEvent<cVector<3,float>>, float x, y, z}
  in tiles. 0xbb661105 sets the target look-at (+0x178, clamped to the lot plus a margin) and the
  look-at (+0x16c) glides to it; 0xbb661106 copies every target to now (a jump). Both stop the
  following (controller slot 0 SetFollowing(false), a byte near +0x202, inferred); the toolbar's
  slots 40 (bool) and 41 (object, bool) turn it back on. The cleaner way to the instance than the
  vtable scan: `0xa0211da3()` (cTSSGSystem) -> vt[53]() -> vt[37]() (not used yet).

## Routing slots, containers, looks (disassembly 2026-11-07, checked live on the Contreras lot)

- A `cTSObject` keeps three std::vectors of slot interfaces: containment `+0x248`, routing `+0x254`,
  target `+0x260` (built by 0xa0531320 through the slot loader). Virtual slots (thiscall): 250
  0xa0533fe0 `int RoutingSlotCount()`, 251 0xa05309d0 `cITSRoutingSlot* (int i)`; 81 0xa05432f0
  `int (cTSSlot* base, bool)` the positions a slot has (a bone slot lists several bones), 83
  0xa0545cf0 `float3* (float3* out, cTSSlot* base, int index, float radius)` its offset from the
  object: a bone's place in the model (bone slots, `base + 0x18` bit 0x20000) or the SLOT's x, y.
  The slot object is the interface - 0x20. Interface: +4 standing, +8 sitting, +0x10 flags (bits
  0-7 the sides, bit 9 absolute), +0x14 snap target, +0x18/+0x1c/+0x20 min/max/optimal proximity
  (tiles), +0x28 facing. World position (route goals 0xa04e0f10): (a, b) = (-y, x) turned by the
  object's direction (0xa04e5e80, quarter turns: 2 (b, -a), 4 (-a, -b), 6 (-b, a)) plus the
  object's location; local +y is the front. Live: the fridge (facing north) gives one spot on the
  tile north of it; a desk eight spots around it (none flagged sitting); an office chair four.
  The SLOT resources (type 0x534C4F54, instance OBJD field 0x14) give no positions for bone slots
  (2230 of the base game's 2857 routing slots), so the game is asked live (`game::UseSpots`).
- `+0xaa` short: the object it stands on (a computer: its desk), 0 none; `+0xac` the slot index in
  it; object slot 71 returns the container. A Sim's helpers are contained by it and stand on its
  tile (read live 2026-12-13): "Head Slots Holder" (container the person), "PlumbBob" (container
  the head slots holder), "Emitter - Be Greeted", a held fork (the person). They are not walk
  through: the reach flood skips objects carried by a person on that tile.
- A door's parts (OBJD type 8) stand on both sides of its wall, each with the door's direction:
  the lead's tile minus its step is the other part; a further part's tile minus the step is the
  tile past the next wall (a west-facing door at 36,4: parts 36,4 and 37,4). Windows likewise.
- OBJD field 94 (offset 4 + 2 * 94 of the whole object's OBJD, a multi-tile part's master's): the
  catalog sub-sort within the function; surfaces read live: 1 counter, 2 dining table, 8 desk, 16
  coffee table (`game::ObjdField`, `!objd <id>` dumps fields 0-119).
- Person data: the person interface (object + 752) slot 10 0xa051aa40 `short (int index, int 1)`
  reads `iface + 0x356 + 2 * index` (object + 0x646); indices from the Lua PersonData table
  (ObjectScripts 0xFF10C589): 8 current outfit, 31 neighbor id, 58 age in days (<=1 baby, 2
  toddler, 3-15 child, 16-18 teen, 19-50 adult, young adult with 175 set, above elder: slot 22),
  65 gender (0 male), 81 body flags (bit 0 fat, bit 4 fit), 82 fatness, 186 species (0 human).
- Looks (Lua getOutfitProperty 0xa0566b20): the cTSNeighbor (neighbor manager slot 16 with
  (neighbor id, 1)) slot 44 0xa04b7fc0, `uint16 thiscall (uint16 outfit flag, uint16 property)`;
  the outfit flag from person data 8 (0xa023f55f: 0 everyday 1, 2 swimwear 8, 3 athletic 0x200, 4
  formal 0x20, 5 sleepwear 0x10, 11 underwear 0x40, 13 outerwear 0x1000...). Properties (Lua
  OutfitProperty 0xFFB4A6D8): 0 hair (2 black, 3 brown, 4 blond, 5 red, 6 grey, 7 dyed, 1
  custom), 1 skin (2 light ... 5 dark, 6 alien, 7 zombie), 2 eyes (2 green, 3 brown, 4 light
  blue, 5 dark blue, 6 grey, 7 alien), 3 facial hair, 4 glasses, 5 makeup, 6 full-face makeup, 7
  hat, 11 jewelry. Live: Carlos read grey hair, a hat (his red cap on screen), elder, fit. Words:
  CAS.package STR# 0x85 (genders, ages, "Tono de piel"), 0x87 (eye colours 12-16), 0x89 (outfits
  4-9, "Ropa" 2), 0x9b #2 outerwear; CAS_Shared 0xc8 #0 young adult; eCAS STR# 1 #72 baby, #23
  "Color de ojos"; UIText 0xe1 (turn-ons: hair phrases 14-19, glasses 9, facial hair 8, makeup
  10/11, hats 12, jewelry 13). Skin tones have no game words (mod strings).

## Job panel (cTSWinProcPanelJob, disassembly 2026-11-07)

- Seven step bars, windows 0x4bdeff01..07 (cooking, mechanical, charisma, body, logic, creativity,
  cleaning), 0..1000 in 10 steps, set by 0xa065a98d from person data {0x0a, 0x0c, 0x0b, 0x11, 0x12,
  0x0f, 0x09} (table 0xa0de5d50). The labels (16 px) overlap two bars (14 px rows): the mod pairs
  each with the bar it overlaps most (live: 7/1/6/9/2/4/1 matched the screen).
- The promotion mark: each bar's child 5 (a 9x16 bitmap) at x = (needed level - 1) tenths of the
  bar, hidden when nothing is needed or at the career's top; from the person interface slot +0xf8
  (`uint16 (int BCON instance)`: the career's BCON[instance][level + 1] in hundreds; 0x1004 cooking,
  0x1005 mechanical, 0x1007 charisma, 0x1006 body, 0x1009 logic, 0x1008 creativity, 0x100b
  cleaning; table 0xa0de5d6c). Friends: window 0xa8, captions 0x4c3cc65c (now) and 0x4c3cc65d
  ("( + N )"). Career data: GUID person data 0x5a << 16 | 0x59, level 0x39, performance 0x3f.
  Read live 2026-12-07: label 0x4c3cc65c is how many family friends the Sim has ("4"), 0x4c3cc65d
  how many more the next promotion needs ("( 1 )"), as the game's tooltip says. The performance
  bar is window 0xa7 "Performance Bar" (cTSWinProcGradientFillBar, -100..100) with a disabled
  "Rendimiento" button (0xc1fc419) over it.
- Simology's personality page (cTSWinProcPanelPersonality, message 0x287259f6 is a child
  button's click: 0x100d Sim Bio -> 0xa065cc1b, 0x100e Reputation -> 0xa065cd62). Each opens a
  popup (cTSWinProcSimBioPopup, UI 0x4906502c; cTSWinProcReputationDialog, UI 0xc11f0007) that
  did not show for the mod's press. Reputation: person data 228 (0xe4), named by Live.package
  STR# 0x333 entries 3..13 "name|threshold" (0xa0780bda). The bio: the neighbor's slot 53
  (+0xd4) fills a cRZString (the popup's update, 0xa0780682; slot 49 is the first name).
- Leftovers (FreeTime, read live 2026-12-07): "Guardar sobras" on a served dish's food makes a
  token of the lot's inventory, category "Leftovers" (Lua `MakeTokenLeftover`), GUID the dish's
  ("Food Dish - Serving Bowl" 0x4c32dfe0), no properties, +0x1c the category, +0x20 an id (0x1367)
  not found in the object. The fridge's "Coger sobras" opens `cTSWinProcGrabLeftoverDialog`
  ("Selecciona un plato"; +0x18 the Sim, +0x1c the fridge, +0x24 its cTSWinProcInventoryGrid:
  +0x160 cTSInventoryManager, +0x164 vector<u16> of the shown token indices). While it is up each
  stored dish stands off the lot with its food inside (container = the dish), made in the cells'
  order; they go away on Cancel. Dev `!offlot` lists objects off the lot with their container.
- Objects on a surface: a held object's container (+kContainer) is the surface while the tool
  holds it over one, 0 elsewhere; it then faces the surface's direction turned by the tool's
  rotation (computer at rotation 2: 0 on a table facing 0, 4 on a desk facing 4).

## The lot grid (world database; verified on the Contreras lot, 2026-11-01)

- The world service (`world::kServiceId`) hands out `nTSWorld::cWorldDB`'s `cIWorldDB` interface
  at +0x1c. Primary object fields: +0x24/+0x28/+0x2c origins (x, y 0; the level, below), +0x7c `cWorldTerrain`,
  +0x80 roof, +0x84 pool, +0x88 curved pool, +0x8c `cPartitionManager` (interface slot 39 returns
  it: the "room manager" whose slot 80 is RoomAt), +0x94 `c3DArray<cFloorPatternStorageTile>`,
  +0x98 rotations, +0xc0 `cStringMap<u16>` (pattern names), +0xc4 vertex layer.
- Floors: the array's +8 x count, +0xc y count, +0x10 levels, +0x14 data; entry
  `((level - lowest) * nx + x) * ny + y`, 8 bytes = the u16 pattern of each quarter (0 none), `level`
  as `LotObject::level` (the terrain's sidewalk and road are level 0; a pool's floor is level -1).
  On a 40x30 lot nx = 40, ny = 30, 6 levels. **`lowest` is the lot's own** (+0x2c; the game takes
  it off in 0xa0d13780, cIWorldDB slot 88 returns it): 0 on 340 of the game's 408 lots, -1 on the
  68 with something below the ground, as the Contreras lot has its pool (2026-12-24, read from the
  lots' packages: `cWorldDB` 0x49ff7d76, three first and three last indices; the floors are the
  `c3DArray` 0x2A51171B instance 0). An object's level has no such origin: the game takes a fixed 1
  off slot 36's (0xa07dcc50).
- Pattern names: the string map's +0x18 is a `std::map<u16, const char*>` (left +0, parent +4,
  right +8, is-nil +0xd, key +0x10, value +0x14): "sidewalk", "road_asphalt",
  "floor_plywoodfoundation", "floor_poolroundedlipblue", or a bought floor's GUID in hex
  ("8cc25f32"). Bought floors: `TSData\Res\Catalog\Patterns\catpatterns.bundle.package` of every
  pack, type 0xCCA8E925 property sets (XML): `guid` (decimal), `type` floor/wall, `surfacetype`
  (cpet, wood, wdeck, marble, lino, cment, gravel, grass), `subsort` (carpet, wood, tile, lino,
  stone, brick, poured, other); 647 floors, read in 16 ms (`game::FloorSurfaceType`).
- Walls: partition manager slot 40 (int layer) gives a layer; its slot 19 (Point* a, Point* b, 0,
  0, 0) -> bool tells whether a wall of that layer lies between two points (Point {float x, y; int
  level}; what Lua's IsWallBetweenPoints / IsLoadWallBetweenPoints call with layers 0 and 4). Edge
  signatures found by `!walls` (layers 0..7 as bits): walls `10011101` (0, 3, 4, 5, 7: 4 is
  load-bearing), the yard's fence `00000101` (5 blocks, 7 drawn; checked on a screenshot),
  railings upstairs `00110101` (2, 3, 5, 7), `00000100` once (5 only: left out).
- Terrain height: interface slot 64 (int x, int y) -> float at a corner (0 everywhere on the flat
  Contreras lot: slopes untested). Water: cdecl 0xa07e2400 (int tile[3] {x, y, 0}) said no on a pool
  (ponds, untested); a pool is found by its floor at level -1 ("floor_pool...").
- Stairs: objects whose internal name starts "Stair" ("Stair Modular - Deck - Hi Cutout"; types
  4 and 11 both occur).

## People, NPC roles, aspiration, attributes (2026-11-08)

- Person data (Lua PersonData table, ObjectScripts 0xFF10C589, its index/name pairs dumped to
  `re/persondata.txt`): 32 person type (0 family, 1 visitor, 2 the mail carrier read live), 34 greet
  status (0 not greeted: a visitor knocks, "CT - Knock on Door", and waits, "Controller - Visitor"
  0x7f92c86e "CT - Wait to be Greeted"; 1 greeted, set by "Social - Greet" and "Start Visiting"; 2
  leaving, goodbye/shoo), 155 NPC type, 160 aspiration score (-100..100, the live panel's
  "aspiration bar" gradient, read -44 = 28%), 161 named "Reward Points Spent (/10)" but the points
  the rewards panel shows (1010 = "10.100"), 162 raw score /10.
- Body temperature (Seasons, static analysis 2026-12-05, not yet read live): person data 20 (the
  Lua table's stale name "xxxi: Style ( Hot Date )"), -100 frozen to 100 heatstroke. The social
  worker controller (objects group 0x7f029114, BHAV 0x1002 "Function - Update": stack object's
  person data 20 against its BCON 0x1001 "Tuning" [8] 86, [9] 100, [10] -86, [11] -100) warns of a
  child too hot or too cold (attributes 6 / 7). The temperature object (group 0x7fbe21f6,
  "Process - Update Warmth" 0x1014) has BCON 0x101e "Tuning - Temperature Thresholds" 84, 29, 0,
  -29, -84, 0x101a "Distress Levels" 90, -90, 0x100b / 0x100d the failures (pass out at 100, freeze
  at -100). The data owner 0x13 of an expression is the stack object's person data, 0x1a a
  constant (data bit 0x4000 global, else BCON 0x1000 + data >> 7 of the object, index data & 0x7f).
  There is no temperature meter in the UI; the outdoor temperature is Lua's WeatherInfo
  getTemperature (0xa0568ab0).
- NPC types: the global BCON 0x132 "NPC Types" (77 entries, index -> type); behaviors compare
  person data 155 with constant data `0x4000 | 0x32 << 7 | index` (no labels shipped). Confirmed by
  the debug NPC generator (group 0x7fb55274: BCON 0x1002 "Create - NPC Type" 19, 16, 11, 4, 31, 9,
  5, 30, 2, 10, 12, 13, 20, 22, 23, 26, 21, 29 in threes, its STR# 0x12d "Maid, Handyman,
  Exterminator, Burglar, Ambulance Driver, Cop, Bus Driver, Social Worker, Bartender, Delivery
  Person, Firefighter, Gardener, Mail Carrier, Paper Delivery Person, Pizza Person, Repoman,
  Nanny, Register Clerk"; BCON 0x1008 36, 34, 37, 35, 18 = Chef, Host, DJ, Server, Gypsy) and by
  the type each "NPC - Template - <role> Function - Init" checks (1 bar bartender, 6 streaker, 14
  barista, 15 Grim Reaper, 24 professor, 33 Chinese delivery, 41 reporter, 42 stylist, 46 animal
  control, 47 obedience trainer, 48 masseuse, 49 bellhop, 50 pickpocket ("Villain"), 51 tour guide,
  55 hotel housekeeper, 56/70 food stand chef, 57 fire dancer, 58 witch doctor, 60 food judge, 64
  witch, 65 breakdancer, 68 landlord, 69 butler). Read live: the mail carrier 20, the taxi driver 5.
  Not named (one weak use only): 8 (cafeteria duty), 27/28 (cheerleader watch).
- Object attributes: int16 array at +0x88 (count int16 +0x8c; Lua GetObjectAttribute 0xa0573b60 ->
  slot 15 0xa052f0b0); semi attributes (named by the semi-global's STR# 0x100) at +0x90 (count
  +0x94; GetObjectSemiAttribute 0xa0573e60 -> slot 17 0xa0530a20). Pet food dishes ("Pet Food
  Dish...", PetFoodDishGlobals): semi attribute 0 food units (0, then 200 once filled), 2 dirty.
- Cars at the curb: the taxi is "Car - Prototype - 0,5" with catalog name "*Car - Service - Taxi
  (was Car -Prototype)" (an internal name), on the lot's street edge while its driver waits.
- Wants and fears panel (cTSWinProcPanelWantsAndFears): one button per want or fear, tooltip
  "Title|+500 Aspiraciones" (fears "-3.500"). The aspiration rewards panel
  (cTSWinProcAspirationRewardsCatalog) keeps its rewards elsewhere: each
  cTSWinProcAspirationRewardThumbnail (0x28 bytes) holds only its window, button and bitmap, the
  price as the overlay button's tooltip (names not found yet).
- Influence (University; static analysis 2026-12-08, the meter read live): person data 176 the
  bar's level, 177 minimum, 178 score. The live panel's "Influence Bar" (FlatRect) holds one
  "capacity N influence" bar per level, each with an "influence gradient fill". The popup
  (cTSWinProcInfluenceScorePopup, vtable 0xa0df81a0) names the Sim from Live.package STR# 0x9e
  [level * 2 + female] (level: the want simulator's slot 14 of the person; PD 176 read the same
  for Carlos and ana), says STR# 0x9f [9] at level 4, else the friends still needed (0x9f [5] / [6]:
  person slot 64, 0xa05191d0, global BCON 0x143 [PD176 + 1] minus a family count, minus the
  friend count, UI bridge slot 14 0xa061764a; not done). Score 0xa0496a20: max(PD178, PD177)
  clamped to a tuning maximum ((min(PD176, 4) + 1) * 15 without the callback). Read live: Carlos
  PD178 = 500, the bar 5 per cent.
- Lifetime aspiration (FreeTime; static analysis 2026-12-08, the meter read live): person data 216
  the score, 217 benefit points earned, 218 spent. The live panel's "LTA bar" (0xa0642e42) fills to
  PD216 * 100 / 30000; the popup (0xa075c460) takes the level L as the last of UIText.package STR#
  0x2c1 [0] "0,5000,...,30000" the score reaches, names it [2L + 1] and describes it [2L + 2]. Read
  live: ana 10030 = "Cutre salchichero", 33 per cent.
- Secondary aspiration (FreeTime; static analysis 2026-12-08, not seen live): 0xa054add0 returns
  it as a bit mask (0xffff none) from the Sim's inventory (`game::SimInventory`'s cTSInventory):
  the token of GUID 0x53d08989 (hidden: no "shown" flag), its first property (vector<uint16> at
  token +0x10). Person data 46 is primary | secondary; the game takes the primary as PD46 ^
  secondary. Bits: 1 Romance, 2 Family, 4 Fortune, 8 Power (unused), 0x10 Popularity, 0x20
  Knowledge, 0x40 Grow Up, 0x80 Pleasure, 0x100 Grilled Cheese; Live.package STR# 0x91 names (0-based)
  12, 8, 10, -, 9, 11, 13, 39, 40. The live panel's "Aspirations" box (0xa0643d7c) shows one of
  0xcd8b8b11..18, the primary's button; a press toggles the wants and fears panel (0xa063f599).
- Star signs (static analysis 2026-12-08): person data 70 (1 Aries .. 12 Pisces). The Simology
  page's button 0x1007 takes Live.package STR# 0x90 [sign - 1] as its tooltip, "Name|Description|
  0xab2025xx||0x4906500f" (the rich tooltip UI 0x4906500f). Create a Sim's sign buttons
  0xacdc0000 | sign have only the name (CAS.package STR# 0x8a); 0xa05ee643 shows two compatible and
  two incompatible signs, int16 pairs at 0xa10804e8 + sign * 8 and 0xa1080548 + sign * 8 (decoded in
  `StarSignDetail`, `nav/collect.cpp`).
- Needs' arrows (static analysis 2026-12-08): each need of the needs panel is a window with proc
  cTSWinProcMotiveBar (UI 0x4906500b): GZWinBMP children 3, 2, 1 the up arrows (3 nearest the
  meter), 4, 5, 6 the down ones, shown and hidden. Its tick (slot 24, 0xa0623f37, only while
  visible, every 500 ms of its stopwatch at +0x98) samples the motive (+0x70 the person, +0x28 the
  index) into the last 10 samples (+0x78, sum +0x90) and their rounded averages (+0x84, 10 kept);
  0xa0622c37 compares the newest average with the oldest: 1-2 one arrow, 3-4 two, 5+ three, the
  count at +0xb0 (-3..3). The mod repeats the computation for the selected Sim (`nav/live.cpp`).
- Relationships (static analysis 2026-12-08, read live on Carlos's page): each person is a
  cTSWinProcRelationshipThumbnail (UI 0x49065005, attach 0xa0660f5c; its UI bridge
  cITSUIBridgeRelationshipInfo at proc +0x90: +0x0c daily, +0x10 lifetime, +0x14 chemistry 0..7,
  +0x24 flags: bit 0 crush, 1 love, 2 engaged, 3 married, 4 friend, 5 best friend, 6 going steady,
  7 enemy, 9 pack, 10 master, 11 mine, 12 pet friend, 13 pet best friend; +0x28 the other's
  species, +0x2c bit 0 best friends forever, +0x30 family, +0x35 the other is female). The kind
  icons 0xa5 (crush), 0xa6 (friend), 0xa7 (married, engaged, going steady, love, first that
  applies), 0xa8 (best friends forever, best friend, enemy) are cells of one strip (0xa065fe1f),
  which writes the kind's name from Live.package STR# 0x84 into the window's caption as it shows
  it (a hidden one keeps a stale caption). Shown or hidden only: 0xab family; chemistry 0xc0 bad
  (levels 1-3), 0xc1 none (4), 0xc2 mild, 0xc3 medium, 0xc4 strong (5-7; Live STR# 0xd3 18, 15, 16,
  17); pets (all kinds hidden then): 0xc5 pack, 0xc6 master, 0xc7 family, 0xc8 pet friend, 0xcb
  mine, 0xcc enemy, 0xcd pet best friend (Live STR# 0xe9 6, 10, 14, 18, 20, 0), 0xc9 / 0xca the pet's
  gender (CAS STR# 0x85 0 / 1); 0xf0 "Enemies/rivals" while the float +0x1c > 0.001 (a fading
  strip), 0xfa "Contacts" while +0x20 > 0.001 (Nightlife's furious and contact, by Live STR# 0x84
  37 / 36: a guess). Game strings: a UI script's captionres index is 1-based, `GameString`'s 0-based.
- The aspiration meter's popup (cTSWinProcAspirationScorePopup slot 26, 0xa075a5be, UI
  0x4906502a; static analysis 2026-12-11): text 0xa003 Live STR# 0x91 [23] "%s's Aspiration Level
  is:", 0xa006 the moniker, Live STR# 0x9a adults (person 19..50 by person data 58), 0x9c teens
  (16..18), 0x9d elders (above 50), 0x9b children (2: base 1, 3..15: base 14), 13 entries an
  aspiration from base 1 Romance, 14 Family, 27 Popularity, 40 Fortune, 53 Knowledge, 66 Pleasure,
  79 Grilled Cheese (1-based: entry base - 1 + 2 * level + female), the level from the want
  simulator's slot 10, then " (Gold)" [37] or " (Platinum)" [38] by its slot 12 (50, 75); 0xa009
  [0x9f 7] "%s's Lifetime Want is:" with 0xa00c the want's name and 0xa00e its blurb (the
  simulator's slot 20 by neighbor id; instance slots 6 and 7), the section hidden when there is
  none. The string loader 0xa01d0e90 takes 1-based indices. game/addresses.h `want`.
- The mood meter: the live panel's "needs meter - collapsed" / "- expanded" (0x49064803 / 04), a
  cTSWinProcGradientFillBar -100..100 set up as the aspiration bar (0xa0641055); its hover popup
  cTSWinProcMoodPopup shows Live STR# 0x86 [14] "The Mood Meter", [12] its text, [13] the
  platinum bonus (a pet: 0xe8 [29]).
- A person's age tests (cITSPerson slots 40..45 on person data 58, with 186 = 0): 40 is 2, 41
  3..15, 42 16..18, 44 19..50, 45 above 50; slot 36 is male (data 65 = 0).
- The options panels: sliders are `cGZWinScrollbar2` (game/addresses.h `scrollbar`), the radio
  choices plain buttons under a heading (a text or a word-like button: "Sombras"). The sound
  panel (cTSWinProcOptionsPanelSound) saves the volumes to `Config/userProps.xml` (MusicVolume...)
  when the game quits.

## Multi-tile objects (verified 2026-11-01)

A multi-tile object (a table, a sofa, a 2-tile window, a door) is only its parts, `cEdithMTObject`
entries of the object module's by-id vector, named "<internal name> - col,row". Every part's +0x2f4
points at the lead part's interface at +0x2f0 (the lead is the "- 0,0" part), +0x2f8 chains the
parts. The part's OBJD is the part's own (GUID with an internal "*..." catalog name, no categories);
the whole object's is its selector's master's: object +0x240 `cTSObjectSelector` -> +0x68 master
selector -> +0x60 OBJD (GUID, price, categories, room flags). OBJD +0x1a is the part's sub index
(column << 8 | row; row 0 stands in front of a door's or window's wall). A lead placed since the
lot loaded holds 0 in its own +0x2f4 (its parts point at it) until the lot loads again (read live
2026-11-08: a bought bed's lead 425 held 0, its parts 464 and 465 pointed at it).

## Buy mode

OBJD field 94 (the function's sub-sort), read live 2026-12-12 on the Contreras lot's objects:
plumbing (0x10) 1 toilet, 2 shower or bath, 4 sink, 8 hot tub; appliances (4) 1 cooking, 2 fridge,
4 small (microwave); comfort (1) 8 beds; electronics (8) 8 misc (the wall phone and a burglar alarm
both). Internal names (`LotObject.name`, English): "Toilet - Cheap", "Fridge - Cheap",
"Phone - Base - Wall" with "Phone - Handset", "Bed - Double - Heart - 0, 2 - Lead",
"Alarm - Burglar - Sims 2".

- The main toolbar (`cTSMainToolbar`, system service 0xe92db716, iid 1 gives its +4 interface):
  +0x74 the UI mode (`cTSUIModeLive` / `cTSUIModeBuy` / ...), +0x90 the `cTSUserToolHandler` (its
  interface at +8), whose +0x28 is the current user tool. The object tool is replaced when a
  catalog product is pressed: read it there each time.
- Catalog: `cTSWinProcCatalog` (+0x10 vector of thumbnail windows and procs; +0x11c..+0x128 the
  previous/next page buttons) holds `cTSWinProcCatalogThumbnail` windows; a thumbnail proc +0x14
  -> `cTSProductObject` interface (+0x10c into the object). The product: cRZStrings (vtable, then
  std::string) at +0x0c internal name, +0x2c catalog name, +0x4c description; +0xac price;
  +0xfc `cTSObjectSelector`, whose +0x60 is the OBJD resource. The thumbnail's button (child id 3)
  has the price as tooltip. While a product or lot object is held, `cTSWinProcSellPanel` (the sell
  button, with the game's "click or press Delete to sell for ..." text) replaces the buy panel.
- `cTSUserToolObject` (the buy mode hand and placement tool): +0x50 u8 the last pick is on the
  lot; +0x54 float x, y, int level: the last pick; +0x60 u8 a pick is stored; +0x80 float x, y,
  int level: where the held object stands (tile centres); +0xa0 int rotation (steps of 2, not
  wrapped; the game's , and . add -2 / +2; the object faces (2 - rotation) mod 8); +0xa4 the last
  held GUID; +0xd0 the held object's scene node. 0xa067be89 (thiscall) is "holding", 0xa067cb69
  the held cTSObject. **Writing +0xa0 does not turn the held object** (2026-12-12: a chair said
  "facing west" went down facing south): the turn message 0xacb3a629 (handler 0xa067c600) adds the
  step to +0xa0 (C-style % 8) and calls slot 75 (0xa0682893), which takes the object's direction
  ((10 - var) mod 8 of the object's +0xa8 through 0xa07dcde0), adds the step and passes it to slot
  74 (0xa0681513, thiscall bool (int* direction): the object turns, then a rotate sound). The mod
  writes +0xa0 and calls slot 74 itself (`game::SetHeldRotation`). On a surface the game sets the
  object's direction to (surface + 2 - rotation) mod 8 at each move; a picked-up lot object keeps
  its own direction while +0xa0 holds the tool's last one, so the mod syncs +0xa0 from the object.
  A lot object's scene node (for the object pick): [object +0x78] +4 is an interface of it (a
  cAnimatable's at +0x1a8, a cObject's at +0x13c); its complete object holds the object at +0x88
  (read live 2026-12-12 on a computer, a counter and a table; it replaced a 1.5 s memory scan). Mouse messages reach the tool's dispatcher 0xa078dc91: 3 move (slot 42 pick, then
  slot 45 move: the held object goes to the pick and is judged, slot 71; the verdict tints it
  through slot 86), 4 down, 5 up, 6 the cursor left the view (slot 48 clears +0x50).
- Placement errors (static analysis 2026-11-10, read live on the Contreras lot: a loveseat against
  a wall gave code 0x8 kind 0, "No puede cruzarse con la pared"): tool +0x118 is a `std::set` of
  errors (+0x118 the head node, +0x11c the count) that the judge (slot 71, 0xa06815d7) empties
  (0xa07f0ad0) and its checks 0xa07983e6 (slot / surface) and 0xa0798558 (ground) refill on every
  check; an error is built by 0xa07eff40 (thiscall (int code, pos)) and added by 0xa07f0720. A
  node: +0 left, +4 parent, +8 right, +0xc colour, +0xd is-head, value at +0x10: int code, float
  pos[3], `cTSObject*` (+0x20, may be 0), int kind (+0x24). The comparator 0xa07f0660 sorts by a
  weight per kind, then code, then position; the first node (the head's left) is the one the game
  shows, on a click only (slot 76 0xa068033f -> 0xa078e94f, 3 s in the world, with the error
  sound [0xa10de540]). Its text: 0xa07f0c00, thiscall bool (value*, cIGZString** out) (release
  the string by its slot 2; text slot 5, length slot 7): kind 0 the game's own (UIText.package
  STR# 0x89 entry idx - 1, idx = 0xa041ad10(code), cdecl; -1 none), kind 1 the object's own
  (STR# 0x98 of its group), kind 2 the list of places it may go. Two early exits of the judge
  leave the set as it was (no held object; the +0x3e branch adds only 0xa7). The full code table
  (codes 0..0xa7 to their strings, English and Spanish) was made by a research pass:
  0x07 "Must be against wall", 0x08 "Can't intersect wall", 0x0c "Can't intersect other objects"
  (the usual one), 0x0a / 0x0b outside / inside, 0x12 slope, 0x13 needs support, 0x19 and others
  the "must be placed on one of these" list.
- Multi-tile parts (read live 2026-11-10 with `!parts` on a double bed facing north): a part's
  OBJD sub index is (column << 8) | row, the internal name's "column, row"; row 0 is the front
  row, columns go toward the object's left, and the lead is any part (the bed's "0, 2 - Lead").
  A part's tile is the lead's moved back a tile a row and left a tile a column from the lead's
  own. A held object stands nowhere on the lot (its parts are on no tile), so the mod computes
  its tiles from these offsets (`game::HeldFootprint`).
- The object folder (cTSGlobals slot 24, the interface the catalog names use) keeps every loaded
  object definition as a `cTSObjectSelector`: a vector at +0x50 and another through [+0x6c]
  (begin, end; its slot 13 0xa04d3570 reads both by index, valid while +0xc is set; 12970
  definitions in the Contreras game). Its slot 22 (0xa04d3450) finds a part's master: the
  selector of the same resource file (selector +0x90, its slot 66) whose OBJD has the same field
  10 (MasterID, +0x18) and is a master. A product's size is its group's sub index span
  (`game::ProductSize`: 1268 multi-tile groups; sofas said "2 por 1", "3 por 1 casillas").

## Light (static analysis 2026-11-10, read live on the Contreras lot)

- The scene graph system `nTSSG::cTSSGSystem` ([0xa10cc458], also [0xa10cc29c]; filled lazily;
  framework service 0x9a353ce8, iid 0xfa353cdb) keeps the lighting manager
  `nTSSG::cLightingManager` (vtable 0xa0db5e90) at +0xa4 (its slot 49), the light map manager at
  +0xa0 (= lm +0x24, `nTSSG::cLightMapManager`).
- lm slot 34 (0xa02ded50): thiscall float (const Spot* {float x, y; int level}), the level as
  RoomAt's: one pixel of that floor's light map through `cLightMapManager` slot 16, as
  0.30 R + 0.59 G + 0.11 B. The environment score (`cTSEnvironmentScoreManager` slot 8,
  0xa045a930; cTSGlobals +0x50) reads it at a Sim through the Sim's illumination data source
  (iid 0x0df8ec21, cTSObject slot 184) and scores t = clamp((L - min) / (max - min), 0, 1),
  score += (t - 1) x fraction x 100; tuning at env +0x14 fraction 0.2, +0x18 min 0.55, +0x1c
  max 0.9 (set by slot 7, overridable by the tuning "envscore minimum illumination level"...).
- Read live at 13:01: a windowless bathroom 0.43 (luz 0 %), the bedroom 0.62 (20 %), another
  room 0.68 (37 %); outdoors 0.07, so the light map is the rooms' and daylight is not in it: the
  mod leaves outdoors out.
- lm slot 35 (0xa02e0320): thiscall float (short lightRoomId): a light room's six RGB triples at
  [lm+0x1f4] + id x 0x8c, averaged; room 0 reads the time of day's light ([lm+0x98] +
  [lm+0xd0] x 0x214, RGB at +0x24.., intensity +0x30). Light rooms are partition type 0 (the
  room manager's slot 80 with type 0; the mod's rooms are type 2). **Light room 0 is the open
  air** (read live 2026-12-12 with `!probe`: an open yard and a fenced one, room 14, both 0; a
  foundation's porch 0; the kitchen 2, a bathroom 5, an upstairs study 9): `game::RoomOfType(x, y,
  level, 0)` tells a room under a roof from a fenced yard (the house overview's indoor rooms,
  rooms' light, a roofed room never named "Exterior"). The ground under a foundation is a room of
  its own for the game (walled in by the foundation, no floor): the house overview leaves out a
  ground room all under an upper floor with no door and nothing in it.
- Outdoors (room 0, or light room 0) the light map at the tile carries the daylight with the lamps
  around it (read live 2026-12-12 at world level 0: 1.04 at 13:35, 0.37 at 23:00, 0.67 in a palm's
  shade; at level 1 over a yard, where nothing is built, it reads 0). Slot 35 for light room 0
  read 0.264 at 13:35 and 0.077 at 23:00 (dark either way against the Room thresholds): the mod
  scores the open air's tiles by their light map (`world::RoomLight`).

## Rewards catalogs (static analysis 2026-11-10, not yet seen live)

- `cTSWinProcAspirationRewardsCatalog` (vtable 0xa0de6c64) and `cTSWinProcCareerRewardsCatalog`
  (0xa0de6e28), both `cTSWinProcGrid`s: +0x164 / +0x168 a std::vector of product interfaces (as a
  buy thumbnail's +0x14), filled by 0xa066a618 from cTSGlobals +0x40's products whose OBJD
  function flags have 0x400; +0x170 the selected index; +0x180 the description popup; +0x10 the
  grid's cells. A cell's proc (`cTSWinProc*RewardThumbnail`, 0x28 bytes) keeps its item's index
  into the vector at +0x20 (pages included). Cell layout: UI script 0x49064805 (0xa001 the
  button, 0xa002 thumbnail, 0xa003 the price's overlay). Affordable: price <= the Sim's points
  (0xa0669d24; person data 161 x 10).
- Career rewards (static analysis 2026-11-10): the catalog lists every career's rewards (OBJD
  function flags 0x800, fill 0xa066a71b); the cell's 0xa001 button is enabled when the Sim has
  unlocked the reward (cdecl bool 0xa0778103(product), the neighbor's unlocked set, which the cheat
  `unlockCareerRewards` fills). The career: OBJD fields 52-53 (`objd + 0x6c`, u32) are its
  JobData object's GUID, whose catalog name is the career's ("Medicina"); checked on all 25
  rewards in the data. The mod: "profesión: Medicina, bloqueada". Not yet seen live.
- FreeTime's lifetime aspiration benefits (static analysis 2026-11-10, not yet seen live): the
  aspiration rewards' button 0xe0000000 (points left, PD 217 - PD 218 > 0) / 0xe0000001 opens
  `cTSWinProcLTARewards` (UI 0x0bb40008) modally, from inside the press (DoModalWin). Columns
  0xab01..0xab04 (motives, work, primary, secondary aspiration), 0xab07 the points left, 0xa6002
  Accept, 0xa6003 Cancel. Cells (UI 0x0bb40016) have id track << 16 | level; their visible button
  is 0x10000000 | that, enabled when it can be chosen; marks 0xaa11 owned, 0xaa10 chosen, 0xaa0b
  locked. A press only marks it (0xa0787650, points at +0x6c); Accept (0xa0786387) runs "CT -
  GiveBenefits" and sets PD 218. Names: "Controller - LTA Superpowers" (group 0x7ffa8f9f) STR#
  0x95, row r - 1 "Name|Description", r from 0xa0787345 with BCON 0x1019 = [7,8,1,5,2,0,0,3,0,4,6]
  (tracks 1-2: BCON[track-1] * 4 + level; 3: BCON[primary+2] * 4 + level; 4: level 1 is 37 without
  a secondary aspiration, else 38 + BCON[secondary+2], levels 2-4 BCON[secondary+2] * 4 + level - 1;
  the proc's +0xb8 primary, +0xba secondary). The hover popup `cTSWinProcLTARewardPopup` (UI
  0xabba4022) opens through a message filter on mouse-enter, not the mod's slot 161 (hypothesis).
- The inventory page (static analysis 2026-11-10, the panel `cTSWinProcPanelRewards` +0x20 tab 3):
  `cTSWinProcInventoryNew`, +0x17a the Sim's object id, +0x18c its cTSInventoryManager, +0x180 a
  vector of 16-byte stacks (+4/+8 a vector<int> of token indices). The Sim's inventory: the object's
  interface 0x5a69d3d5, slot 146; tokens +0x14/+0x18, a token's GUID +8, u16 flags +0xc (shown: 1
  set, 2 and 4 clear). Read live on Carlos: empty. Taking one out: addresses.h `inventory_pick`
  (reward mode, `cTSUserToolInventoryObject` subclassing the object tool). Read live 2026-12-07 on
  the tester's save: +0x180/+0x184 the stacks (stack 0 tokens [22], stack 1 [91, 95]); each cell
  is a child window with proc `cTSWinProcInventoryThumbnailNew` and id = its stack's index, its
  "overlay button" 0xa003 tooltip the item's name. +0x190 / +0x194 are null until a cell is
  clicked (slot 40, 0xa0670201, builds them); 0xa066ab33 (slot 58 of the interface the page gets
  through 0xd25193b6, called on message 0x98 after an item is put down) reads [+0x194]+8 at
  0xa066ad47: null when the hand-over was called without the click (the tester's crash). Once
  the item is down the page selects the next stack and the hand holds it.
- Memories (static analysis 2026-11-15, not yet seen live): the Simology page's
  `cTSWinProcPanelMemories` (a cTSWinProcGrid; cells in the FlatRects 0x1006 / 0x2006 of UI
  0x49064820's "memories sub") keeps at +0x174/+0x178 a vector of `cITSMemoryInstance*` (the
  `cTSMemoryInstance` + 8), +0x180 the selected index; each cell is UI 0x4906500a with the proc
  `cTSWinProcMemoryThumbnail` (complete +0xc the item's index, +0x10 the cell, +0x14 the button
  0xd, +0x18 the image 0xc). Its SetItem (0xa0788e1c) puts the memory's name (instance slot 14,
  std::string at instance +0x2c) in the button's tooltip and shows child 0xb ("green bg") when the
  instance's slot 10 (byte +0x28) is set, else child 0xa ("red bg"): **good or bad**. The instance
  is filled (0xa0557730) from a 0x1c-byte record of the person (+0x8ac/+0x8b0, rebuilt by
  0xa0523970 from the Sim's inventory tokens with flag 2 and more than 11 properties: [0] the
  token's GUID, [1] properties 6 << 16 | 5, [2] property 0, [3] 10, [4] 7, [5] 8, [6] 11): property
  0 = 4, 5 or 6 clears +0x28 (bad, and sets +0x29), anything else sets it (good). The mod reads
  which background child is visible (`Memory` in `nav/collect.cpp`).

## Build mode

- The dragged build tools (`cTSUserToolWall` for walls, fences and rooms, `cTSUserToolFloorPattern`,
  `cTSUserToolDeckFoundation`, `cTSUserToolCurvedPool`) share the object tool's dispatcher (slot 8,
  0xa078dc91: thiscall (int buttons, int message, int pos[2], bool handled); buttons 1 = left, checked
  on a down against the tool's +0x20). Messages: 3 move, 4 down, 5 up. The first pick goes through
  slot 31; once a pick is stored the tools use slot 32 (0xa078d6f0, the pick at a fixed level):
  both must answer for a drag. The wall tool rounds a pick to the nearest corner (0xa07dd870), keeps
  the drag start at +0x84 and the end at +0x110 (floats x, y, int level), +0x78 its mode (0 wall; 1
  is set while Ctrl is held: removal), +0x11c "dragging". Its handlers: slot 55 position, 56 down,
  58 drag, 57 up (the up builds). A real drag spans frames: the mod sends one message per tick.
- Pick levels: 0 is the terrain, 1 the floor of a house on a foundation (the same numbers as the
  objects' level).
- Every catalog product derives from `cTSProduct` (the complete object through RTTI; interface
  offsets differ: `cTSProductObject` +0x10c, `cTSProductWall` +360...): +0x30 name, +0x50
  description (std::strings behind cRZString vtables), +0xac price.

## Neighborhood tools

- Choosing a family in the family bin makes `cTSUserToolNeighborhoodMoveIn` the toolbar's tool (the
  same `cTSMainToolbar` handler as on lots). Its dispatcher (slot 8, 0xa079a1d5, thiscall (0,
  message, int pos[2])) handles 3/4/5 only while the Windows cursor shows (`cRZCursorManager`
  slot 16 asks `GetCursorInfo`); on a down it asks slot 24 (0xa079a5a4: thiscall (int pos[2], int*
  lot, cIGZString* name) -> bool, a ray against the scene's "LotData"/"LotId" nodes) for the lot,
  then asks "move the family here, cost ..." in a `cTSWinPictureDialog` that runs its loop inside
  the call.
- The lot info dialog (`Show(lot, family, mode)`, 0xa07b7b27) keeps mode +0x54, family +0x58, lot
  +0x5c; it offers no move-in button ("select a family to move in").
- Cheats: `familyFunds <surname> <amount>` works in the neighborhood.

## Create a Sim

- No panel procs: containers keep design-time English captions ('Name / Genetics Step 1', 'Age',
  'Gender', 'full wizard', 'TAE Aspirations', 'Zodiac', 'CAS PUC', 'CreateSim Controls').
- Heads, hair, clothes: `cGZWinGrid` cells of buttons captioned with resource keys
  ('ac598eac-7f61f940-1': type-group-instance in hex). The game has no names for them; the key's
  property set says what it is (`game::CasPropertySet`, the Catalog\Skins and Catalog\Bins packages
  of every pack, binary CPF 0xCBE750E0: u16 version, u32 count, then type, name, value; value types
  0x0B8BEA18 string, 0xEB61E4F7 uint, 0x0C264712 int, 0xABC78708 float, 0xCBA908E1 bool; some are
  XML). Types: 0xAC598EAC face templates (the heads grid: `haircolor`, `eyecolor`, `skincolor`),
  0xEBCF3E27 "skin" sets (`name` "afhairshortgel_black", `outfit` 1 hair 2 face 4 top 8 body 0x10
  bottom, `hairtone`, `category`, `age`, `gender`), 0x2C1FD8A1 texture overlays (`subtype` 0 beard,
  1 eyebrows, 2 lipstick, 3 eye colour, 4 costume makeup, 6 blush, 7 eyeshadow), 0x0C1FE246 mesh
  overlays (5 glasses, 8 jewelry), 0x8C93E35C face archetypes. Hair tones are GUIDs
  0000000n-0000-...: 1 black, 2 brown, 3 blond, 4 red, 5 grey, 6 other; skin tones 1 light,
  2 medium, 3 medium dark, 4 dark; eye colours are the overlays' families: 32dee745 dark brown,
  2d6839c5 dark blue, 0758508c grey, 51c4a750 green, e43f3360 light blue (CAS STR# 0x87 12-16).
  Internal names: age (a c t y e p b u) and gender (f m u), the part, the style, then "_colour";
  `tools/cas_words.tsv` lists the sub-words the mod speaks. 0x0C93E3DE face modifiers: `name`
  ("Eyes Up Down", `tools/cas_modifiers.tsv`), `groupindex` (0 face, 1 brow, 2 eyes, 3 nose,
  4 mouth, 5 jaw; pets' up to 9), `negativelimit`/`positivelimit` -1.5..1.5, `image0id`/`image1id`
  (the two ends' pictures). Archetypes' names are codes ("afarchcaus_caus").
- Face page (UI 0xcb980e82): parts are `GZWinFlatRect`s captioned 'Hair', 'Full Face', 'Eye',
  'Brow', 'Nose', 'Mouth', with the heading text (captionres 0x7f549c7f) beside an "archetype
  component" grid (cells UI 0xcb980e51: a button and a hidden `GZWinSlider` "inc. slider") and a
  "modifier component" grid (cells UI 0xcb980e52: two buttons, a `GZWinSlider`); the eye page adds
  "eye color overlays component". Step 1 (UI 0xcb980e81): skin swatches captioned with tone ids
  0000000n-0000-... and tooltip "Skin Tone".
- Face archetypes (static, verified 2026-12-02; `tools/cas_archetypes.py` describes them into
  `tools/cas_archetypes.tsv`): an archetype's or modifier's 3IDR (0xAC506764, same group and
  instance; version 2 refs are type, group, instance, instance_hi) points at a SHPE in
  `Base\TSData\Res\Sims3D\CASFace.package` (lycans and bigfoot: EP4 / EP6 `TSData\Res\3D`), which
  names its GMND "afArchCaus_tslocator_gmnd"; the GMDC has the same name with "_gmdc". GMDC v4:
  elements (u32 vertex count, identity, repetition, block format, set format, byte length, data,
  u32 + u16 items), then links (u32 + u16 element indices, u32 vertex count, u32 active, three
  alias lists u32 + u16): each link is one vertex list. 0x5B830781 positions, 0xBB8307AB UVs;
  x left-right, +y forward, z up. The face is a 464-vertex skin shared by every human age (adults
  add 57 teeth vertices; the order differs between meshes: match by UV). Modifier meshes
  ("uuModNoseNarrWide", adult, unisex) are the face at the slider's first-named end; the
  per-vertex median of all of them is the plain face. Neutral faces (0x6C93B566 "afFace") point
  at `afFace_tslocator_gmdc` in `Sims03.package` (521 vertices, af 571). Lycan and bigfoot
  archetype meshes link positions without UVs (463 vertices): no vertex match. The face page's
  grids: kCAFArchetypeRegionMask "" (whole face), "brow", "eyes;cheekbones", "nose",
  "mouth;cheek", "jaw"; bins archetypes_0face ... archetypes_5chin.
- Face templates (the heads grid, static, verified 2026-12-07; `tools/cas_heads.py` writes
  `nav/cas_heads_data.h`): only in Base, EP1 and EP2 `Catalog\Bins\globalcatbin.bundle.package`
  (416 human ones), everything in the template's own group. The CPF's `lk<n>` / `ls<n>` /
  `le<n>_<k>` are part keys (0x10000 | outfit bit: 1 hair, 2 face, 8 body; 0x800000 | bit the
  CASIE_ naked defaults), counts and indices into the 3IDR: 0xE519C933 nodes and 0xEBCF3E27
  skins (the catalogue hair style, the template's own face skin instance 1, and 2 when it wears a
  mesh accessory). **No archetype or modifier refs, no weights: the face is baked** in a GMDC
  "#0x<group>!age<n>_0_gmdc" (the 464-vertex skin, 521 with teeth; matched by UV like the
  archetypes; its GMND names the stock face "afFace", which gives age and gender). Other GMNDs are
  mesh accessories ("amAccessoryEyeglassesThinRims", "amFaceMustacheHandlebar"). The face TXMT
  (0x49596978) lists the textures composited (skin, eyes, overlays) and "cafOverlay<n>%<family>,":
  eyebrows first, then eye colour, lipstick, blush, eyeshadow, beard or stubble.
- Personality: `cTSWinProcStepFillBar` procs ('nice', 'playful', 'active', 'outgoing', 'sloppy
  neat', 'total'): +0x6c value (100 a point), +0x74 max (1000), +0x80 steps (10); the proc's +8
  interface slot 8 is SetValue(value, notify, 0) (what its step message calls); the 'total' bar's
  value is the points left, updated a moment later. The traits' names are `cTSWinTextLabel`s on
  the bar's row.
- Buttons: bit 0 of the flags is "on". Options (No/Si, sizes) 0x604/0x605; check boxes 0x6d4;
  plain buttons 0x780/0x781 (a chosen aspiration or star sign is 0x781 among 0x780s; Accept and
  Cancel are 0x781 at times too); mode buttons 0x580/0x581; a lone dialog button can be 0x605.
- Text fields show their prompt as their text ("Ponle un nombre"); the first key replaces it.
- Turn-ons (Nightlife): three unnamed slot buttons under the texts "Me pone" / "Me corta"; each opens
  a modal list ("Haz una selección") of traits.
- Turn-on slots (static analysis 2026-12-05): each slot window (0x8001, 0x9001 turn-ons, 0xa001
  the turn-off; the same ids in the growing-up dialog 0xcc16a49e and the ReNuYuSenso dialog
  0xcafe0045) has the proc `cTSWinProcTurnOnOffThumbnail` (+0x18 the slot, +0x1c its button,
  +0x20 / +0x24 the icon). Its SetItem (0xa06dd042) puts the trait's name in the button's tooltip
  (slot 0x8c). The Sim panel's Chemistry page (UI 0x49064820 "chemistry sub") has three cells
  0x1001 + i (`cTSWinProcChemistryThumbnail`, +0xc the cell, +0x10 the button 5 with the tooltip,
  +0x14 the icon 6; SetItem 0xa0789a85 hides an empty cell): 0x1001 and 0x1002 on a green
  background under "My Turn-Ons", 0x1003 on a red one under "My Turn-Off". The mod takes the
  heading above whose middle is nearest the cell's. **Seen live (2026-12-05): no cell holds a
  proc** (the thumbnails are kept by their panels), so the mod knows the cells by these ids.
- Pets' personality on the Petology page (UI 0xfeed2008 "simstat sub", `cTSWinProcPanelTraits`,
  also the adoption dialog 0xfeed8005): five rows 0x1000-0x1004, each a GZWinGen with BMPs 1, 2, 3
  (marks) between two `cTSWinTextLabel` trait names (Genio / Bobo, Hiperactivo / Perezoso...).
  0xa07c6c61 (and 0xa07c6bb6 for the dialog) reads the pet's person data 199 bitfield: for pair i
  it shows mark 1 when bit 2i is set (the left trait), 3 when bit 2i+1 is set (the right one),
  2 for neither (between). The zodiac button 0x1007 carries the star sign in its tooltip.
- Face sliders (static analysis 2026-12-07 of the `.text` decrypted from the installed exe's
  SteamStub header, v3.1: header at the entry point - 0xf0, XOR-chained; AES-256 key +0x58, IV
  +0x78 (decrypted in ECB), the 16 stolen bytes +0x88 put before `.text`, then CBC. **Not yet seen
  live.**)
  - `cGZWinSlider` (vtable 0xa0e5734c; `cIGZWinSlider` iid 0x21325207 at +0xf8, vtable 0xa0e5761c):
    window +0x100 min, +0x104 max (ints), +0x108 position (float 0..1), +0x12c a re-entry byte
    (not a proc). Interface slots: 4 GetValue 0xa0957fa3 ((max - min) * pos + 0.5, + min),
    5 SetValue(int) 0xa0958268 (clamps, redraws, sends {3, 0x887113a3, id, 0} to window +0x5c
    through window slot 166 -> the target's slot 3, at once), 6/7 Set/GetMin, 8/9 Set/GetMax.
    Window slot 178 0xa09581da sets the position (float) the same way; slot 157 (mouse up)
    0xa0957e90 sets it, then sends 0x887113a4 (released).
  - Fine adjustments (UI 0xcb980e52 "kModifierThumbnailScript", made by 0xa05f805f, called from
    0xa05f7e59): the cell's caption (and its buttons') is the modifier's key; child 3 the slider,
    min -100 max 100; children 1 and 2 the end buttons (swapped when the modifier is "Reversed in
    UI", page +0x329), each with the tooltip of its end's catalog name (0xa074e83d, when it has
    one). The value maps the adjustment's float through 0xa074c358: each side scaled apart
    (v / pos-limit * 100, v / neg-limit * -100), so **0 is always the face as shaped**; limits
    default -1.5 / 1.5 (page +0x298 / +0x29c) unless the modifier gives them. The page's handler
    0xa05f84f5: 0x887113a3 -> 0xa05f88e7 (+0x328 = 0, reads the slider into +0x2a0..+0x2a8, the
    adjustment's value into entry +0x18), 0x887113a4 -> +0x328 = 1 and its +0x184 object's slots
    0x3c(1), 0x48(1). The end buttons (0xa05f85c8, flags 0x10000 / 0x100000) add -0.15 / +0.15
    to the adjustment and call SetValue (10 of 100 on a -1.5..1.5 one).
  - Ready-made shapes (UI 0xcb980e51 "kArchetypeThumbnailScript", 0xa05f50ec): child 3 the hidden
    "inc. slider", 0..100, the shape's weight 0..1 (0xa0624359, linear). A click on the shape
    (0xa05f5664) aims at its weight + 0.1 (0xa0da74f0) and animates (+0x2f0 = 1); the page's
    0x887113a3 (handler 0xa05f55b0 -> 0xa05f604e) takes the slider's value as the target
    (+0x2bc), animating when the cell id has the bits 0x77000000.
  - The mod (`game::Slider` / `SetSlider`, `nav/collect.cpp` Grid): an adjustment cell is one
    slider item in place of its end buttons ("Écartement des yeux, glissière, plus 30 sur 100");
    a shape's button says its weight when above 0 ("40 pour cent") and Left/Right set its slider.
    SetSlider calls SetValue then sends the release, as a drag does. To check live: the value
    read matches the screen, the face changes and stays (the release), Shift steps, a shape's
    hidden slider follows its clicks and moving it reshapes the face; Create a Pet's cells.
  - Seen live 2026-12-12 (an adult's forehead): the slider reads one less after the game rebuilds
    the page (set 45, read 44): the mod keeps the last value it set for that adjustment and reads
    it while the slider is within one of it (`RememberFaceSlider` / `FaceSliderReading`).
- Create a Pet's words (CAS.package STR# 0x97, Spanish): 0 large dog, 1 small dog, 2 cat, 69 male,
  70 female, 80 puppy, 81 elder, 82 adult, 84 kitten; `world::LookWords` names a pet by species
  (person data 186: 1 large dog, 2 small dog, 3 cat, SimPE's order, not yet seen live), age and sex.

## List boxes

- `cTSWinListBox` (complete object; `cIGZWin` at +4): +0xfc `std::vector<cWinListBoxRow*>` all rows in
  order (5 shown at a time in the travel dialog), +0x13c `std::vector<int>` the selected indices.
  A row (`cWinListBoxRow`, a window) +0xf8 is a vector of 0x68-byte cells: +0x04 the drawn text
  (cut with "..."), +0x24 the whole text (std::strings behind cRZString vtables), +0x44 a data
  object (`cTSLotInfo` in the travel dialog). A press on a row selects it, scrolled out of view too.

## Build mode: wallpaper and the floor tool's pick (static analysis, then used live on the Contreras lot, 2026-12-12)

- The wall side under the cursor: `cTSUserToolBase` slot 34 (0xa078db93, thiscall `(sx, sy,
  WallSide* out, int* kind) -> bool`, ret 0x10; it forwards to the picker at +4), `WallSide =
  {float x0, y0; int level0; float x1, y1; int level1}`: the side's two corners, whole numbers. The
  face painted is the one on the right of start -> end: tile (x, y)'s -x side is (x, y) -> (x, y+1),
  +y (x, y+1) -> (x+1, y+1), +x (x+1, y+1) -> (x+1, y), -y (x+1, y) -> (x, y). Checked live: the
  living room papered from its tiles, then one face asked from each side of a wall: the room's
  face had the paper already (0 taken), the next room's did not (1 taken). `kind` 0x12d is a
  pool's side (tool +0x91). The level is the world level (1 for a house on a foundation).
- `cTSUserToolWallpaper`: +0x50 the preview (`cTSUserToolUndoableWallpaper`: +0x58 how many sides
  it would change, 0 for a side already that paper; slot 13 its price), +0x5c the pick is valid,
  +0x60 the WallSide. Slot 11 (thiscall `(u16 code)`, ret 4) the mode: 1 one side, 2 one side
  back to the wall's own (Ctrl), 3 the room's run (Shift), 4 the run back (Ctrl+Shift).
- `game::PaperFaces` (the build cursor's Enter, a room at a time): mode, then the dispatcher's move
  (0, 3), down (1, 4), a held move (1, 3) for each further face, up (1, 5) paints them all, slot
  44 commits if affordable; the pick hook answers each face in turn. 38 faces: 266 simoleones
  painted, 190 back stripped. Dev `!paperface x y level side [strip]`.
- **The floor tool's moves pick through slot 36** (0xa078d6b2, thiscall `(sx, sy, float out[3]
  {x, y, int level}) -> int` 1 a tile, 2 another kind, 0 none; ret 0xc; straight to the picker's
  +0x7c), past slots 31 and 32: its move handler (slot 42, 0xa068546e) uses slot 32 only while a
  drag holds the level. Before the mod hooked it, every floor went down where the mouse was
  (the price was right, the place not). The pool tool is `cTSUserToolDeckFoundation` (corners,
  slots 31 / 32).

## Animations (static analysis and read live on the Contreras lot, 2026-11-25)

- The game's debug cheat `displayAnimList -active <objects>` (vtable 0xa0dbcb68, slot 4 0xa03a08e0,
  `-active` -> 0xa026ef60) lists what each scene object animates; the mod does the same walk
  (`game::AnimQueues`, dev command `!anims`, addresses.h `anim`).
- The choreography service: framework GetSystemService(0x9a353ce8, 0xfa353cdb) (the game caches it
  at [0xa10cc458]). Its slot 51 a list of choreography queues (`nGZSceneDBAnim::cChoreoQueue`): list
  slot 16 the count, slot 5 (i) a queue, one per animatable scene object.
- A queue's virtual base ([[q+4]+4]+4) slot 18, then QueryInterface 0x5d4f2bc3: the scene object
  (its complete object is the scene node, `nTSSG::cPerson` / `cAnimatable`, +0x88 the lot object;
  0xa0ae7900 (cdecl, on its [[o+4]+8]+4 base) its name, "E001_User00013 - Carlos_objt").
- Queue slot 58 the requests' count, slot 9 (i) a request. By class: `cChoreoRequestAnim` an
  animation (slot 34 its `cAnimResource`, whose virtual base's slot 17 is the name with "_anim"),
  `cChoreoRequestLoco` walking (its steps also run as named animations, "e-male-walk-alt0-
  normalBlend"), `cChoreoRequestLookAt` looking at something.
- Seen: a Sim always runs `a-blinkUnderlay-neutral-inGame1` and often `a-noExpression` (the face);
  idles `e-idle-bentSpine-FK`, `a-idle-hobby-fitness-stretchLeg`; `a-motDistress-mental-standing`
  (a need's scream); `a2o-bed-relax-getin-stop`; the skunk `f2o-skunk-eat-loopChew`; the plumbob
  `o-plumbob-spin`. Names: who (a adult, e elder, c child, p toddler, f skunk...) 2 with what (o
  object, a another Sim), then the action.
- On disk (2026-12-24, all 25,275 names): ANIM resources (type 0xFB00791E) are in the packs' `Sims3D`
  / `3D` packages and in `Base\TSData\Res\Catalog\Bins\H05` and `H06.bundle.package` (the holiday
  pack). RCOL: the block `cAnimResourceConst`, then `cSGResource`, the name with "_anim", then the
  first thing it moves: a body's skeleton (`auskel` adult, `cuskel` child, `puskel` toddler, `buskel`
  baby, `duskel` `luskel` dogs, `kuskel` cat, `fuskel`, `wuskel`, `muskel` womrat) or a prop
  (`accessorysimolean`). The skeleton says whose animation it is, the name not always: 149 named
  `o-` / `o2a-` move a body (`o2a-servo-repair-repairee-loop`), about 20 named as a Sim's a prop. No
  prop's animation has a skeleton further inside.

## SimAntics: the effects primitive and the balloons (verified)

- The primitive dispatcher is 0xa0534650 (thiscall on the running object, a `cTSObject`: (stack
  frame, instruction)): a switch on the opcode calling one handler per primitive, each
  thiscall (object, frame, instruction). The frame is a `cTSTreeStackElem`: +8 the tree id, +0x20
  the `cTSBehavior` (the BHAV; +0xc its resource group, 0x7fd46cd0 for global trees).
- Opcode 0x70 (handler 0xa05805c0; Ghidra merges it into 0xa0580360, `decompile.py +0xa05805c0`
  splits it) starts and stops **effects**: fire, smoke, birds, glows, and every balloon and
  headline. The instruction object is a vtable then the operands; in memory (+4 on):
  - +4 mode: 0 start (0xf too), 2-4 stop, 1 and 3 refresh (the plumbob's, twice a second);
  - +5 scope, +6 data: the variable holding the object id the effect is over;
  - +8 the effect: an index into STR# 0x8f (flag 1: the global group's, flag 2: the object's own,
    neither: semi-global), entry index + 1; with flag 8 it is Temp 0 instead (the object's slot 19,
    0x4c, with 0). The global names: 0x00-0x19 relationship headlines (`uiHeadlineGroup_Romance`,
    `SocialSinglePlus` 4 ... `SocialDoubleMinus` 7, `RelBit_MakeFriend` 0x14...), 0x27/0x28
    `ThoughtRuntimeThumb`(`_x`), 0x2b-0x2e `ConversationRuntimeThumb_start/stop`(`_x`), 0xc3-0xc6
    memory, 0xc9-0xcc interest, 0xd2/0xd3 `ScreamRuntimeThumb`, 0xd8-0xdb
    `ConversationRuntime_*`, 0xdc/0xde `ThoughtRuntime`(`_x`), 0xe0/0xe2 `ScreamRuntime`, 0xe3-0xe6
    nightmares, 0xe7-0xea personality; 0x0e `sleeping`. `_x` = the icon crossed out.
  - +0xa an effect slot, +0xb/+0xc a per-call-site id, +0xd which attach point (0/1/2);
  - +0xe flags: 1/2 the effect's group (above), 8 effect from Temp 0, 0x80 a timed effect, the
    icon source (checked in this order): 0x1000 other, 0x20 a **texture sheet cell**, 0x10 a
    **Sim** (a neighbor id), 0x2000 a want/fear list;
  - +0x10 scope, +0x11 data: the icon variable (the cell, or the neighbor id); +0x13 the sheet:
    entry +0x13 + 1 of STR# 0x95 ("Balloon Icon Texture Names") of the running tree's group,
    else the global one.
- The sheet's name (0xa0581a11): the thread's +0x40 slot 24 is the object folder; its slot 14
  with the tree's key (the behavior's slot 38, +0x20: the GUID of the object the tree belongs to)
  gives that object's cTSObjectSelector; its slot 18 (+0x18) holds its groups (+0xc global, +0x14
  semi-global, +0x1c own; slot 11 reads the own), slot 70 (+0x10) the semi-global's file reference
  (slot 11: +4, the group). STR# 0x95 entry sheet + 1 is looked up in the own group, then the
  semi-global's, then the global one. The game calls slot 11 with (1, 0x2026960b), which it ignores
  (a plain getter). The food objects' semi-global (0x7f3c9675, Food_Globals) holds
  `conversation-foodchainicons` at sheet 0: oven, stove top, grill, counter, toaster oven,
  microwave, each with an exclamation mark (what a meal lacks); read through the global table it
  was the needs sheet (counter = cell 3 = hygiene).
- Sheets (textures `uieffects-headlines-<name>_txtr` in `Sims3D\Objects06.package`, their big
  mips as LIFO resources in `Objects07-09`; `tools/sims2_texture.py` saves one as PNG): cells of
  64 px in a 1024x64 strip. `motives-thought-02` / `motives-scream-02`: 1 energy, 2 bladder,
  3 hygiene, 4 environment, 5 fun, 6 comfort, 7 hunger, 8 social, 9 a baby bottle.
  `conversationshared01..06`: the 18 interests in the interests panel's order (Live.package
  STR# 0x8c), five icons each, three interests per sheet. Free Time's `converstaion-<hobby>`
  sheets: one hobby each (Live.package STR# 0xf2). `conversation-aspirations01`: 0 family,
  2 fortune, 3 reputation, 4 romance, 5 knowledge, 6 grow up (CAS.package STR# 0x8b), +8 the same
  in red. `conversation-misc01`: ambulance, phone, pool ladder, question mark, fingerprint,
  pacifier, a panel, "baby?", 8 crossed-out footsteps (the route failure feedback). Expansion
  sheets (in `<pack>\TSData\ResD\Objects06.package`, LIFOs in `Objects09`): `zodiac01` the 12
  signs (CAS STR# 0x8a), `turnonoff01` turn-ons 0-13 / `02` hair colors 14-19 / `03` robot,
  PlantSim, zombie (UIText STR# 0xe1), `wealth01` $/$$/$$$, `petsconversation01-03` the pet
  interests (Live STR# 0x8c 21-29, five icons each), `job01` career icons, `aspirations02`
  pleasure and grilled cheese. Not named: job, professor (University), EP8's thought bubbles.
- Neighbors: `cTSNeighborManager` (globals +0x64) slot 16 (id, 1) gives a `cTSNeighbor`; its +0x14
  is the `cTSObjectSelector` whose slots 49/51 give the first and last name.
- The effect names per pack: each pack's `objects.package` holds only the objects it adds or
  changes plus its version of the global tables (EP9's STR# 0x95 has 38 sheets, the base game's
  13), so lookups go through every pack, newest first (`game::ObjectString`).
- `cTSUIPaintingService` slot 6 (0xa06c1092) paints a balloon's thumbnail (`BalloonEffectThumbnail_%08x`),
  slot 8 (0xa06c1917) headline text textures.
- More sheets (static analysis of every pack's BHAVs and textures, 2026-11-10; not yet seen
  live). An 0x70 instruction's operands: flags 10-11, icon scope 12, icon data 13-14, sheet 15.
  - `conversation-professor01` (global STR# 0x95 13, EP1+): cells 0-11 the majors in MajorGlobals'
    BCON 0x2001 order (Undeclared, Art, Biology, Drama, Economics, History, Literature,
    Mathematics, Philosophy, Physics, Political Science, Psychology; the topic -6 of
    ConversationPersonalityGlobals and "Social - Talk - Majors", the cell "Major - Get Major"'s
    attribute 0), named by each Major object's catalog name (GUIDs in `balloons.cpp`); 15 a brain
    (a zombie's thought, "Thought - Sub - Brains"); 14 a chalkboard over a door.
  - `conversation-job01` (18, EP2+): only cell 15 is used ("Social - Whats Your Job", a Sim
    without a job: Live.package STR# 0x88 7 "Unemployed"); a Sim with a job shows its JobData
    GUID's thumbnail (flags 0x0405, the mod's iconGuid path).
  - `aspirations02` (17): cell 0 Pleasure, 1 Grilled Cheese (+8 red), Live.package STR# 0x91 39, 40.
  - Wants and fears (flag 0x2000, "Social - What Do You Want/Fear" 0x7f8c42fa only): no cell; the
    icon variable is the Sim, Temp 4 0 wants / else fears, Temp 5 the index into the Sim's list:
    cTSGlobals slot 4 (+0x24 the `cTSWantSimulator`), its slot 21 (neighbor id) the wants, 22 the
    fears (begin/end of `cTSWantInstance*`); an instance's slot 12 its definition, whose slot 12
    (index, out cIGZString*) its strings (0 male, 1 female, 2 generic, 3 description; tokens
    `$neighbor`, `$CareerTrack`). The hook records them since 2026-12-12 (`Balloon::iconWish`,
    `WishName` in `nav/balloons.cpp`); seen live 2026-12-13: "¿Cuáles son tus deseos?" gave
    effect 0x2b flags 0x2001, the icon variable the speaker's object id (a visitor's), her list's
    entry ("Entretener"); the fear question "¡Fuego!".
  - Read live 2026-11-10 (`!wants`): slot 21 / 22 take the neighbor id **by value** (they pass
    their argument's address on to the map's operator[], which inserts a missing key: a call with
    a pointer added two empty entries); an instance's slot 6 (0xa054e790, (cIGZString*, bool
    details, char, char) ret 0x10) names it with $Neighbor filled ("Enemistarse con Marcos"), its
    +0x2c the aspiration points (fears negative, -3500), +0x30 influence. Fulfilling a want
    replaced all four of Carlos's wants at once.
