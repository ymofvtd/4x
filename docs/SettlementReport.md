# Settlement update · 15 December 2026

[Windows game](../Steppe/Builds/Windows/Steppe.exe) · Full settlement · Construction limits · Bilingual catalog

## Building rules

The settlement menu has **28 designs and 46 slots**. It shows current and maximum counts and disables capped or unaffordable orders. Gameplay rechecks eligibility, the entire footprint and the cost before charging. Construction reserves a slot immediately. A move or upgrade retains it. Demolition releases it without a refund.

| Group | One per settlement |
| --- | --- |
| Main | Main Headquarters, War Council, Embassy, Academy, Commander's Hall, Treasury, Warehouse |
| Military | Barracks, Stables, Archery Range, Mounted Archery Camp, Siege Workshop, Blacksmith, Scout Camp, Training Grounds, Watchtower |
| Economic | Marketplace, Caravan Station, Workshop |
| Special | Festival Grounds, Tavern, Migration Camp |

| Four per settlement | Output | Level 1 per minute | World source |
| --- | --- | ---: | --- |
| Hospital | — | — | — |
| Livestock Pasture | Food · Хүнс | 30 | Grain Farm |
| Lumber Camp | Wood · Мод | 30 | Logging Camp |
| Stone Quarry | Stone · Чулуу | 24 | Stone Quarry |
| Iron Mine | Iron · Төмөр | 18 | Iron Mine |
| Gold Mine | Gold · Алт | 12 | Gold Wash |

The new quarry and gold mine have animated models, two detail levels, icons, shadows and bilingual descriptions. No horse balance or economic ranch is active. Stables remain the cavalry building. The project has no training queue or alliance capture mechanics.

**World placement** keeps the Alliance Fortress, Territorial Banner, Alliance Capital and Relay Station out of the city, along with all eight neutral structures. The objective tiers are Sacred Ovoo, Sanctuary, Sacred Mountain and Great Kurultai. The two older holy designs and retired ranch remain available as assets. The original world mesh identifier `SM_NodeMetal` still points to the Iron Mine in the baked level.

The 40 × 30 grid uses 1.6 m tiles. All 46 buildings fit in 595 tiles with 605 free. Headquarters occupies 6 × 6 tiles. Economic buildings occupy 3 × 3 tiles each and snap to tile centres. All others occupy 4 × 4 tiles each. The smaller footprints fit inside their previous plots, so existing saves keep their plot IDs.

The city HUD shows five resource balances in one row at the upper right. Hover over a balance for its name, capacity and production details. At the lower right, the hammer opens the building menu and the globe beneath it returns to the world.

Hovering over a finished building shows its name and level. Click it to highlight its footprint, then drag the highlighted building to move it. Clicking a different building switches the selection. Clicking open ground clears it.

## Balance and migration

The previous city had free instant placement. Initial tuning gives each resource 1,000 starting units, 2,000 storage and +500 storage per Warehouse level. Headquarters is free to build. Construction takes 3–6 seconds. Levels 2 and 3 take twice and three times as long. Higher levels multiply production and require the corresponding headquarters level. Gathering transfers up to 10 units per site level. Production and timers run only in game.

The first launch imports the newer available layout into **CityLayoutV3**. Tests with copies of the existing saves restored 6/6 entries from V1 and 10/12 from V2. The V2 Silver Mine became a Gold Mine. The Sacred Mountain and extra Siege Workshop stayed in the original file. Both converted saves reloaded, and SHA-256 checks confirmed both source saves stayed unchanged.

## Verification

| Run | City checks | World checks |
| --- | ---: | ---: |
| UE 5.9 editor game at 1440 × 900 | [342 passed](../Steppe/Saved/Logs/CityTour.log) | [100 passed in the previous run](../Steppe/Saved/Logs/SteppeCheck.log) |
| Windows Development game at 1280 × 720 | [342 passed](../Steppe/Saved/CityHudCheck/Selection/Saved/Logs/CityTour.log) | [100 passed](../Steppe/Saved/CityHudCheck/SelectionWorld/Saved/Logs/WorldCheck.log) |

Both builds and [Windows packaging](../Steppe/Saved/Logs/SelectionPackage.txt) succeeded. The city checks cover switching selection, small mouse movements, dragging by a corner, dropping over controls and losing a press during a move. The earlier save check [loaded all 43 buildings](../Steppe/Saved/CityHudCheck/Load/Saved/Logs/SaveCopy.log) from a copy of the existing V3 save. All three original save files retained their SHA-256 hashes. Checks also cover all limits, pending orders, upgrades, removal, the full layout, scaled previews, blocked moves, production, storage, costs, depleted sites, world-only filtering and save protection. Unreal reports a Fab plugin dependency warning. Warnings for damaged test saves are intentional.

## Modified files

| Location | Files |
| --- | --- |
| [Building and resource definitions](../Steppe/Source/Steppe/) | `Buildings.inl`, `SteppeCity.h`, `SteppeResources.h` |
| [Gameplay and storage](../Steppe/Source/Steppe/) | `SteppeCity.cpp`, `SteppeCitySave.cpp`, `SteppeEconomy.cpp`, `SteppeGame.h/.cpp`, `SteppeGrid.h/.cpp` |
| [Interface and tests](../Steppe/Source/Steppe/) | `SteppeCityHUD.cpp`, `SteppeHUD.cpp`, `SteppeChecks.cpp` |
| [City HUD icons](../Steppe/Tools/Art/CityHUD.svg) | `T_CityHUD.uasset`, `SteppeHUD.h`, `SteppeImport.Build.cs` and the `CityHUD` import action in `Tools/Steppe.ps1` |
| [Importer](../Steppe/Source/SteppeImport/BuildSteppeCommandlet.cpp) and [materials](../Steppe/Tools/Materials/) | `BuildSteppeCommandlet.cpp`, `CityFloor.hlsl`, `CityColor.hlsl` |
| [Model generation](../Steppe/Tools/Sites/) | `bake.py`, `camps.py`, `city.py`, `civic.py`, `materials.py`, `metals.py`, `ordo.py`, `trade.py` |
| [City content](../Steppe/Content/City/) | 58 generated packages, including the two new meshes, icon and shadow atlases, city materials and regenerated model kit |
| [Documentation](../Steppe/README.md) and [screenshots](../Steppe/Screenshots/) | Project and worksite READMEs, this report, city and worksite captures, catalog, atlas and logging camp |
| [Windows build](../Steppe/Builds/Windows/) | Refreshed Development executable and cooked content |
