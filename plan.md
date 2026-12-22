# OpenSHC: plan to reach 100% (status of 2026-11-28)

Rollup: 3705 functions, 2983 finished on main. 804 are left: 330 are at 100% on a branch but not on main yet,
474 are below 100%. The 39 `OS/` CRT functions are excluded. Every remaining function is assigned to exactly
one PR in `plan_assignment.tsv` (`pr, address, done, best_pct, best_source, cpp`). No PR has more than 43 cpp files.

## Which branch a function comes from

The published `status_rollup.tsv` keeps only one branch per function, and on a tied score it keeps whichever
ref it read first, alphabetically. This plan re-reads every branch's `status/addresses-SHC-*.txt` (all 11 forks,
455 branches) and breaks ties in this order:

1. owner: sourcehold, gynt, TheRedDaemon, kotijekriv, 6and8, Sebauxs, Wilps93, then the rest
   (TheRedDaemon has no fork of OpenSHC, so that rank never applies)
2. sourcehold `main` before any branch
3. within one owner, a branch named for the function's namespace (`map-entities-functions` for `Map/Entities/...`)
4. within one owner, not a catch-all: not `archive/`, `docs/`, `tools/`, `style/`, `fix/`, `*backup*`, a bare
   `development`, nor a branch with more than 500 changed cpp files since its merge base with main
5. newest branch tip

The best percentage is unchanged for all 3705 functions. The source changes for 417 of them. The main moves:
- 336 move from the 6and8, Sebauxs, Wilps93 and Krarilotus forks to sourcehold branches: TileMapState (79),
  PathFinding (77), Text (47), map-units-updatefunctions (44), BuildingsState (22), UI (26), UnitsState (20,
  5 of them from 6and8 `buildings-update-rest`), AIC/AIVState (11), ViewportRenderState (7), others (3).
- 60 move off `archive/UI-MenuViews-development-second-pass` onto other gynt catch-all branches that tie
  (57 to `reimpl/UI-DisplayElements-pr-development`). No specific branch holds them.
- 12 Map::Entities functions move from Wilps93's `fix-disease-cloud` and `EntityState-helpers` to
  gynt's `map-entities-functions` (#291).

## Wave 1: already 100%, just land them (split anything over 50 cpp)

| PR | Theme | cpp | Source |
|---|---|---|---|
| P01 | Text::TextManager | 36 | split out of #509 (60 cpp); sourcehold `Text-Manager-UserTextHandler-100-1` |
| P02 | Text::UserTextHandler | 23 | split out of #509 |
| P03 | TileMapState-100-2a: tile layers, flags, cliff/height, GFX/macro layers (< 0x501D90) | 27 | split out of #396 (84 cpp) |
| P04 | TileMapState-100-2b: terrain brushes, building placement (>= 0x501D90) | 40 | split out of #396; `processEntityDamageToBuildingCollateral` only on Wilps93's branch of that name |
| P06 | TroopValueState-100-1a: troop values, tribe assignment (< 0x51B240) | 31 | split out of #501 (72 cpp) |
| P07 | TroopValueState-100-1b: siege indices, tents, tunnels, support points | 32 | split out of #501 |
| P12 | BuildingsState-100 | 20 | #377; `initBuildingCosts` is at 100% only on 6and8 `reimpl/BuildingsState` |
| P13 | Navigation + MapPropertiesState | 16 | #293 |
| P14 | Landscape/Wildlife/Trees | 20 | #292 |
| P16 | Map::Entities / EntityState | 36 | #291; `doSomethingWithOtherEntitiesOnTile` only on Wilps93 `EntityState-batch2` |
| — | UI rendering, minimap, credits / UI constructors | 17 + 10 | #294 and #295 (tie with sourcehold `UI-Rendering` / `UI-Core`) |

## Wave 2: finish the namespaces that already have specific branches (one owner branch each)

`port.py` prints the `git checkout <remote>/<branch> -- file` commands for any PR from its `best_source` column.

