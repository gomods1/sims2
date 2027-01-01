// Every string the mod speaks, in English: the source the translations in lang/ follow.
// X(Id, "English"), grouped by feature. A translation keeps the printf placeholders (it may
// reorder them as %1$s, %2$d); tools/mod_strings.py checks that and lists missing translations.
#pragma once

#define SA_STRINGS(X)                                                                                                  \
    /* Startup */                                                                                                      \
    X(ModLoaded, "Sims 2 accessibility loaded")                                                                        \
    X(ModOff, "Sims 2 accessibility off. Control+Shift+F12 turns it back on.") \
    X(ModOn, "Sims 2 accessibility on") \
    X(UnsupportedBuild, "Sims 2 accessibility: unsupported game version, mod disabled")                                \
    /* Key help (Ctrl+F1) */                                                                                           \
    X(KeysScreen, "Tab and Shift+Tab go from group to group; Up and Down go through a group, Left and Right too, or change a slider; Home and End go to the ends; Enter presses, and on a kind or a room opens its things; Backspace goes back; R repeats. Control+Up and Control+Down read the details of what was said, Control+Left and Control+Right switch between details and events.") \
    X(KeysLot, "Lot: Tab goes through the needs, the action queue, things by kind, things by room and the game's panels. Page Down and Page Up go through the lot's things, nearest first; Shift with them changes the kind of thing, Control with them the room. Enter on a thing opens its interactions, or picks it up in buy mode; Control+Enter walks the selected Sim there. Control+E the Sim's state, Control+1 to 9 choose a Sim, Control+Up and Down the details.") \
    X(KeysPlacement, "Placing: arrows one tile, Shift five, Page Down and Page Up the spots where it fits, Control with them the rooms, Shift with them or comma and period turn it, Home back to the Sim, Enter puts it down, Delete sells it, Escape stops.") \
    X(KeysBuild, "Building: arrows move the corner, Shift five, PageUp and PageDown the level, Space marks the start, Enter builds from the mark, Control+Enter removes, Home back to the Sim, R repeats, Escape leaves.")\
    X(KeysNeighborhood, "Neighborhood: the lots list comes first, Enter opens a lot's panel. To move a family in, choose it in the family bin, then press Enter on a lot. Tab the panels. On a building where several families live, Enter lists them: Enter on one plays it, Backspace goes back to the lots. To move a family out, press the Families panel's button for moving a family out, then Enter on its lot, or on the family in a building; the game asks you to confirm.")\
    /* Control state */                                                                                                \
    X(Checked, "checked")                                                                                              \
    X(NotChecked, "not checked")                                                                                       \
    X(Selected, "selected")                                                                                            \
    X(TabSelected, "selected")                                                                                         \
    X(Unavailable, "unavailable")                                                                                      \
    X(UnlabeledButton, "unlabeled button")                                                                             \
    X(Unnamed, "unnamed")                                                                                              \
    /* Control roles: what a control is, said after its name */                                                        \
    X(RoleButton, "button")                                                                                            \
    X(RoleTab, "tab")                                                                                                  \
    X(RoleCheckBox, "check box")                                                                                       \
    X(RoleSlider, "slider")                                                                                            \
    X(RolePicker, "value picker")                                                                                      \
    X(NothingHere, "nothing to navigate here")                                                                         \
    /* Review buffers */                                                                                               \
    X(BufferDetails, "details")                                                                                        \
    X(BufferEvents, "events")                                                                                          \
    X(BufferEmpty, "%s, empty")                                                                                        \
    X(PositionInGroup, "%d of %d, %s")                                                                                 \
    /* Groups */                                                                                                       \
    X(GroupSummary, "%s, %d items")                                                                                    \
    X(GroupSummaryOne, "%s, 1 item")                                                                                   \
    X(GroupButtons, "buttons")                                                                                         \
    X(GroupNotice, "notice")                                                                                          \
    X(GroupText, "text")                                                                                               \
    X(GroupControlPanel, "control panel")                                                                              \
    X(GroupLivePanel, "Sim panel")                                                                                     \
    X(GroupFamily, "family")                                                                                           \
    X(GroupFamilies, "families")                                                                                       \
    X(GroupOptions, "options")                                                                                         \
    X(GroupFamilyTools, "family tools")                                                                                \
    X(GroupTools, "tools")                                                                                             \
    X(GroupPages, "pages")                                                                                             \
    X(GroupWantsFears, "wants and fears")                                                                              \
    X(GroupNeeds, "needs")                                                                                             \
    X(GroupControls, "controls")                                                                                       \
    X(GroupBuyPanel, "buy mode")                                                                                       \
    X(GroupBuildPanel, "build mode")                                                                                   \
    X(GroupCatalog, "catalog")                                                                                         \
    X(GroupCategories, "categories")                                                                                   \
    X(GroupStarSign, "star sign")                                                                                      \
    X(GroupSongs, "songs")                                                                                             \
    X(GroupAspiration, "aspiration")                                                                                   \
    X(GroupSteps, "steps")                                                                                             \
    X(GroupAge, "age")                                                                                                 \
    X(GroupSex, "sex")                                                                                                 \
    X(GroupTraits, "traits")                                                                                           \
    /* Text fields */                                                                                                  \
    X(TextField, "%s %s, text field")                                                                                  \
    X(Blank, "blank")                                                                                                  \
    X(Space, "space")                                                                                                  \
    /* Values */                                                                                                       \
    X(ValueOfMax, "%d of %d")                                                                                          \
    X(SliderRange, "%1$s to %2$s")                                                                                     \
    X(RadioBetween, "between %1$s and %2$s")                                                                           \
    X(PetTraitNeither, "neither %1$s nor %2$s")                                                                        \
    X(MoodMeterName, "Mood")                                                                                           \
    X(MoodWordGood, "good")                                                                                            \
    X(MoodWordBad, "bad")                                                                                              \
    X(MoodWordNeutral, "neutral")                                                                                      \
    X(PointsLeft, "%d points left")                                                                                    \
    X(LabelValue, "%s: %s")                                                                                            \
    X(NextPage, "next page")                                                                                           \
    X(PreviousPage, "previous page")                                                                                   \
    /* Interaction menu */                                                                                             \
    X(PieMenu, "interactions")                                                                                         \
    X(NoInteractions, "no interactions")                                                                               \
    X(Cancelled, "cancelled")                                                                                          \
    /* Cheat console */                                                                                                \
    X(CheatConsole, "cheat console")                                                                                   \
    X(CheatRan, "cheat: %s")                                                                                           \
    X(CheatEmpty, "type or pick a cheat first")                                                                        \
    /* Neighborhood: lots and families */                                                                              \
    X(GroupLots, "lots")                                                                                               \
    X(LotFamily, "%s family")                                                                                          \
    X(ChooseFamilyInPanel, "%s: choose this family in the lot panel, then Enter Lot")                                  \
    X(LotForSale, "for sale")                                                                                          \
    X(LotCommunity, "community lot")                                                                                   \
    X(LotApartmentsEmpty, "apartment building, no tenants")                                                            \
    X(LotApartmentsWith, "apartment building: %s")                                                                     \
    X(FamilySummary, "%1$s: %2$d members, funds %3$s")                                                                 \
    /* Money */                                                                                                        \
    X(Simoleons, "simoleons")                                                                                          \
    X(FundsNow, "funds %s, %s")                                                                                        \
    /* Lot: object browser (PageUp/PageDown) */                                                                        \
    X(CategorySims, "Sims")                                                                                            \
    X(CategoryOther, "other objects")                                                                                  \
    X(NoObjects, "no objects here")                                                                                    \
    X(FloorNumber, "floor %d")                                                                                         \
    X(NotOnLot, "not on a lot")                                                                                        \
    X(HereNow, "right here")                                                                                           \
    X(TilesAway, "%d tiles %s")                                                                                        \
    X(OneTileAway, "1 tile %s")                                                                                        \
    X(DirNorth, "north")                                                                                               \
    X(DirNorthEast, "north-east")                                                                                      \
    X(DirEast, "east")                                                                                                 \
    X(DirSouthEast, "south-east")                                                                                      \
    X(DirSouth, "south")                                                                                               \
    X(DirSouthWest, "south-west")                                                                                      \
    X(DirWest, "west")                                                                                                 \
    X(DirNorthWest, "north-west")                                                                                      \
    X(OtherFloor, "on another floor")                                                                                  \
    X(SelectedSimSuffix, "selected")                                                                                   \
    X(NoInteractionsAtAll, "no interactions: nothing can be done with this object")                                    \
    X(WalkingThere, "walking there")                                                                                   \
    X(CannotWalk, "cannot walk there")                                                                                 \
    X(NoSimSelected, "no Sim selected")                                                                                \
    X(SimNotHere, "the selected Sim is not on the lot")                                                               \
    X(SimAway, "away from the lot")                                                                                   \
    X(DateLine, "Date with %1$s: %2$s, %3$s left")                                                                    \
    X(OutingLine, "Outing: %1$s, %2$s left")                                                                          \
    /* Needs */                                                                                                        \
    X(MotiveValue, "%s, %d percent")                                                                                   \
    /* Lot: status (Ctrl+E) and action queue */                                                                        \
    X(GroupActionQueue, "action queue")                                                                                \
    X(StatusIdle, "doing nothing")                                                                                     \
    X(StatusNeedsLow, "low needs: %s")                                                                                 \
    X(StatusNeedsFine, "needs fine")                                                                                   \
    /* Narrator: the family watch */                                                                                   \
    X(ActionStarted, "%1$s: %2$s")                                                                                     \
    X(ActionFinished, "%1$s finished %2$s")                                                                            \
    X(NeedLow, "%1$s, low need: %2$s")                                                                                 \
    X(NeedUrgent, "%1$s, urgent need: %2$s")                                                                           \
    X(NeedsMoving, "%1$s: %2$s")                                                                                       \
    X(NeedRising1, "rising")                                                                                           \
    X(NeedRising2, "rising fast")                                                                                      \
    X(NeedRising3, "rising very fast")                                                                                 \
    X(NeedFalling1, "falling")                                                                                         \
    X(NeedFalling2, "falling fast")                                                                                    \
    X(NeedFalling3, "falling very fast")                                                                               \
    X(TempCold, "%s is cold")                                                                                          \
    X(TempVeryCold, "%s is freezing: warm them up or bring them inside")                                               \
    X(TempHot, "%s is hot")                                                                                            \
    X(TempVeryHot, "%s is overheating: cool them down or bring them inside")                                           \
    X(TempFine, "%s is no longer cold or hot")                                                                         \
    X(StatusTemperature, "body temperature: %s")                                                                       \
    X(TempWordCold, "cold")                                                                                            \
    X(TempWordVeryCold, "freezing")                                                                                    \
    X(TempWordHot, "hot")                                                                                              \
    X(TempWordVeryHot, "overheating")                                                                                  \
    /* Lot: selecting Sims */                                                                                          \
    X(SimSelectedNow, "%s, selected")                                                                                  \
    X(NoSuchSim, "no Sim %d")                                                                                          \
    /* Narrator: visitors */                                                                                           \
    X(VisitorArrived, "%s arrived")                                                                                    \
    X(VisitorAtDoor, "%s is at the door waiting to be greeted")                                                        \
    X(WantFulfilled, "%1$s fulfilled a want: %2$s, %3$d aspiration points")                                            \
    X(AspirationPointsGained, "%1$s gains %2$d aspiration points")                                                     \
    X(FearRealized, "%1$s: a fear came true: %2$s")                                                                    \
    X(AspirationMeter, "Aspiration: %d percent")                                                                        \
    X(AspirationLevel1, "red, failing")                                                                                \
    X(AspirationLevel2, "red")                                                                                         \
    X(AspirationLevel3, "light green")                                                                                 \
    X(AspirationLevel4, "dark green")                                                                                  \
    X(AspirationLevel5, "gold")                                                                                        \
    X(AspirationLevel6, "platinum")                                                                                    \
    X(StarSignMatches, "Gets on with %1$s; does not get on with %2$s.")                                                \
    X(RoleBartender, "bartender")                                                                                      \
    X(RoleBurglar, "burglar")                                                                                          \
    X(RoleDriver, "driver")                                                                                            \
    X(RoleStreaker, "streaker")                                                                                        \
    X(RolePolice, "police officer")                                                                                    \
    X(RoleDelivery, "delivery person")                                                                                 \
    X(RoleExterminator, "exterminator")                                                                                \
    X(RoleFirefighter, "firefighter")                                                                                  \
    X(RoleGardener, "gardener")                                                                                        \
    X(RoleBarista, "barista")                                                                                          \
    X(RoleGrimReaper, "Grim Reaper")                                                                                   \
    X(RoleHandyman, "handyman")                                                                                        \
    X(RoleMatchmaker, "matchmaker")                                                                                    \
    X(RoleMaid, "maid")                                                                                                \
    X(RoleMailCarrier, "mail carrier")                                                                                 \
    X(RoleNanny, "nanny")                                                                                              \
    X(RolePaperDelivery, "newspaper delivery")                                                                         \
    X(RolePizzaDelivery, "pizza delivery")                                                                             \
    X(RoleProfessor, "professor")                                                                                      \
    X(RoleRepoMan, "repo man")                                                                                         \
    X(RoleClerk, "shop clerk")                                                                                         \
    X(RoleSocialWorker, "social worker")                                                                               \
    X(RoleParamedic, "paramedic")                                                                                      \
    X(RoleFoodDelivery, "takeout delivery")                                                                            \
    X(RoleHost, "restaurant host")                                                                                     \
    X(RoleWaiter, "waiter")                                                                                            \
    X(RoleChef, "chef")                                                                                                \
    X(RoleDJ, "DJ")                                                                                                    \
    X(RoleReporter, "reporter")                                                                                        \
    X(RoleStylist, "stylist")                                                                                          \
    X(RoleAnimalControl, "animal control officer")                                                                     \
    X(RoleTrainer, "obedience trainer")                                                                                \
    X(RoleMasseuse, "massage therapist")                                                                               \
    X(RoleBellhop, "bellhop")                                                                                          \
    X(RolePickpocket, "pickpocket")                                                                                    \
    X(RoleTourGuide, "tour guide")                                                                                     \
    X(RoleHousekeeper, "housekeeper")                                                                                  \
    X(RoleFoodStandChef, "food stand chef")                                                                            \
    X(RoleFireDancer, "fire dancer")                                                                                   \
    X(RoleWitchDoctor, "witch doctor")                                                                                 \
    X(RoleFoodJudge, "food judge")                                                                                     \
    X(RoleWitch, "witch")                                                                                              \
    X(RoleBreakdancer, "breakdancer")                                                                                  \
    X(RoleLandlord, "landlord")                                                                                        \
    X(RoleButler, "butler")                                                                                            \
    X(VisitorLeft, "%s left")                                                                                          \
    /* Lot: rooms */                                                                                                   \
    X(RoomObjects, "%s, %d objects")                                                                                   \
    X(RoomObjectsOne, "%s, 1 object")                                                                                  \
    X(ThingsByKind, "things by kind")                                                                                   \
    X(ThingsByRoom, "things by room")                                                                                   \
    X(FundsChanged, "%1$s, %2$s left")                                                                                 \
    /* Camera */                                                                                                       \
    X(CameraFree, "camera free")                                                                                       \
    X(CameraFollowing, "following %s")                                                                                 \
    /* Narrator */                                                                                                     \
    X(NarratorAll, "narrator: everything")                                                                             \
    X(NarratorWarnings, "narrator: warnings only")                                                                     \
    X(NarratorOff, "narrator off")                                                                                     \
    /* Relationships */                                                                                                \
    X(RelationshipValues, "%1$s, daily %2$s, lifetime %3$s")                                                           \
    /* Room layout (Ctrl+L) */                                                                                         \
    X(LayoutNoRoom, "no room here")                                                                                    \
    X(LayoutSummary, "%1$s, floor %2$d, %3$d tiles, from %4$d, %5$d to %6$d, %7$d")                                    \
    X(LayoutOpenings, "%1$d doors, %2$d windows")                                                                      \
    X(LayoutDoor, "door %1$s, %2$s wall, leads to %3$s, tile %4$d, %5$d")                                              \
    X(LayoutWindow, "window %1$s, %2$s wall, looks onto %3$s, tile %4$d, %5$d")                                        \
    /* Buy mode */                                                                                                     \
    X(PlaceBegin, "%s: PageDown finds spots where it fits, arrows move it, Enter puts it down, Escape cancels")        \
    X(PlaceTile, "tile %1$d, %2$d")                                                                                    \
    X(PlaceOffLot, "off the lot")                                                                                      \
    X(PlaceFits, "fits")                                                                                               \
    X(PlaceBlocked, "does not fit here")                                                                               \
    X(PlacePlaced, "%s placed")                                                                                        \
    X(PlaceNotPlaced, "%s was not placed")                                                                             \
    X(PlaceFacing, "facing %s")                                                                                        \
    X(PlaceNoSpot, "it fits nowhere on this lot, turned any way")                                                      \
    X(PlaceRoomSpots, "%1$s, %2$d spots")                                                                              \
    X(PlaceWallSide, "%s wall")                                                                                        \
    X(PlaceLeadsTo, "leads to %s")                                                                                     \
    X(PlaceLeadsToAnother, "leads to another %s")                                                                      \
    X(PlaceMoving, "moving %s: PageDown finds spots, Enter puts it down, Delete sells it, Escape puts it back")        \
    X(PlaceCannotPick, "%s cannot be picked up")                                                                       \
    X(PlaceSold, "%s sold")                                                                                            \
    X(PlaceNotSold, "%s was not sold")                                                                                \
    X(PlaceHandEmpty, "%s is no longer in the hand")                                                                  \
    X(AnotherInHand, "another one in hand, Escape to stop")                                                           \
    X(ToolNotHand, "another tool is in hand: H brings the hand back")                                                 \
    X(Undone, "undone")                                                                                               \
    X(Redone, "redone")                                                                                               \
    X(NothingToUndo, "nothing to undo")                                                                               \
    X(NothingToRedo, "nothing to redo")                                                                               \
    /* Build mode */                                                                                                   \
    X(BuildBegin, "%s: arrows move the corner, Space marks the start, Enter builds, Control+Enter removes, Escape leaves")\
    X(BuildCorner, "corner %1$d, %2$d")                                                                                \
    X(BuildMarked, "start marked at %1$d, %2$d")                                                                       \
    X(BuildNoMark, "mark the start with Space first")                                                                  \
    X(BuildDone, "built for %1$s, %2$s left")                                                                                          \
    X(BuildRemoved, "removed, %1$s back, %2$s")                                                                                     \
    X(BuildNothing, "nothing changed")                                                                                 \
    X(BuildCursorEnd, "build cursor off")                                                                             \
    X(ToolNotYet, "the keyboard cannot use this tool yet")                                                            \
    X(KeysFillRoom, "With a floor, Shift+Enter lays the whole room under the cursor and Control+Shift+Enter takes it away. Control+Z undoes, Control+Y does it again.")\
    X(BalloonThinks, "%1$s thinks: %2$s")                                                                              \
    X(BalloonDreams, "%1$s dreams: %2$s")                                                                              \
    X(BalloonSays, "%1$s talks about %2$s")                                                                            \
    X(BalloonTalksAgainst, "%1$s complains about %2$s")                                                                \
    X(BalloonWants, "%1$s wants: %2$s")                                                                                \
    X(BalloonFears, "%1$s fears: %2$s")                                                                                \
    X(BalloonScreams, "%1$s screams: %2$s")                                                                            \
    X(BalloonScreamsNothing, "%s screams")                                                                             \
    X(BalloonCrossed, "no %s")                                                                                         \
    X(BalloonRelationUp, "%s: relationship improves")                                                                  \
    X(BalloonRelationUpMuch, "%s: relationship improves a lot")                                                        \
    X(BalloonRelationDown, "%s: relationship worsens")                                                                 \
    X(BalloonRelationDownMuch, "%s: relationship worsens a lot")                                                       \
    X(BalloonRomance, "%s: romance")                                                                                   \
    X(BalloonRomanceBroken, "%s: romance broken")                                                                      \
    X(BalloonCrush, "%s: crush")                                                                                       \
    X(BalloonCrushBroken, "%s: crush over")                                                                            \
    X(BalloonMomentBad, "%s: a bad moment")                                                                            \
    X(BalloonMomentGood, "%s: a great moment")                                                                         \
    X(BalloonFirstKiss, "%s: first kiss")                                                                              \
    X(BalloonFirstLove, "%s: first love")                                                                              \
    X(BalloonInLove, "%s: in love")                                                                                    \
    X(BalloonLoveLost, "%s: love lost")                                                                                \
    X(BalloonFriend, "%s: new friend")                                                                                 \
    X(BalloonFriendLost, "%s: friend lost")                                                                            \
    X(BalloonBestFriend, "%s: new best friend")                                                                        \
    X(BalloonBestFriendLost, "%s: best friend lost")                                                                   \
    X(BalloonEnemy, "%s: new enemy")                                                                                   \
    X(BalloonEnemyLost, "%s: no longer enemies")                                                                       \
    X(BalloonMemoryGood, "%s: good memory")                                                                            \
    X(BalloonMemoryBad, "%s: bad memory")                                                                              \
    X(BalloonTopicLiked, "%s: likes the topic")                                                                        \
    X(BalloonTopicDisliked, "%s: dislikes the topic")                                                                  \
    X(BalloonPersonalityGood, "%s: personalities click")                                                               \
    X(BalloonPersonalityBad, "%s: personalities clash")                                                                \
    X(BalloonRouteFailed, "%s cannot get there")                                                                       \
    X(IconAmbulance, "ambulance")                                                                                      \
    X(IconPhone, "phone")                                                                                              \
    X(IconPoolLadder, "pool ladder")                                                                                   \
    X(IconQuestion, "question mark")                                                                                   \
    X(IconFingerprint, "fingerprint")                                                                                  \
    X(IconBaby, "baby")                                                                                                \
    X(IconDoor, "door")                                                                                                \
    X(IconBabyQuestion, "a baby?")                                                                                     \
    X(IconBrain, "brains")                                                                                             \
    X(IconNeedOven, "an oven is needed")                                                                               \
    X(IconNeedStove, "a stove is needed")                                                                              \
    X(IconNeedGrill, "a grill is needed")                                                                              \
    X(IconNeedCounter, "a counter is needed")                                                                          \
    X(IconNeedToasterOven, "a toaster oven is needed")                                                                 \
    X(IconNeedMicrowave, "a microwave is needed")                                                                      \
    X(BalloonSomeone, "someone")                                                                                       \
    X(FamilyTreePicked, "%s picked up: Enter on another Sim to join them, Enter again to put down")                    \
    X(FurnitureGone, "%1$s has left the lot, worth %2$s")                                                              \
    X(BuildShutIn, "careful: %2$s has no door and %1$s is inside; Ctrl+Z undoes the wall")                             \
    X(KeysLotMore, "Control+L the room's layout, Control+Shift+L the whole house, Control+N what the narrator says, Control+Shift+F whether the camera follows the Sim.")\
    X(GroupBusiness, "business")                                                                                       \
    X(GroupSeasons, "seasons")                                                                                         \
    X(GroupDate, "date")                                                                                               \
    /* Groups by letter, the focus on screen (ported from the Sims 1 mod) */                                        \
    X(NoGroupLetter, "no group starting with %s")                                                                   \
    X(KeysGroupLetter, "Alt and a letter: the next group whose name starts with that letter.")                      \
    X(KeysShowFocus, "Control Shift V: light the focused control on screen for someone helping.")                   \
    X(ShowFocusOn, "focus shown on screen")                                                                         \
    X(ShowFocusOff, "focus no longer shown on screen")                                                              \
    /* Placing: size, what it runs into and faces, beside the lot's things */                                       \
    X(ObjectSize, "takes %1$d tiles: %2$d west to east, %3$d north to south")                                       \
    X(CollidesWith, "runs into %s")                                                                                 \
    X(FacingThing, "toward %s")                                                                                     \
    X(FacingThingAway, "toward %1$s, %2$d tiles away")                                                                 \
    X(RoomChange, "leaving %1$s, entering %2$s")                                                                    \
    X(RoomWithSide, "%s (%s)")                                                                                      \
    X(RoomMiddle, "middle")                                                                                         \
    X(BesideThing, "beside %s")                                                                                     \
    X(KeysPlacingThings, "Control Shift Page Down and Page Up: put it beside the next thing of the lot, nearest first.")\
    /* Sound cues and the lot map */                                                                                \
    X(CuesOn, "cursor sounds on")                                                                                   \
    X(CuesOff, "cursor sounds off")                                                                                 \
    X(SurfaceNone, "no floor")                                                                                      \
    X(SurfaceGround, "ground")                                                                                      \
    X(SurfaceGrass, "grass")                                                                                        \
    X(SurfaceWood, "wood floor")                                                                                    \
    X(SurfaceTile, "tile floor")                                                                                    \
    X(SurfaceCarpet, "carpet")                                                                                      \
    X(SurfacePaving, "paving")                                                                                      \
    X(SurfaceGravel, "gravel")                                                                                      \
    X(SurfacePoolRim, "pool edge")                                                                                  \
    X(SurfaceWater, "water")                                                                                        \
    X(EdgeFence, "fence to the %s")                                                                                 \
    X(EdgeRailing, "railing to the %s")                                                                             \
    X(MapStairs, "stairs")                                                                                          \
    X(TerrainSloped, "sloped")                                                                                      \
    X(EdgeWall, "wall to the %s")                                                                                   \
    X(EdgeDoor, "door to the %s")                                                                                   \
    X(EdgeWindow, "window to the %s")                                                                               \
    X(MapOn, "Lot map. Control+F1 says the keys.")                                                                  \
    X(MapOff, "map off")                                                                                            \
    X(MapNoFloor, "nothing is built on floor %d")                                                                   \
    X(MapNoFloorBelow, "nothing is built below")                                                                      \
    X(MapNotNow, "no map while an object or the build cursor is in hand")                                             \
    X(MapNothingHere, "nothing to use here")                                                                        \
    X(MapLotEdge, "edge of the lot")                                                                                \
    X(KeysMap, "Lot map: arrows move one tile, with Shift five; each tile says what stands there and which way it faces, the room and the floor when they change, and the walls, fences, railings, doors and windows around it, stairs and slopes, with a sound for each. Home goes back to the selected Sim. Page Down and Page Up go through the lot's things as always, and the map goes to each one. Control+Shift+Page Up and Page Down change floor. Enter opens the menu of what stands there; Control+Enter walks the selected Sim there. R says everything, Control+L the room's layout. Control+Shift+S turns the sounds off and on. Escape or Control+M leaves the map.")\
    X(KeysMapHint, "Control+M: the lot map, a cursor that walks the lot tile by tile.")                             \
    X(KeysCuesHint, "Control+Shift+S turns the cursor sounds off and on.")                                          \
    /* The manual (Control+Shift+F1, the mod help group) */                                                         \
    X(ManualHint, "Control+Shift+F1 opens the manual; Control+F1 says the keys of each screen.")                    \
    X(KeysManual, "Control+Shift+F1 opens the mod's full manual in your browser.")                                  \
    X(KeysToggle, "Control+Shift+F12 turns the mod off and on.") \
    X(KeysRightClick, "Shift+Enter right-clicks the item: on a want or a fear it locks or unlocks it.")                \
    X(ManualOpening, "opening the manual in your browser")                                                          \
    X(ManualMissing, "the manual is missing: reinstall the mod")                                                    \
    X(ManualButton, "Sims 2 Accessibility manual")                                                                  \
    X(GroupModHelp, "mod help")                                                                                     \
    /* Find, problems, doors and windows, the camera's view (ported from the Sims 1 mod, 2026-11-02) */                \
    X(CategoryProblems, "problems")                                                                                    \
    X(CategoryPortals, "doors, windows and stairs")                                                                    \
    X(ConditionBroken, "broken")                                                                                       \
    X(ConditionDirty, "needs cleaning")                                                                                \
    X(ObjPuddle, "puddle")                                                                                             \
    X(ObjAshes, "ashes")                                                                                               \
    X(ObjFire, "fire")                                                                                                 \
    X(FindPrompt, "Find a thing of the lot: type part of its name. Up and Down go through what matches, Enter opens it, Escape cancels.")\
    X(FindCount, "%1$s: %2$d found")                                                                                   \
    X(FindCountOne, "%s: 1 found")                                                                                     \
    X(FindNoMatch, "%s: nothing matches")                                                                              \
    X(FindEmpty, "search empty")                                                                                       \
    X(FindTypeFirst, "Type part of a name first.")                                                                     \
    X(FindResults, "found: %s")                                                                                        \
    X(FindCancelled, "search cancelled")                                                                               \
    X(FindNotNow, "Finish placing first: Escape, then Control+F.")                                                     \
    X(KeysFind, "Control+F finds a thing of the lot by typing part of its name.")                                      \
    X(KeysPortalDelete, "Delete on a door or window of the lot's things removes it.")                                  \
    X(ZoomFar, "far view")                                                                                             \
    X(ZoomMedium, "medium view")                                                                                       \
    X(ZoomNear, "close view")                                                                                          \
    X(CameraFacing, "camera facing %s")                                                                                \
    X(CameraStatus, "camera: %1$s, facing %2$s")                                                                       \
    X(PortalRemoved, "%s removed")                                                                                     \
    X(PortalNotRemoved, "%s could not be removed")                                                                     \
    X(PortalNeedsHand, "To remove a door or window: build mode, hand tool.")                                           \
    X(ActionWithSim, "%1$s, with %2$s")                                                                                \
    X(DoorUsable, "Sims can walk through it")                                                                          \
    X(DoorBlocked, "Warning: Sims can't use this door, %s is in the way")                                              \
    X(DoorNoWay, "Warning: Sims can't get to this door from the lot's entrance")                                       \
    /* Mess names (ported from the Sims 1 mod, 2026-11-02) */                                                          \
    X(ObjRoaches, "cockroaches")                                                                                       \
    X(ObjTrashPile, "pile of trash")                                                                                   \
    X(ObjDigPile, "pile of dirt a dog dug up")                                                                         \
    X(ObjTaxi, "taxi")                                                                                                 \
    X(ObjCar, "car")                                                                                                   \
    X(BowlHasFood, "with food")                                                                                        \
    X(BowlEmpty, "empty")                                                                                              \
    X(LotSize, "%1$d by %2$d tiles")                                                                                   \
    /* Ported from the Sims 1 mod's tester feedback (2026-11-06) */                                                    \
    X(HourChanged, "it is %s")                                                                                         \
    X(HoursOn, "each new hour is said")                                                                                \
    X(HoursOff, "hours are no longer said")                                                                            \
    X(SocialEveryone, "conversations: everyone's")                                                                     \
    X(SocialWithFamily, "conversations: anyone with your family")                                                      \
    X(SocialFamilyOnly, "conversations: only your family's")                                                           \
    X(SocialNobody, "conversations: none, kept in the events")                                                         \
    X(ActionInterruptedWaits, "%1$s stopped %2$s for %3$s; it waits in the queue")                                     \
    X(NobodyReaches, "no Sim can reach it")                                                                            \
    X(SimsCanUse, "Sims can reach it")                                                                                 \
    X(MapNoWalls, "no walls")                                                                                          \
    X(MapLayerAll, "everything")                                                                                       \
    X(MapLayerObjects, "objects only")                                                                                 \
    X(MapLayerFloors, "floors only")                                                                                   \
    X(MapLayerWalls, "walls only")                                                                                     \
    X(MapLayerRooms, "rooms only")                                                                                     \
    X(KeysMapMore, "Walls, fences and windows stop the arrows; Alt with the arrows goes through. Comma and period choose what each step says: everything, objects, floors, walls or rooms.")\
    X(KeysPlacingWalls, "Walls, fences and windows stop the arrows; Alt with the arrows goes through. When moving an object, the first arrow starts where it stood.")\
    X(KeysLotNarration, "Control+T says each new hour of the clock, or stops. Control+Shift+N chooses whose conversations are said: anyone with your family, everyone, only your family, or nobody.")\
    X(SkillNeededForPromotion, "the next promotion needs %d")                                                          \
    X(SimLookUnknown, "%s: the mod has no description of this look")                                                   \
    X(LookHairDyed, "dyed hair")                                                                                       \
    X(LookSkinCustom, "custom")                                                                                        \
    X(LookSkinLight, "light")                                                                                          \
    X(LookSkinMedium, "medium")                                                                                        \
    X(LookSkinMediumDark, "medium dark")                                                                               \
    X(LookSkinDark, "dark")                                                                                            \
    X(LookSkinAlien, "alien")                                                                                          \
    X(LookSkinZombie, "zombie")                                                                                        \
    X(LookEyesCustom, "custom")                                                                                        \
    X(LookEyesAlien, "alien")                                                                                          \
    X(LookBodyHeavy, "heavy")                                                                                          \
    X(LookBodyFit, "fit")                                                                                              \
    X(LookOutfitNaked, "none")                                                                                         \
    X(LookOutfitMaternity, "maternity")                                                                                \
    /* Create a Sim's thumbnails: the words of the game's internal names (tools/cas_words.tsv) */                       \
    X(CasBald, "bald") \
    X(CasSemiBald, "balding") \
    X(CasShort, "short") \
    X(CasLong, "long") \
    X(CasMediumLength, "medium length") \
    X(CasSlicked, "slicked back") \
    X(CasGelled, "gelled") \
    X(CasCombed, "combed") \
    X(CasCombOver, "comb-over") \
    X(CasSpiky, "spiky") \
    X(CasCenterPart, "center part") \
    X(CasSidePart, "side part") \
    X(CasPunk, "punk") \
    X(CasFlipped, "flipped ends") \
    X(CasTucked, "tucked") \
    X(CasUntucked, "untucked") \
    X(CasHat, "hat") \
    X(CasCap, "cap") \
    X(CasBeanie, "knit hat") \
    X(CasEarmuffs, "earmuffs") \
    X(CasBucketHat, "bucket hat") \
    X(CasFedora, "fedora") \
    X(CasCowboy, "cowboy hat") \
    X(CasStraw, "straw") \
    X(CasBeret, "beret") \
    X(CasHelmet, "helmet") \
    X(CasWitch, "witch") \
    X(CasPompadour, "pompadour") \
    X(CasPuffs, "puffs") \
    X(CasPigtails, "pigtails") \
    X(CasBraids, "braids") \
    X(CasRocker, "rocker") \
    X(CasMohawk, "mohawk") \
    X(CasCloseCropped, "close-cropped") \
    X(CasBun, "bun") \
    X(CasPonytail, "ponytail") \
    X(CasHigh, "high") \
    X(CasLow, "low") \
    X(CasMop, "mop") \
    X(CasSimple, "plain") \
    X(CasFuzzy, "frizzy") \
    X(CasBarrette, "hair clip") \
    X(CasCurly, "curly") \
    X(CasWavy, "wavy") \
    X(CasFlowing, "flowing") \
    X(CasStraight, "straight") \
    X(CasAfro, "afro") \
    X(CasDreads, "dreadlocks") \
    X(CasCornrows, "cornrows") \
    X(CasBobCut, "bob") \
    X(CasBangs, "bangs") \
    X(CasUpdo, "updo") \
    X(CasTwist, "twisted") \
    X(CasChoppy, "choppy") \
    X(CasHeadband, "headband") \
    X(CasBandana, "bandana") \
    X(CasHood, "hood") \
    X(CasScarf, "scarf") \
    X(CasNaked, "nothing") \
    X(CasSwimwear, "swimwear") \
    X(CasBikini, "bikini") \
    X(CasSwimTrunks, "swim trunks") \
    X(CasPajamas, "pajamas") \
    X(CasBoxers, "boxers") \
    X(CasUnderwear, "underwear") \
    X(CasNightgown, "nightgown") \
    X(CasRobe, "robe") \
    X(CasTowel, "towel") \
    X(CasTShirt, "t-shirt") \
    X(CasShirt, "shirt") \
    X(CasPolo, "polo shirt") \
    X(CasShortSleeve, "short sleeves") \
    X(CasLongSleeve, "long sleeves") \
    X(CasSleeveless, "sleeveless") \
    X(CasCollar, "collar") \
    X(CasVNeck, "V-neck") \
    X(CasCrewNeck, "crew neck") \
    X(CasTurtleneck, "turtleneck") \
    X(CasTankTop, "tank top") \
    X(CasHalter, "halter top") \
    X(CasSweater, "sweater") \
    X(CasSweatshirt, "sweatshirt") \
    X(CasVest, "vest") \
    X(CasJacket, "jacket") \
    X(CasCoat, "coat") \
    X(CasOpen, "open") \
    X(CasClosed, "closed") \
    X(CasPants, "trousers") \
    X(CasJeans, "jeans") \
    X(CasShorts, "shorts") \
    X(CasSkirt, "skirt") \
    X(CasDress, "dress") \
    X(CasGown, "gown") \
    X(CasSuit, "suit") \
    X(CasTuxedo, "tuxedo") \
    X(CasOveralls, "overalls") \
    X(CasTracksuit, "tracksuit") \
    X(CasCargo, "cargo") \
    X(CasBaggy, "baggy") \
    X(CasTight, "tight") \
    X(CasFlared, "flared") \
    X(CasLeggings, "leggings") \
    X(CasBoots, "boots") \
    X(CasSneakers, "sneakers") \
    X(CasSandals, "sandals") \
    X(CasHeels, "heels") \
    X(CasUniform, "uniform") \
    X(CasApron, "apron") \
    X(CasBlouse, "blouse") \
    X(CasBelt, "belt") \
    X(CasTie, "tie") \
    X(CasPlaid, "plaid") \
    X(CasStriped, "striped") \
    X(CasFloral, "floral") \
    X(CasLeather, "leather") \
    X(CasTweed, "tweed") \
    X(CasKimono, "kimono") \
    X(CasMaternity, "maternity") \
    X(CasFormal, "formal") \
    X(CasAthletic, "athletic") \
    X(CasWaist, "at the waist") \
    X(CasEarring, "earring") \
    X(CasStud, "stud") \
    X(CasHoop, "hoop") \
    X(CasLarge, "large") \
    X(CasSmall, "small") \
    X(CasRing, "ring") \
    X(CasBracelet, "bracelet") \
    X(CasWatch, "watch") \
    X(CasNecklace, "necklace") \
    X(CasGlasses, "glasses") \
    X(CasSunglasses, "sunglasses") \
    X(CasRimless, "rimless") \
    X(CasFrame, "frame") \
    X(CasThin, "thin") \
    X(CasThick, "thick") \
    X(CasMustache, "mustache") \
    X(CasBeard, "beard") \
    X(CasGoatee, "goatee") \
    X(CasStubble, "stubble") \
    X(CasSideburns, "sideburns") \
    X(CasEyebrows, "eyebrows") \
    X(CasBushy, "bushy") \
    X(CasLipstick, "lipstick") \
    X(CasEyeshadow, "eyeshadow") \
    X(CasEyeliner, "eyeliner") \
    X(CasMakeup, "makeup") \
    X(CasBlush, "blush") \
    X(CasPale, "pale") \
    X(CasCostume, "costume") \
    X(CasVampire, "vampire") \
    X(CasZombie, "zombie") \
    X(CasWerewolf, "werewolf") \
    X(CasAlien, "alien") \
    X(CasPirate, "pirate") \
    X(CasChef, "chef") \
    X(CasClassic, "classic") \
    X(CasCute, "cute") \
    X(CasLogo, "logo") \
    X(CasPattern, "patterned") \
    X(CasCamo, "camouflage") \
    X(CasDark, "dark") \
    X(CasLight, "light") \
    X(CasBlack, "black") \
    X(CasWhite, "white") \
    X(CasGrey, "grey") \
    X(CasBrown, "brown") \
    X(CasRed, "red") \
    X(CasBlue, "blue") \
    X(CasNavy, "navy blue") \
    X(CasAqua, "turquoise") \
    X(CasGreen, "green") \
    X(CasYellow, "yellow") \
    X(CasOrange, "orange") \
    X(CasPink, "pink") \
    X(CasPurple, "purple") \
    X(CasBeige, "beige") \
    X(CasGold, "gold") \
    X(CasSilver, "silver") \
    X(CasEndLeft, "left end") \
    X(CasEndRight, "right end") \
    X(CasColourLabel, "colour") \
    X(CasBeardFull, "full beard") \
    X(CasBeardCircle, "moustache and chin beard") \
    X(CasBeardChin, "chin beard without moustache") \
    X(CasMoustache, "moustache") \
    X(CasSideburnsOnly, "sideburns") \
    X(CasStubbleLight, "light stubble") \
    X(CasStubbleMedium, "stubble") \
    X(CasStubbleHeavy, "heavy stubble") \
    X(CasStubbleMouthOnly, "only around the mouth and on the chin") \
    X(CasBeardSparse, "sparse, patchy hair") \
    X(CasBrowThin, "thin eyebrows") \
    X(CasBrowMedium, "eyebrows of medium thickness") \
    X(CasBrowThick, "thick eyebrows") \
    X(CasBrowSoft, "soft, lightly drawn hairs") \
    X(CasClothSleeveless, "sleeveless") \
    X(CasClothSleevesShort, "short sleeves") \
    X(CasClothSleevesElbow, "elbow-length sleeves") \
    X(CasClothSleevesThreeQuarter, "three-quarter sleeves") \
    X(CasClothSleevesLong, "long sleeves") \
    X(CasClothGloves, "gloves") \
    X(CasClothHighNeck, "neck covered") \
    X(CasClothLowNeckline, "low neckline") \
    X(CasClothStraps, "thin straps") \
    X(CasClothBareShoulders, "bare shoulders") \
    X(CasClothBareMidriff, "bare midriff") \
    X(CasClothOpenBack, "open back") \
    X(CasClothBackBulk, "something bulky at the back (hood, collar, cape or bag)") \
    X(CasClothTopHips, "falls over the hips") \
    X(CasClothTopThighs, "falls to mid-thigh") \
    X(CasClothVeryShort, "very short bottom, high on the thighs") \
    X(CasClothBareLegs, "bare legs") \
    X(CasClothShorts, "shorts") \
    X(CasClothShortsKnee, "knee-length shorts") \
    X(CasClothTrousersCalf, "calf-length trousers") \
    X(CasClothTrousersLong, "long trousers") \
    X(CasClothSkirtMini, "mini skirt") \
    X(CasClothSkirtAboveKnee, "skirt above the knee") \
    X(CasClothSkirtKnee, "knee-length skirt") \
    X(CasClothSkirtCalf, "calf-length skirt") \
    X(CasClothSkirtLong, "long skirt, to the ankles") \
    X(CasClothDressMini, "mini dress") \
    X(CasClothDressAboveKnee, "dress above the knee") \
    X(CasClothDressKnee, "knee-length dress") \
    X(CasClothDressCalf, "calf-length dress") \
    X(CasClothDressLong, "long dress, to the ankles") \
    X(CasClothOuterThigh, "long top layer down to mid-thigh") \
    X(CasClothOuterKnee, "long top layer down to the knee") \
    X(CasClothOuterCalf, "long top layer down to the calf") \
    X(CasClothOuterAnkle, "long top layer down to the ankles") \
    X(CasClothLegsCovered, "legs covered underneath") \
    X(CasClothLongerBack, "longer at the back") \
    X(CasClothPlain, "plain") \
    X(CasClothPatterned, "patterned") \
    X(CasClothStriped, "striped") \
    X(CasClothTopPart, "top:") \
    X(CasClothBottomPart, "bottom:") \
    X(CasClothFront, "front:") \
    X(CasClothBack, "back:") \
    X(CasClothColBlack, "black") \
    X(CasClothColWhite, "white") \
    X(CasClothColGrey, "grey") \
    X(CasClothColBrown, "brown") \
    X(CasClothColBeige, "beige") \
    X(CasClothColRed, "red") \
    X(CasClothColOrange, "orange") \
    X(CasClothColYellow, "yellow") \
    X(CasClothColGreen, "green") \
    X(CasClothColTurquoise, "turquoise") \
    X(CasClothColBlue, "blue") \
    X(CasClothColNavy, "navy blue") \
    X(CasClothColPurple, "purple") \
    X(CasClothColPink, "pink") \
    X(CasMakeShadeLight, "light %s") \
    X(CasMakeShadeDark, "dark %s") \
    X(CasMakeSheer, "sheer touch") \
    X(CasMakeGlitter, "glitter") \
    X(CasMakeWholeFace, "whole face") \
    X(CasMakeForehead, "forehead") \
    X(CasMakeAroundEyes, "around the eyes") \
    X(CasMakeCheeks, "cheeks") \
    X(CasMakeMouth, "mouth") \
    X(CasMakeChin, "chin and jaw") \
    X(CasMakeNeck, "neck") \
    X(CasMakeSpots, "small spots") \
    X(CasMakeThinLine, "thin line") \
    X(CasMakeWide, "wide") \
    X(CasGlassSun, "sunglasses") \
    X(CasGlassClear, "clear lenses") \
    X(CasGlassTinted, "tinted lenses") \
    X(CasGlassGoggles, "goggles") \
    X(CasGlassSnorkel, "diving mask and snorkel") \
    X(CasGlassMonocle, "monocle") \
    X(CasGlassEyePatch, "eye patch") \
    X(CasGlassMask, "mask") \
    X(CasGlassFangs, "fangs") \
    X(CasGlassRound, "round lenses") \
    X(CasGlassOval, "oval lenses") \
    X(CasGlassRect, "rectangular lenses") \
    X(CasGlassDrop, "drop-shaped lenses, aviator style") \
    X(CasGlassBig, "oversized") \
    X(CasGlassNarrow, "narrow") \
    X(CasGlassRimless, "rimless") \
    X(CasGlassThinFrame, "thin frame") \
    X(CasGlassThickFrame, "thick frame") \
    X(CasGlassFrameLabel, "frame:") \
    X(CasGlassLensLabel, "lenses:") \
    X(CasGlassTortoise, "tortoiseshell") \
    X(CasJewEarring, "earring") \
    X(CasJewBracelet, "bracelet") \
    X(CasJewWatch, "watch") \
    X(CasJewNecklace, "necklace") \
    X(CasJewChoker, "choker") \
    X(CasJewRing, "ring") \
    X(CasJewThumbRing, "thumb ring") \
    X(CasJewNose, "nose piercing") \
    X(CasJewLip, "lip piercing") \
    X(CasJewBrow, "eyebrow piercing") \
    X(CasJewLeft, "on the left") \
    X(CasJewRight, "on the right") \
    X(CasJewMiddle, "in the middle") \
    X(CasJewHoop, "hoop") \
    X(CasJewStud, "stud") \
    X(CasJewChandelier, "chandelier") \
    X(CasJewFan, "fan-shaped") \
    X(CasJewShell, "shells") \
    X(CasJewBeads, "beads") \
    X(CasJewChain, "chain") \
    X(CasJewCharm, "with a charm") \
    X(CasJewTooth, "with a tooth") \
    X(CasJewFlower, "with a flower") \
    X(CasJewGem, "with a stone") \
    X(CasJewShort, "close to the lobe") \
    X(CasJewLong, "hangs below the ear") \
    X(CasJewNeckShort, "close to the neck") \
    X(CasJewNeckLong, "down on the chest") \
    X(CasJewWide, "wide") \
    X(CasJewGold, "gold-coloured") \
    X(CasJewSilver, "silver-coloured") \
    X(CasJewStoneLabel, "stone:") \
    X(CasBodySlim, "slim") \
    X(CasBodyLarge, "heavy") \
    X(GroupFaceShapes, "%s: ready-made shapes") \
    X(GroupFaceShapesPlain, "ready-made shapes") \
    X(GroupFaceAdjust, "%s: fine adjustments") \
    X(GroupFaceAdjustPlain, "fine adjustments") \
    X(GroupCasHair, "hair styles") \
    X(GroupHairColour, "hair colour") \
    X(GroupOutfits, "outfits") \
    X(GroupFaceParts, "parts of the face") \
    X(GroupClothesParts, "tops, bottoms or full outfits") \
    X(GroupCollections, "collections") \
    X(GroupEyeColour, "eye colour") \
    X(GroupCoatColour, "coat colour") \
    X(GroupMarkings, "markings") \
    /* Create a Sim / Pet: each section its own group, 2026-12-07 */ \
    X(GroupPetParts, "parts of the pet") \
    X(GroupCosmeticsParts, "makeup, facial hair, glasses or jewellery") \
    X(GroupSkinTone, "skin tone") \
    X(GroupBodyShape, "body shape") \
    X(GroupPersonalityPages, "this step's pages") \
    X(CasPageAspiration, "aspirations page") \
    X(CasPageTurnOns, "turn-ons and turn-offs page") \
    X(GroupSimTools, "random Sim, saved Sims, biography") \
    X(GroupPetTools, "random pet, biography") \
    X(GroupNameField, "name") \
    X(GroupBiography, "biography") \
    X(GroupTurnOns, "turn-ons and turn-off") \
    X(GroupSpecies, "species") \
    X(GroupCoatType, "coat type") \
    X(GroupLayerButtons, "layer buttons") \
    X(GroupLayers, "layers") \
    X(GroupBodyOptions, "%s: choices") \
    X(GroupBodyOptionsPlain, "choices") \
    X(CasArchAverage, "average") \
    X(CasArchArchedBrows, "arched brows") \
    X(CasArchBigNose, "big nose") \
    X(CasArchBroadChin, "broad chin") \
    X(CasArchCloseSetEyes, "close-set eyes") \
    X(CasArchConcaveNose, "concave nose bridge") \
    X(CasArchConvexNose, "convex nose bridge") \
    X(CasArchDeepSetEyes, "deep-set eyes") \
    X(CasArchDownturnedEyes, "downturned eyes") \
    X(CasArchDownturnedMouth, "downturned mouth corners") \
    X(CasArchDroopingNose, "drooping nose tip") \
    X(CasArchFlatBrow, "flat brow ridge") \
    X(CasArchFlatCheekbones, "flat cheekbones") \
    X(CasArchFlatChin, "flat chin") \
    X(CasArchFlatNose, "flat nose") \
    X(CasArchFullCheeks, "full cheeks") \
    X(CasArchFullFace, "full face") \
    X(CasArchFullLips, "full lips") \
    X(CasArchGauntFace, "gaunt face") \
    X(CasArchHeavyBrow, "heavy brow ridge") \
    X(CasArchHighBrows, "high brows") \
    X(CasArchHighCheekbones, "high cheekbones") \
    X(CasArchHollowCheeks, "hollow cheeks") \
    X(CasArchJuttingChin, "jutting chin") \
    X(CasArchLargeEyes, "large eyes") \
    X(CasArchLongChin, "long chin") \
    X(CasArchLongFace, "long face") \
    X(CasArchLongNose, "long nose") \
    X(CasArchLowBrows, "low brows") \
    X(CasArchLowCheekbones, "low cheekbones") \
    X(CasArchNarrowFace, "narrow face") \
    X(CasArchNarrowJaw, "narrow jaw") \
    X(CasArchNarrowMouth, "narrow mouth") \
    X(CasArchNarrowNose, "narrow nose") \
    X(CasArchPointedChin, "pointed chin") \
    X(CasArchProminentEyes, "prominent eyes") \
    X(CasArchProminentForehead, "prominent forehead") \
    X(CasArchProminentNose, "prominent nose") \
    X(CasArchProtrudingMouth, "protruding mouth") \
    X(CasArchRecedingChin, "receding chin") \
    X(CasArchRecessedMouth, "recessed mouth") \
    X(CasArchRoundedJaw, "rounded jaw") \
    X(CasArchShortChin, "short chin") \
    X(CasArchShortFace, "short face") \
    X(CasArchShortNose, "short nose") \
    X(CasArchSlopingForehead, "sloping forehead") \
    X(CasArchSmallEyes, "small eyes") \
    X(CasArchSmallNose, "small nose") \
    X(CasArchSquareJaw, "square jaw") \
    X(CasArchSquintingEyes, "narrow eye opening") \
    X(CasArchStraightBrows, "straight brows") \
    X(CasArchStrongCheekbones, "prominent cheekbones") \
    X(CasArchTaperedChin, "tapered chin") \
    X(CasArchThinLips, "thin lips") \
    X(CasArchUpturnedEyes, "upturned eyes") \
    X(CasArchUpturnedMouth, "upturned mouth corners") \
    X(CasArchUpturnedNose, "upturned nose tip") \
    X(CasArchWideFace, "wide face") \
    X(CasArchWideJaw, "wide jaw") \
    X(CasArchWideMouth, "wide mouth") \
    X(CasArchWideNose, "wide nose") \
    X(CasArchWideOpenEyes, "wide-open eyes") \
    X(CasArchWideSetEyes, "wide-set eyes") \
    X(CasHairChinLength, "chin length") \
    X(CasHairShoulderLength, "shoulder length") \
    X(CasHairVeryLong, "very long, down the back") \
    X(CasHairShortFront, "short at the front") \
    X(CasHairLongerBack, "longer at the back") \
    X(CasHairOverEars, "over the ears") \
    X(CasHairEarsShowing, "ears showing") \
    X(CasHairTiedBack, "tied at the back") \
    X(CasHairTiedHigh, "tied up on top") \
    X(CasHairPiledHigh, "volume on top") \
    X(CasHairVoluminous, "voluminous") \
    X(CasHairTwoBunches, "two bunches") \
    X(CasHairLongStrip, "strip from front to back") \
    X(CasHairCloseToHead, "close to the head") \
    X(CasHairWideBrim, "wide brim") \
    X(CasHairPeakFront, "peak at the front") \
    X(CasHairTall, "tall") \
    X(CasHairRibbon, "ribbon") \
    X(CasHairFeather, "feather") \
    X(CasHairPompom, "pompom") \
    X(CasHairFlowers, "flowers") \
    X(CasHairTwoSideBuns, "two buns on the sides") \
    X(CasHairSeveralTones, "several shades") \
    X(CasHairLowBun, "low bun at the nape") \
    X(CasHairFramesFace, "framing the face") \
    X(CasHairNapeClear, "bare nape") \
    X(CasHairAsymmetric, "asymmetric, longer on one side") \
    X(CasHairClipBack, "hair clip at the back") \
    X(CasHairClipSide, "hair clip on the side") \
    X(CasHairClipTop, "hair clip on top") \
    X(CasHairDreads, "dreadlocks") \
    X(CasHairBraided, "braided") \
    X(CasHairFrizzy, "frizzy") \
    X(CasHairCurly, "curly") \
    X(CasHairWavy, "wavy") \
    X(CasHairOpen, "%1$s %2$s hair %3$s") \
    X(CasHairAnd, " and ") \
    X(CasHairComma, ", ") \
    X(CasHairStop, ".") \
    X(CasHairWearing, "on the head: %1$s") \
    X(CasHairAdjBlack, "black") \
    X(CasHairAdjBrown, "brown") \
    X(CasHairAdjBlond, "blond") \
    X(CasHairAdjRed, "red") \
    X(CasHairAdjGrey, "grey") \
    X(CasHairPShort, "cut short") \
    X(CasHairPClose, "cropped close to the head") \
    X(CasHairPChin, "falling to the chin") \
    X(CasHairPShoulders, "falling to the shoulders") \
    X(CasHairPLong, "falling down the back") \
    X(CasHairPVeryLong, "falling far down the back") \
    X(CasHairPMullet, "short in front and longer at the back") \
    X(CasHairPPonytail, "pulled back into a ponytail") \
    X(CasHairPLowBun, "gathered into a low bun at the nape") \
    X(CasHairPSideBuns, "gathered into two buns on the sides of the head") \
    X(CasHairPBunches, "tied in two bunches") \
    X(CasHairPTiedBack, "tied at the back of the head") \
    X(CasHairPTiedHigh, "gathered up on top of the head") \
    X(CasHairCFringe, "a fringe covers the forehead") \
    X(CasHairCFrame, "locks frame the face") \
    X(CasHairCNape, "the nape is left bare") \
    X(CasHairCAsym, "the cut is asymmetric, longer on one side") \
    X(CasHairCOverEars, "the hair covers the ears") \
    X(CasHairCEarsFree, "the ears stay uncovered") \
    X(CasHairCPiled, "volume rises on top") \
    X(CasHairCVolume, "the whole is full and voluminous") \
    X(CasHairCStrip, "a crest runs from the forehead to the nape") \
    X(CasHairCTones, "several shades mingle in it") \
    X(CasHairCDreads, "it is worn in dreadlocks") \
    X(CasHairCBraided, "it is braided") \
    X(CasHairCLenShoulders, "the lengths reach the shoulders") \
    X(CasHairCLenBack, "the lengths fall down the back") \
    X(CasHairCLenFarBack, "the lengths fall far down the back") \
    X(CasPetHeadLeft, "head, left side") \
    X(CasPetHeadRight, "head, right side") \
    X(CasPetSocks, "socks") \
    X(CasPetMuzzleTip, "muzzle tip") \
    X(CasPetInnerEars, "inner ears") \
    X(CasPetEarTips, "ear tips") \
    X(CasPetOcicat, "ocicat spots") \
    X(CasPetTail, "tail") \
    X(CasFirefighter, "firefighter") \
    X(CasTailored, "tailored") \
    X(CasHoundstooth, "houndstooth") \
    X(CasPoodleSkirt, "poodle skirt") \
    X(CasPetPoodle, "poodle cut") \
    X(CasPetFloppy, "floppy") \
    X(CasPetUpright, "upright") \
    X(CasPetBrush, "bushy") \
    X(CasPetSpitz, "curled over the back") \
    X(CasPetNeon, "neon") \
    X(CasPetBrightRed, "bright red") \
    X(CasPetMediumBrown, "medium brown") \
    X(CasPetStars, "stars") \
    X(CasPetBrindle, "brindle") \
    X(CasPetZebra, "zebra stripes") \
    X(CasPetSpeckles, "speckles") \
    X(CasPetDalmatian, "dalmatian spots") \
    X(CasPetWolfType, "wolf type") \
    X(CasPetTabby, "tabby") \
    X(CasPetDoberman, "doberman markings") \
    X(CasPetSpots, "spots") \
    X(CasPetHead, "head") \
    X(CasPetBackRump, "back and rump") \
    X(CasPetWholeBody, "whole body") \
    X(CasPetHound, "hound type") \
    X(CasPetMuscular, "muscular, fighting dog type") \
    X(CasPetSprinterType, "slender, sprinter type") \
    X(CasPetHeavy, "heavy") \
    X(CasPetBlocky, "blocky") \
    X(CasPetPushedIn, "pushed-in face") \
    X(CasPetTapered, "tapered") \
    X(CasPetStandard, "standard") \
    X(CasPetDiagonal, "diagonal stripes") \
    X(CasPetHearts, "hearts") \
    X(CasPetBones, "bones") \
    X(CasPetPaws, "paw prints") \
    X(CasPetSmooth, "smooth") \
    X(CasPetCoatFlowing, "flowing coat") \
    X(CasPetCoatFurry, "furry coat") \
    X(CasPetCoatSmooth, "smooth coat") \
    X(CasPetCoatCurly, "curly coat") \
    X(CasPetCoatShaggy, "shaggy coat") \
    X(CasModPetHeadBigger, "bigger head") \
    X(CasModPetHeadSmaller, "smaller head") \
    X(CasModPetHeadNarrow, "narrower head") \
    X(CasModPetHeadWide, "wider head") \
    X(CasModPetSkullBig, "bigger skull") \
    X(CasModPetSkullSmall, "smaller skull") \
    X(CasModPetSkullNarrow, "narrower skull") \
    X(CasModPetSkullWide, "wider skull") \
    X(CasModPetFaceHigh, "face higher") \
    X(CasModPetFaceLow, "face lower") \
    X(CasModPetFaceNarrow, "narrower face") \
    X(CasModPetFaceWide, "wider face") \
    X(CasModPetCheeks, "fuller cheeks") \
    X(CasModPetBrowBack, "brow further back") \
    X(CasModPetBrowForward, "brow further forward") \
    X(CasModPetEyesClose, "eyes closer together") \
    X(CasModPetEyesWide, "eyes further apart") \
    X(CasModPetEyesIn, "eyes set deeper") \
    X(CasModPetEyesOut, "eyes set further out") \
    X(CasModPetEyesLarge, "larger eyes") \
    X(CasModPetEyesSmall, "smaller eyes") \
    X(CasModPetOrbitsBack, "eye sockets further back") \
    X(CasModPetOrbitsForward, "eye sockets further forward") \
    X(CasModPetOrbitsUp, "eye sockets higher") \
    X(CasModPetOrbitsDown, "eye sockets lower") \
    X(CasModPetSnoutLong, "longer snout") \
    X(CasModPetSnoutFlat, "flatter snout") \
    X(CasModPetSnoutNarrow, "narrower snout") \
    X(CasModPetSnoutWide, "wider snout") \
    X(CasModPetSnoutTall, "taller snout") \
    X(CasModPetSnoutPushedIn, "pushed-in snout") \
    X(CasModPetSnoutPointy, "pointier snout") \
    X(CasModPetNoseBack, "nose further back") \
    X(CasModPetNoseForward, "nose further forward") \
    X(CasModPetNoseFlat, "flatter nose") \
    X(CasModPetNoseNarrow, "narrower nose") \
    X(CasModPetNoseWide, "wider nose") \
    X(CasModPetNoseTall, "taller nose") \
    X(CasModPetNoseBridge, "higher nose bridge") \
    X(CasModPetJawNarrow, "narrower jaw") \
    X(CasModPetJawWide, "wider jaw") \
    X(CasModPetJowlsUp, "jowls lifted") \
    X(CasModPetJowlsDown, "hanging jowls") \
    X(CasModPetEarsUpShort, "short pricked ears") \
    X(CasModPetEarsUpLong, "long pricked ears") \
    X(CasModPetEarsUpClipped, "clipped pricked ears") \
    X(CasModPetEarsFlopShort, "short floppy ears") \
    X(CasModPetEarsFlopLong, "long floppy ears") \
    X(CasModPetEarsLabrador, "hanging ears, like a labrador") \
    X(CasModPetEarsShort, "shorter ears") \
    X(CasModPetEarsLong, "longer ears") \
    X(CasModPetNeckThick, "thicker neck") \
    X(CasModPetNeckThin, "thinner neck") \
    X(CasModPetFrontThick, "heavier front legs") \
    X(CasModPetFrontThin, "thinner front legs") \
    X(CasModPetHindThick, "heavier hind legs") \
    X(CasModPetHindThin, "thinner hind legs") \
    X(CasModPetMiddleThick, "heavier middle") \
    X(CasModPetMiddleThin, "thinner middle") \
    X(CasModPetChestHeavy, "heavier chest") \
    X(CasModPetChestThin, "thinner chest") \
    X(CasModPetPawsBig, "bigger paws") \
    X(CasModPetPawsSmall, "smaller paws") \
    X(CasModPetRearPawsBig, "bigger hind paws") \
    X(CasModPetRearPawsSmall, "smaller hind paws") \
    X(CasModPetSprinter, "slender, like a sprinter") \
    X(CasModPetWolf, "sturdy, like a wolf") \
    X(CasModPetTailThickness, "tail thickness") \
    X(CasModPetTailThick, "thicker tail") \
    X(CasModPetTailThin, "thinner tail") \
    X(GridPage, "page %d of %d") \
    X(CasNoFirstName, "The first name is empty.") \
    X(CasPointsLeftWarning, "%d personality points are left to give.") \
    X(CasDoneAgain, "Press Enter again to finish anyway.") \
    X(FindPromptScreen, "Find: type words of a choice shown, such as a colour or a style. The arrows go through the matches, Enter chooses, Escape goes back. Only the page shown is searched.") \
    X(KeysCreateSim, "In Create a Sim: Left and Right turn a grid's page; Tab into a group lands on what is chosen; Control+F finds a choice shown by its words; Control+Shift+E says what the Sim looks like, as it does after each choice; Done warns once when the first name or personality points are missing.") \
    X(CasModCheekSize, "cheek size") \
    X(CasModCheekboneDepth, "cheekbones, forward or back") \
    X(CasModCheekboneSize, "cheekbone size") \
    X(CasModCheekboneHeight, "cheekbones, higher or lower") \
    X(CasModEarSize, "ear size") \
    X(CasModFaceFullness, "face, gaunt or full") \
    X(CasModFaceDepth, "face, drawn in or pushed out") \
    X(CasModFaceLength, "face, short or long") \
    X(CasModLowerFaceWidth, "lower face width") \
    X(CasModUnderChin, "under the chin, up or down") \
    X(CasModUpperFaceWidth, "upper face width") \
    X(CasModBrowArch, "brow arch") \
    X(CasModBrowDepth, "brow, in or out") \
    X(CasModBrowRidge, "brow ridge shape") \
    X(CasModBrowTilt, "brow tilt") \
    X(CasModBrowThickness, "brow thickness") \
    X(CasModBrowHeight, "brow, higher or lower") \
    X(CasModForehead, "forehead, in or out") \
    X(CasModEyeSpacing, "eyes, closer together or farther apart") \
    X(CasModEyeDepth, "eyes, deep set or not") \
    X(CasModEyeSize, "eye size") \
    X(CasModEyeSquint, "eye squint") \
    X(CasModEyeWidth, "eye width") \
    X(CasModEyelashSize, "eyelash size") \
    X(CasModEyeTilt, "eye tilt") \
    X(CasModEyeHeight, "eyes, higher or lower") \
    X(CasModRoundEyes, "round eyes") \
    X(CasModEyeSockets, "eye sockets, higher or lower") \
    X(CasModBridgeCurve, "nose bridge curve") \
    X(CasModBridgeDepth, "nose bridge, in or out") \
    X(CasModBridgeWidth, "nose bridge width") \
    X(CasModNoseDepth, "nose, in or out") \
    X(CasModNoseLength, "nose length") \
    X(CasModNoseSize, "nose size") \
    X(CasModNoseTipTurn, "nose tip turn") \
    X(CasModNoseTipHeight, "nose tip, up or down") \
    X(CasModNoseTurnedUp, "nose, turned up or down") \
    X(CasModNoseHeight, "nose, higher or lower") \
    X(CasModNoseWidth, "nose width") \
    X(CasModNostrilWidth, "nostril width") \
    X(CasModLipThickness, "lip thickness") \
    X(CasModLowerLipPinch, "lower lip pinch") \
    X(CasModLowerLipThickness, "lower lip thickness") \
    X(CasModMouthCorners, "mouth corners, down or up") \
    X(CasModMouthCornerDepth, "mouth corners, forward or back") \
    X(CasModMouthDepth, "mouth, in or out") \
    X(CasModMouthHeight, "mouth, higher or lower") \
    X(CasModMouthWidth, "mouth width") \
    X(CasModUpperLipPinch, "upper lip pinch") \
    X(CasModUpperLipThickness, "upper lip thickness") \
    X(CasModChinDepth, "chin, in or out") \
    X(CasModChinPoint, "chin point") \
    X(CasModChinHeight, "chin, up or down") \
    X(CasModJawDepth, "jaw, in or out") \
    X(CasModJawShape, "jaw, square or angled") \
    X(CasModJawTaper, "jaw taper") \
    X(CasModJawWidth, "jaw width") \
    X(KeysLook, "Control+Shift+E says what a Sim looks like: the Sim focused among the lot's things, else the selected one; in Create a Sim, the Sim being made.")\
    X(KeysAnimation, "Control+Shift+A says what a Sim's body is doing, from the game's animations: the Sim focused among the lot's things, else the selected one.")\
    X(AnimWalking, "walking")                                                                                          \
    X(AnimNone, "%s: no animation running")                                                                            \
    X(SeatFor, "to use %s sitting down")                                                                               \
    X(OnSurface, "on %s")                                                                                              \
    X(UsedFromSeat, "used from %s")                                                                                    \
    X(KeysShowFocusThings, "With it on, the mouse pointer also goes to the lot's thing in focus.")                     \
    /* Placing: where it fits, its parts; catalog sizes and pages */                                                   \
    X(FitsTurned, "fits when turned, %s")                                                                              \
    X(NearestFit, "nearest fit %1$s, %2$s")                                                                            \
    X(NoFitNearby, "fits nowhere within %d tiles")                                                                     \
    X(CursorCorner, "cursor at its %s corner")                                                                         \
    X(CursorEdge, "cursor on its %s edge")                                                                             \
    X(CursorMiddle, "cursor inside it")                                                                                \
    X(ObjectExtends, "it extends %s")                                                                                  \
    X(ProductSize, "%1$d by %2$d tiles")                                                                               \
    X(NoNextPage, "last page")                                                                                         \
    X(NoPreviousPage, "first page")                                                                                    \
    X(KeysCatalogPages, "In the catalogs of buy and build mode, Up and Down go through the products, Left and Right turn the pages.")\
    X(KeysCatalogBack, "In buy mode, Backspace goes back from a subcategory to the categories.")\
    X(LightLevel, "light %d%%")                                                                                        \
    /* Rewards */                                                                                                      \
    X(CannotAfford, "can't afford")                                                                                    \
    X(RewardPrice, "%s aspiration points")                                                                             \
    X(RewardCareer, "career: %s")                                                                                      \
    X(RewardLocked, "locked")                                                                                          \
    X(LtaOwned, "owned")                                                                                               \
    X(LtaChosen, "chosen, bought on Accept")                                                                           \
    X(LtaAvailable, "not chosen")                                                                                      \
    X(LtaLevel, "level %d")                                                                                            \
    X(MemoryGood, "good memory")                                                                                       \
    X(MemoryBad, "bad memory")                                                                                         \
    X(WantLocked, "locked")                                                                                            \
    X(WantUnlocked, "unlocked")                                                                                        \
    X(KeysButton, "Keys for this screen")                                                                              \
    /* Create a Pet, 2026-12-07 */                                                                                     \
    X(GroupCoatLayers, "coat layers") \
    X(GroupLayerList, "the coat's layers") \
    X(PetLayer, "layer %d") \
    X(PetColCream, "cream") \
    X(PetColGinger, "ginger") \
    X(PetColSilver, "silver") \
    X(PetColGolden, "golden") \
    X(PetColBlueGrey, "blue-grey") \
    X(PetColDarkGrey, "dark grey") \
    X(PetColDarkBrown, "dark brown") \
    X(PetColLightBrown, "light brown") \
    X(PetColLightGreen, "light green") \
    X(PetColNeonYellow, "neon yellow") \
    X(PetColNeonGreen, "neon green") \
    X(PetColGoofy, "fancy purple and pink") \
    X(PetColDarkBlue, "dark blue") \
    X(PetColDarkGreen, "dark green") \
    X(PetColLightBlue, "light blue") \
    X(PetColHazel, "hazel, brown and green") \
    X(PetMarkBack, "back") \
    X(PetEdgeSharp, "sharp edge") \
    X(PetEdgeSoft, "soft edge") \
    X(PetEdgeBlurred, "blurred") \
    X(PetSizeLarge, "large size") \
    X(PetSizeMedium, "medium size") \
    X(PetSizeSmall, "small size") \
    X(PetVariant1, "version 1") \
    X(PetVariant2, "version 2") \
    X(PetVariant3, "version 3") \
    X(PetMarkBanditMask, "bandit mask around the eyes") \
    X(PetMarkBelly, "belly") \
    X(PetMarkBellyChest, "belly and chest") \
    X(PetMarkBellyLegs, "belly and legs") \
    X(PetMarkUnderside, "underside") \
    X(PetMarkBoot, "boot, the lower leg") \
    X(PetMarkBootPaw, "boot down over the paw") \
    X(PetMarkSock, "sock") \
    X(PetMarkPaw, "paw") \
    X(PetMarkLeg, "whole leg") \
    X(PetSideFrontLeft, "front left") \
    X(PetSideFrontRight, "front right") \
    X(PetSideHindLeft, "back left") \
    X(PetSideHindRight, "back right") \
    X(PetSideLeft, "left") \
    X(PetSideRight, "right") \
    X(PetMarkChin, "chin") \
    X(PetMarkEar, "ear") \
    X(PetMarkEarTip, "ear tip") \
    X(PetMarkEars, "ears") \
    X(PetMarkElder, "grey hairs of old age") \
    X(PetMarkFace, "face") \
    X(PetMarkGShepherd, "German shepherd markings") \
    X(PetMarkHeadCap, "cap over the top of the head") \
    X(PetMarkMuzzle, "muzzle") \
    X(PetMarkNeck, "neck") \
    X(PetMarkPanda, "panda markings") \
    X(PetMarkRottweiler, "rottweiler markings") \
    X(PetMarkSidePatch, "patch on the side") \
    X(PetMarkTabbyStripes, "tabby stripes") \
    X(PetMarkTailTip, "tail tip") \
    X(PetMarkThroat, "throat") \
    X(PetMarkTopBlend, "darker top, blended") \
    X(PetMarkWolf, "wolf markings") \
    X(PetCollarDots, "polka dots") \
    X(PetCollarNylon, "nylon") \
    X(PetCollarSmiley, "smiley faces") \
    X(PetCollarVertical, "vertical stripes") \
    X(PetCollarBuckle, "buckle") \
    X(PetCollarNoBuckle, "no buckle") \
    X(PetEarsUp, "upright ears") \
    X(PetEarsFloppy, "floppy ears") \
    X(PetTailLong, "long tail") \
    X(PetTailShort, "short tail") \
    X(PetTailLongBushy, "long bushy tail") \
    X(PetTailShortBushy, "short bushy tail") \
    X(PetTailCurled, "tail curled over the back") \
    X(PetTailCurledBushy, "bushy tail curled over the back") \
    X(PetTailLongFlowing, "long tail with flowing fur") \
    X(PetFurAiredale, "Airedale terrier fur") \
    X(PetFurAkita, "Akita or malamute fur") \
    X(PetFurBernese, "Bernese mountain dog fur") \
    X(PetFurChow, "chow-chow fur") \
    X(PetFurCollie, "collie fur") \
    X(PetFurRetriever, "golden retriever fur") \
    X(PetFurShepherd, "German shepherd fur") \
    /* Sim panel, 2026-12-07 */                                                                                        \
    X(JobFriendsMissing, "%s: %d, %d more needed for the next promotion")                                              \
    X(NoBio, "no bio written")                                                                                         \
    X(KeysPlacingFloors, "Alt with Page Up and Page Down: the floor above or below. The arrows follow the floor on their own, out of a house onto the yard and back; the floor is said when it changes.") \
    /* Create a Sim's face sliders, 2026-12-07 */                                                                      \
    X(CasSliderNeutral, "neutral")                                                                                     \
    X(CasSliderPlus, "plus %1$d of %2$d")                                                                              \
    X(CasSliderMinus, "minus %1$d of %2$d")                                                                            \
    X(CasShapeAmount, "%d percent")                                                                                    \
    X(KeysFaceSliders, "On the face page, Left and Right move a fine adjustment's slider, Shift by a bigger step, Home and End to its ends; on a ready-made shape they change how much of it is applied, Enter adds a little as a click does.") \
    /* Create a Sim's ready-made heads (tools/cas_heads.py) */                                                         \
    X(CasHeadHairStyle, "hair style")                                                                                  \
    /* Create a Sim's faces told in sentences (tools/cas_face_words.py) */                                             \
    X(FwSlightly, "slightly %s") \
    X(FwVery, "very %s") \
    X(FwAnd, "%s and %s") \
    X(FwClauseSep, "; ") \
    X(FwSentenceEnd, ".") \
    X(FwFace, "%s face") \
    X(FwForehead, "%s forehead") \
    X(FwBrowsMain, "%s eyebrows") \
    X(FwEyes, "eyes, %s") \
    X(FwEyesLarge1, "fairly large eyes, %s") \
    X(FwEyesLarge2, "large eyes, %s") \
    X(FwEyesLarge3, "very large eyes, %s") \
    X(FwEyesSmall1, "fairly small eyes, %s") \
    X(FwEyesSmall2, "small eyes, %s") \
    X(FwEyesSmall3, "very small eyes, %s") \
    X(FwNose, "nose, %s") \
    X(FwNoseBig1, "fairly big nose, %s") \
    X(FwNoseBig2, "big nose, %s") \
    X(FwNoseBig3, "very big nose, %s") \
    X(FwNoseSmall1, "fairly small nose, %s") \
    X(FwNoseSmall2, "small nose, %s") \
    X(FwNoseSmall3, "very small nose, %s") \
    X(FwMouth, "%s mouth") \
    X(FwChin, "%s chin") \
    X(FwCheekbones, "with %s cheekbones") \
    X(FwCheeks, "with %s cheeks") \
    X(FwBrowRidge, "with %s brow ridge") \
    X(FwBrows, "under %s eyebrows") \
    X(FwBridge, "with %s bridge") \
    X(FwTip, "with %s tip") \
    X(FwLips, "with %s lips") \
    X(FwSmile, "with %s smile") \
    X(FwCorners, "with %s corners") \
    X(FwJaw, "on %s jaw") \
    X(FwFaceOval, "oval") \
    X(FwFaceRound, "round") \
    X(FwFaceSquare, "square") \
    X(FwFaceHeart, "heart-shaped") \
    X(FwFaceLong, "long") \
    X(FwFaceShort, "short") \
    X(FwFaceWide, "broad") \
    X(FwFaceNarrow, "narrow") \
    X(FwFaceFull, "full") \
    X(FwFaceGaunt, "gaunt") \
    X(FwCheekbonesHigh, "high") \
    X(FwCheekbonesLow, "low") \
    X(FwCheekbonesProminent, "prominent") \
    X(FwCheekbonesFlat, "flat") \
    X(FwCheeksHollow, "hollow") \
    X(FwCheeksFull, "full") \
    X(FwForeheadDomed, "domed") \
    X(FwForeheadSloping, "sloping") \
    X(FwBrowRidgeHeavy, "heavy") \
    X(FwBrowRidgeSmooth, "smooth") \
    X(FwBrowsHigh, "high-set") \
    X(FwBrowsLow, "low") \
    X(FwBrowsArched, "arched") \
    X(FwBrowsStraight, "straight") \
    X(FwBrowsThin, "thin") \
    X(FwBrowsThick, "thick") \
    X(FwEyesAlmond, "almond-shaped") \
    X(FwEyesRound, "round") \
    X(FwEyesWideSet, "wide-set") \
    X(FwEyesCloseSet, "close-set") \
    X(FwEyesDeepSet, "deep-set") \
    X(FwEyesProminent, "prominent") \
    X(FwEyesDownturned, "downturned") \
    X(FwEyesUpturned, "upturned") \
    X(FwEyesAverage, "of average size") \
    X(FwNoseLong, "long") \
    X(FwNoseShort, "short") \
    X(FwNoseNarrow, "narrow") \
    X(FwNoseWide, "wide") \
    X(FwNoseProminent, "prominent") \
    X(FwNoseFlat, "flat") \
    X(FwNoseStraight, "straight") \
    X(FwBridgeCurved, "curved") \
    X(FwBridgeHollow, "hollow") \
    X(FwTipUpturned, "upturned") \
    X(FwTipDrooping, "drooping") \
    X(FwMouthWide, "wide") \
    X(FwMouthSmall, "small") \
    X(FwMouthForward, "forward-set") \
    X(FwMouthRecessed, "recessed") \
    X(FwMouthAverage, "average") \
    X(FwLipsFull, "full") \
    X(FwLipsThin, "thin") \
    X(FwSmileUpturned, "upturned") \
    X(FwCornersDownturned, "downturned") \
    X(FwChinPointed, "pointed") \
    X(FwChinSquare, "square") \
    X(FwChinDelicate, "delicate") \
    X(FwChinBroad, "broad") \
    X(FwChinReceding, "receding") \
    X(FwChinStrong, "strong") \
    X(FwChinLong, "long") \
    X(FwChinShort, "short") \
    X(FwChinAverage, "average") \
    X(FwJawSquare, "square") \
    X(FwJawRounded, "rounded") \
    X(FwJawWide, "wide") \
    /* House overview (Ctrl+Shift+L) */                                                                                \
    X(HouseRoomItem, "%1$s, %2$d tiles")                                                                               \
    X(HouseRoomItemOne, "%s, 1 tile")                                                                                  \
    X(HouseNone, "No house yet: the lot is all outdoors, %d tiles")                                                    \
    X(HouseSummary, "The house: %1$d floors, %2$d rooms, %3$d tiles indoors; %4$d tiles outdoors")                     \
    X(HouseSummaryOneFloor, "The house: one floor, %1$d rooms, %2$d tiles indoors; %3$d tiles outdoors")               \
    X(HouseSummaryOneRoom, "The house: one room, %1$d tiles; %2$d tiles outdoors")                                     \
    X(HouseFloorRooms, "floor %1$d: %2$s")                                                                             \
    X(NeedToilet, "a toilet")                                                                                          \
    X(NeedWash, "a shower or bath")                                                                                    \
    X(NeedFridge, "a fridge")                                                                                          \
    X(NeedStove, "a stove")                                                                                            \
    X(NeedPhone, "a phone")                                                                                            \
    X(NeedSmokeAlarm, "a smoke alarm")                                                                                 \
    X(HouseMissing, "missing: %s")                                                                                     \
    X(HouseBeds, "beds for %1$d of %2$d Sims")                                                                         \
    X(HouseClosedRooms, "no way in: %s")                                                                               \
    X(HouseUnreachable, "Sims cannot reach: %s")                                                                       \
    X(HouseDark, "dark, with no window or lamp: %s")                                                                   \
    X(HouseAllGood, "nothing missing, nothing blocked")                                                                \
    X(HouseToCheck, "%d things to check: Control+Up reads them")                                                       \
    X(HouseToCheckOne, "1 thing to check: Control+Up reads it")                                                        \
    /* Wallpaper cursor */                                                                                             \
    X(PaperPlan, "Enter papers every wall of %s")                                                                      \
    X(PaperNoWalls, "this room has no walls to paper")                                                                 \
    X(PaperDone, "room papered, %d wall sides")                                                                        \
    X(PaperStripped, "wallpaper taken off, %d wall sides")                                                             \
    X(PaperNoStart, "wallpaper goes on whole rooms: no start is needed")                                               \
    X(KeysPaperCursor, "Arrows move the cursor one tile, with Shift five; each tile says its room. Enter papers every wall of the room under the cursor, inside that room; on the outdoors, the outside walls. Control+Enter takes the wallpaper off the room's walls. R says everything, Home goes back to the selected Sim, Escape leaves the cursor.")\
    X(FwJawNarrow, "narrow") \
