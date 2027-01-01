# The unit limit

The original game has room for 2500 units. OpenSHC derives every number that depends on that limit from one build
option, `OPENSHC_MAX_UNITS`, so that a build can have more. Stronghold Crusader Extreme raised the same limit to
10000. The default, 2500, builds byte for byte the same game as before the option existed.

To build one, set the option when the build folder is configured, for example with a preset of your own in
`CMakeUserPresets.json`:

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "Release10000",
      "inherits": "Release",
      "cacheVariables": { "CMAKE_BUILD_TYPE": "Release", "OPENSHC_MAX_UNITS": "10000" }
    }
  ],
  "buildPresets": [
    { "name": "Release10000", "inherits": "Release", "configurePreset": "Release10000" }
  ]
}
```

and `build.bat Release10000`.

## What grows with it

The limit is the number of unit slots in `UnitsState::units`; slot 0 is never used. Three counts follow it:

- **The units.** Every loop over the units, `UnitsState::maxUnitCount` where it is reset, the slot lists
  (`unusedUnitIDArray`) and the ten hotkey groups (`UnitSelectionHotKeyEntry`, one slot per unit).
- **The tribes**, the groups the units move and fight in: `OPENSHC_MAX_TRIBES`, by default half the unit slots as in
  the original (1250 of 2500), and every loop over them. Crusader Extreme kept 1250 tribes; set
  `OPENSHC_MAX_TRIBES` to 1250 for that.
- **The enemies a player notices**: `OPENSHC_MAX_NOTICED_ENEMIES`, by default one per unit slot as in the original.
  `recomputeTroopValuesForPlayer` lists every enemy unit of a player in `PlayerData::enemyIDArray`, with its UID in
  `MapAndTimeState::playerEnemenyUnitUIDShortList`, and the units look for their targets in that list. Once it is
  full, further enemies replace random entries, so a smaller list still works, but each unit then sees only part of
  the enemy army. Crusader Extreme kept 2500; set `OPENSHC_MAX_NOTICED_ENEMIES` to 2500 for that.

A selection, and the units of a tribe, are bitmasks of one bit per unit slot in 16-bit words: 200 words in the
original, which hold 3200 bits; `(OPENSHC_MAX_UNITS + 15) / 16` above that (625 at 10000, as in Crusader Extreme).
`Tribe` therefore grows with the unit limit as well as the tribes.

## The size of an army

In a skirmish or multiplayer game the original limits every player's army as well: 2400 soldiers divided by the living
players, minus 40, which is 260 each with eight players (`computeArmySizeLimit`). Crusader Extreme divides 9900. A build
with more unit slots than the original has no such limit, so a player can recruit as long as there are peasants, gold and
unit slots. All players share the slots: when they are full, nobody gets new peasants.

`OPENSHC_SHARED_ARMY_LIMIT=1` keeps the original's limit in such a build, and `0` takes it out of any other. All players
of a multiplayer game need the same setting, which the lobby checks.

With so many soldiers under way, more than 2000 can stand on one tile, which the original cannot handle: its list of the
tile's units breaks. `OPENSHC_UNITS_PER_TILE` is that number, and follows the unit slots.

## The constants

`CMakeLists.txt` passes the options to the compiler. `src/precomp/CompileMacros.h` derives everything else from them.
They are macros rather than enumerators or constants in a header of their own, because either would change the code
of functions that do not use them.

| macro | original | meaning |
|-------|---------:|---------|
| `OPENSHC_MAX_UNITS` | 2500 | the unit slots |
| `OPENSHC_MAX_TRIBES` | 1250 | the tribes |
| `OPENSHC_MAX_NOTICED_ENEMIES` | 2500 | the enemy units each player notices |
| `OPENSHC_UNIT_LIMIT_IS_ORIGINAL` | 1 | whether all three are the original's; the sizes the structure asserts check apply only then |
| `OPENSHC_UNIT_BITMASK_WORDS` | 200 | the words of a selection's or a tribe's bitmask |
| `OPENSHC_GAME_COMMAND_PARAMETERS_SIZE` | 1260 | the parameters a `GameCommand` holds for a later tick; the selection command is the largest |
| `OPENSHC_MAP_AND_TIME_SYNC_PARTS` | 18 | the full parts of 14566 bytes the desync check splits the map and time state into |
| `OPENSHC_MAP_AND_TIME_SYNC_LAST_PART_BYTES` | 16 | the part after them |
| `OPENSHC_COMMAND_BUFFER_SIZE` | 61000 | the parameters of an immediate command, and so the size of a network packet |
| `OPENSHC_FILE_BUFFER_SIZE` | 6000000 | the buffer a map or saved game is read and written through |

The structures that hold units, tribes or enemies assert their original size only while
`OPENSHC_UNIT_LIMIT_IS_ORIGINAL` holds, and the offsets in their header comments are the original's:
`UnitsState`, `Tribe`, `TribesState`, `PlayerData`, `MapAndTimeState`, `UnitSelectionHotKeyEntry`,
`GameStateStructures`, `GameSynchronyState`, `GameCommand`, `Packet`, `PrefixedPacket` and `PacketUnion`.

## Multiplayer

The desync check hashes every unit, every tribe and every player, and the hashes a player shares after a desync
(`ShareDesyncedHashes`) hold one per unit slot and one per tribe. A resync sends one tribe or one player's data at a
time (`SendResyncTribe`, `SendResyncPlayerData`) and the map and time state in parts (`SendResyncMapAndTimeState`),
and the parts grow in number with the enemy lists in it. All of these take their sizes from the structures, and the
buffer for immediate commands and the network packet grow with the largest of them. Only builds with the same unit
limit can play together.

## Maps and saved games

The sections of a map or saved game that hold the units (1015), the tribes (1016), the players (1022), the map and time
state (1023) and the hotkey groups (1099) are larger with another unit limit, and the section table in
`DAT_MapDefinedData` takes their sizes from the structures. `readMapOrSavFile` converts the sections of files with other
limits as it reads them: each record keeps its fields, and its list of units, bitmask words or enemies is followed by empty
entries (`-1` for a hotkey slot, `0` otherwise). [The size of the map](map-size.md#maps-and-saved-games-of-other-sizes)
describes which files can be read. The maps of versions below 169, whose tribes are smaller still, are read as the original
reads them, and `upgradeTribeArrayLayoutForMapVersion` widens their 1250 tribes.

A file written by a build with another unit limit is not one the original can read. A file that uses more units or tribes
than the build has gives an empty map.

## What did not change

These are 2500 or 1250 in the code but are not the unit limit:

- the 2500 ms the keep's and the granary's tax and ration buttons wait, the length of the intro logos, the passes of
  `Skirmish_SortAIOpponentOrder`, and the 2500 added to the battle level in `playRandomAmbientMusic`;
- the distances in `MenuItemActionHandler_InGameMenu_UnitSelectionAndControls`;
- the old-format tribe layout in `upgradeTribeArrayLayoutForMapVersion` (620-byte records with 100 bitmask words).

These lists have their own capacity and are unchanged: the outpost tribes of `AICState` (1000), the AI's tribes of a
player (`PlayerData::aiTribeIDs`, 200), the reserve archers and archer posts of `AttackInfo` (1000 and 200), and the
units a tribe below 40 sorts by distance (`TribesState::unitsByMovementDistance`, 1001).