| PR | Theme | cpp | avg % | Source after tie-breaking |
|---|---|---|---|---|
| P05 | TileMapState leftovers | 13 | 90 | sourcehold `TileMapState-100-2` |
| P08 | TroopValueState leftovers | 27 | 71 | gynt `TroopValueState` 25 (#275), gynt catch-all 2 |
| P09 | TribesState-a: selection, speech, membership, creation (< 0x524890) | 25 | 72 | gynt `TribesState` (#279, 51 cpp, split) |
| P10 | TribesState-b: clearing, animals, move/instruction orders, behaviour updates | 27 | 68 | gynt `TribesState` 26, main 1 |
| P11 | UnitsState | 35 | 82 | sourcehold `UnitsState` 35 (#238 is 97 cpp, start a fresh branch) |
| P18 | PathFinding-a: search, path plan, linkage layers (< 0x49F040) | 35 | 81 | sourcehold `PathFindingState` 35 (#373 split) |
| P19 | PathFinding-b: target and range searches, climb data, areas, AI zones | 43 | 75 | sourcehold `PathFindingState` 42, 6and8 `PathFindingState-development` 1 |
| P20 | Map::Units Update* civilians and animals | 30 | 47 | sourcehold `map-units-updatefunctions` 29 (#204 split), `UnitsState` 1 |
| P21 | Map::Units Update* military | 15 | 43 | sourcehold `map-units-updatefunctions` |
| P22 | Buildings leftovers: 24 `Update*Building` on main + 3 BuildingsState | 27 | 86 | main 24, sourcehold `BuildingsState` 3 |
| P25 | AI leftovers (AICState 7 + AIVState 7) | 14 | 88 | sourcehold `AIVState` 7, `AICState` 5, kotijekriv `AICState-development` 2 (#424) |
| P26 | GameStateStructures | 8 | 87 | sourcehold `GameStateStructures` 7 (#243), 6and8 1 |
| P27 | Synchrony (GameSynchronyState, Actions, Commands) | 15 | 74 | gynt `GameSynchronyState` 5, kotijekriv `batch3`/`GameSynchronyState-development` 6, others 4 |
| P28 | Rendering leftovers (ViewportRenderState 8, Bink 2, 1 more) | 11 | 62 | sourcehold `ViewportRenderState` 7, kotijekriv 3, 6and8 1 |
| P29 | TextEditor (Text::TextEditorState, FontSizeClass, UI TextEditor items) | 6 | 75 | main 3, gynt catch-all 1, kotijekriv 2 |
| P30 | UI rendering / DirectDraw / minimap / credits, not-100 rows | 16 | — | kotijekriv `batch1`/`rendering-development`, gynt catch-all 3 |
| P31 | UI MenuItems, Helpers, Actions, not-100 rows | 22 | — | gynt catch-all 7, kotijekriv #318/#327/#328/#422 |
| P32 | UI MenuViews, modals, Building/Status menus, DisplayElements, not-100 rows | 22 | — | kotijekriv #356/#313, gynt `UI-BuildingMenus` 3, gynt catch-all 8 |
| P33 | Audio/IO/WinMain leftovers | 6 | 92 | main 4, sourcehold 2 |

## Wave 3: new specific branches for what only exists on gynt's catch-all branches

After tie-breaking, 75 functions still have their best copy only on a gynt catch-all branch. Each of those
branches has ~2080 changed cpp files since its merge base with main and is 412 commits behind it, so none of them
can be merged. No smaller gynt branch ties with them.

| Catch-all branch | Functions |
|---|---|
| `reimpl/UI-DisplayElements-pr-development` | 58 |
| `reimpl/UI-MenuItems-development` | 7 |
| `archive/UI-MenuViews-merged-full` | 5 |
| `reimpl/UI-MenuViews-development` | 2 |
| `reimpl/UI-StatusMenus-development`, `reimpl/UI-Rendering-development`, `reimpl/UI-Core-development` | 1 each |

Where they go:

| Target | cpp | Functions |
|---|---|---|
| P15 `reimpl/mission-skirmish-flow` (new) | 17 | MapPropertiesState events and mission loading 7, Game/Skirmish 5, Tutorial_IsActionAllowed, LoadSkirmishCampaignData, ComputePlayerRanking, loadOrSaveGame; + LaunchSkirmishGame from main |
| P17 `reimpl/entities-projectiles-fire` (new) | 16 | projectile physics/collision, fire, seagulls, cow, flag, updateEntities |
| P23 `reimpl/landscape-wildlife-development` (new) | 11 | createTree/Rock, crows, tree stage; wildlife grid, rally points, updateWildlife |
| P24 `reimpl/static-init-teardown` (new) | 16 | Global/Init static constructor thunks 9 + Locks 2 (main) + Meta atexit destructors 5 (main) |
| P08 TroopValueState (#275) | 2 | placeSiegeTentsAndAssignEngineers, assignMacemenAndKnightsNotFromPlayer1ToTribes |
| P29 / P30 / P31 / P32 (UI) | 1 / 3 / 7 / 8 | — |
| ignore | 2 | `OS/_wcsncpy`, `OS/isEqualGUID` |

Recipe per target. None of these cpp files exist on main yet, so this is a file copy, not a merge:

1. `git switch -c reimpl/<target> origin/main`.
2. `python -I port.py P17` and run the `git checkout gynt/<branch> -- <file>` lines it prints. Copy **cpp files only**.
   The catch-all branches' ~850 `Globals/*.hpp` changes are the resolver flags plus a Ghidra export 412 commits
   older than main.
3. Add the files to `cmake/openshc-sources.txt.local`, enable both resolver sets locally, build, run reccmp.
4. Compare each function with its `best_pct` here. One that comes out lower needed a header type fix from the
   catch-all branch: diff that branch against its merge base for that type only, push the fix to Ghidra, and land it
   as a separate `types:` commit.
5. Commit with `commit_progress_batch.py` (percentage plus blocker remark) and open the PR as a draft.
6. When all 73 files are on specific branches (compare blob hashes), mark the catch-all branches superseded.

Not gynt, but the same problem on a smaller scale: kotijekriv's `batch1/2/3-development` hold the best copy of
20 UI, rendering and Synchrony functions (P27-P32). They already sit in the right PR groups, but their source
branches are mixed.

## Work these together (callers match better once their callees are finished and enabled)

- P20/P21 Units Update* with P11 UnitsState, and P17 entities projectiles with P16/P11 (UnitsState damage and shooting).
- P09/P10 TribesState with P08 TroopValueState and P18/P19 PathFinding (tribe orders call pathfinding).
- P22 Buildings Update* with P12 BuildingsState (#377 notes "reaches 99.4 with computeBuildingEntranceFlagsForOrientations").
- P15 mission flow with P13 MapPropertiesState, P24 static init with the constructors in #295.
- P05/P03/P04 TileMapState, and P23 with P14.
- Finish callees first, enable their function resolvers, then re-measure callers (and /GL where the remark says LTCG).
