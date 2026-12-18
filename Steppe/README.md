# The Great Steppe · Их Тал

The Windows project uses **Unreal Engine 5.9 and C++**. The map opens at the river ford near the Spring of the Fallow Doe.

**[Enter the player city](#player-city)** · [UI guide](Tools/Art/README.md) · [Resource nodes](Screenshots/Worksites/README.md) · [Sacred places](Screenshots/Sites/README.md)

![Building upgrade screen](Screenshots/Upgrades/CityUpgrade.png)

## Play while developing

| Goal | Launch |
| --- | --- |
| Keep a game window open while editing and compiling | [Builds/Windows/Steppe.exe](Builds/Windows/Steppe.exe) or **The Great Steppe** on the desktop |
| Edit the level and play immediately | [Editor.cmd](Editor.cmd), then **Play** or **Alt+P** |
| Run the last compiled editor module against saved project content | [Play.cmd](Play.cmd) |
| Play a separate copy of your settlement with unlimited speedups | [UnlimitedSpeedups.cmd](UnlimitedSpeedups.cmd) |
| Compile the C++ editor modules | [Build.cmd](Build.cmd) |
| Refresh the independent Windows build | [Package.cmd](Package.cmd) |

The desktop shortcut runs the last packaged build. Use Play in Editor for current changes. Close the packaged game before replacing its files. For a full C++ rebuild, close the editor and any Play.cmd session first. The independent game can stay open while Build.cmd runs.

Editor.cmd and Play.cmd locate the registered engine and build missing modules on first launch. If needed, set `UE_ROOT` to the UE 5.9 installation directory. Building uses a Windows C++ toolchain and SDK. This machine has MSVC 14.44 and Windows SDK 10.0.26100.0. Open [Steppe.uproject](Steppe.uproject) or the generated Steppe.sln in Visual Studio.

## Controls

| Input | Action |
| --- | --- |
| Space or click My city | Zoom into the city. Press Space again to see the city exterior centered on the world map. Press it during the flight to reverse direction. |
| B or the white backpack | Open the backpack in the city or on the world map. Click outside or press Escape to close it. Use the globe in its header to switch between English and Монгол. The game remembers the choice across launches. |
| Left-click and drag in the backpack or Speed Up menu | Drag the item list or scrollbar to scroll. Dragging from a button cancels that click. The mouse wheel and arrows also scroll. |
| C or the hammer icon | Open the city’s building menu. Press C again or click the right chevron to close. |
| F8 or Tools in the backpack | Open the local test panel in the editor or Development game. |
| Globe icon in the city | Center the world map on your city. The backpack is directly to the left of the globe. |
| Click an available design, then click clear ground | Start construction when the outline is green. Hold Shift to place more copies of a producer while you have resources and slots. |
| Click a building | Highlight it and open its controls. Click another building to switch selection or open ground to clear it. |
| Hold the selected building for 0.36 seconds, then drag | Move it and release to place it. A red outline means the footprint overlaps another building or extends beyond the grid. |
| Right-click or Escape in the city | Cancel placement, close the menu or return to the world |
| Green arrow on a selected building | Preview the next level. Choose Go for a missing requirement or Upgrade to pay and begin work. |
| Timer or cyan double arrow | Review the proposed speedups for that job. Confirm to apply them together or select **Choose items** to use individual stacks. |
| Tab or scroll over the building menu | Change category |
| Drag the world or city with one finger or the left button, WASD or arrows | Pan, including from a building, resident or decoration. Pinch with two fingers to zoom. |
| Power medallion | Review the total, categories, building levels, instance counts and next gains. |
| HQ → City Attributes | Inspect production, protection, resources, development and modifiers. Scroll with wheel, drag or arrows. Tab changes section. |
| Scroll wheel | Zoom at the cursor |
| Click a resource or its bronze level tag | Open the worksite and choose Gather to transfer resources into the city wallet. Zoom in to see the tag at the lower right of the resource. |
| Click a holy site or its atlas symbol | Move the camera to the site |
| Hover on an atlas site symbol | Reveal its name |
| M or World Map | Open the atlas or return to the previous view |
| Atlas labels, icons and open ground | Jump to regions, start areas, mountain passes, sites or a point on the map |
| Atlas side panels on wide windows | Visit zones or locate nearby resources from the previous view |
| 1 to 6 | Visit regions |
| 7, 8, 9, 0 | Visit zones I to IV |
| Home | Recenter the city or return to the meadow on the map |
| Escape or right click | Close inspection, survey or atlas. In Editor, Escape can end Play |
| F1, G, Tab | Open the survey, toggle the grid and cycle zones, regions, resources and travel |
| Click in survey | Pin the inspected cell. F1 closes the survey |
| Alt+Enter | Toggle fullscreen in a desktop game window |

## Unlimited speedups

[UnlimitedSpeedups.cmd](UnlimitedSpeedups.cmd) opens the Windows Development game with `-UnlimitedSpeedups`. The first launch copies your current CityLayoutV4 slot, including your wallet, backpack and active jobs, into `SteppeUnlimitedV4.sav`. If that slot is absent, it starts a fresh test settlement. Later launches resume the separate city with unlimited speedups enabled. Your normal city and the regular F8 test save stay separate.

Click a timer and confirm the suggested mix, or choose **B → Speedups → Auto** to preview the selected job. All 11 durations work with empty stacks in unlimited mode. Each resource pack still costs one item. **F8 → Unlimited speedups** switches consumption on or off in either local test profile. The regular F8 profile remembers your setting.

## Player city

The world model on the west bank of the ford marks your settlement. New cities begin with **Headquarters level 1**, four permanent level 1 Watchtowers, 10,000 of each resource and an empty backpack. Older cities missing an HQ can place it for free. Press **C** or click the hammer for the building menu. Each category lists available buildings first, with their price and construction time. Click anywhere on an available row to preview its footprint, then click a valid tile to pay and build. If a design costs more than you have, choose **Replenish** to review the packs needed for every missing resource. Confirm to open them and resume placement. You still choose where to build.

Select a building to reveal [its name, level and actions](Screenshots/HUD/BuildingActions.png). **Info** explains its role in English or Mongolian. Drag to pan even from a selected building. For a move, hold the selection briefly before dragging. Watch the opening and closing animations.

Choose **Upgrade** to review the next level and price. Hover over a resource to see exact amounts. If your wallet falls short, **Replenish** opens a combined preview. Confirm to open just the listed packs. Surplus stays in your wallet. If the backpack cannot cover every missing resource, all packs stay sealed. Choose **Upgrade** again to pay and start work. Individual price cards still open the manual backpack.

New buildings can start at the same time, even during an upgrade. Each has its own timer. Only one upgrade can run at a time. The upgrade panel shows current and required building levels in English and Mongolian. A green check marks a fulfilled requirement. **Go** centers the highest-level copy. If you have none, it selects that design for placement or shows what is blocking it. For example, HQ level 3 requires a completed level 2 Watchtower.

The completed HQ level determines the number of visible residents. There are four at level 1 and one more at each even level, up to 14. Up to two workers approach each valid blueprint or upgrade preview. Each site gets its first worker before a second is assigned, and at least one resident remains free to roam. A short job may finish before a worker arrives. Travel and animation have no effect on costs or timers.

Paid work also draws carriers from completed producers, the warehouse, HQ or the city gates. They unload supplies and return empty. The four permanent Watchtowers sit above the diagonal walls and share one upgrade level. Select any lookout to manage it. See [city visuals and delivery checks](../docs/CityVisuals.md) for layout, timing and developer controls.

Click a worksite timer or **Speed up** to see the suggested mix. The game favors larger items when several combinations cover the same amount. If the items cannot finish the job, the preview shows how much time will remain. Excess time is shown before confirmation. Only the selected job changes.

The **40 × 30** grid covers a 64 × 48 metre lawn. Headquarters takes **6 × 6** tiles, the eight Economic designs take **3 × 3** each, and the other lawn buildings take **4 × 4** each. Each tile measures 1.6 metres per side. The full layout uses 531 of 1,200 tiles. Buildings can share an edge. A red outline marks a blocked location.

Building names and levels appear on selection. Click anywhere in a footprint to [select the building](Screenshots/HUD/BuildingActions.png). To move a lawn building, hold the highlighted building for 0.36 seconds before dragging. Release on a green outline to place it. Right-click cancels a move. Construction reserves the slot permanently. Moving and upgrading keep that slot. The menu shows **Limit reached** when you have filled the available slots.

### Settlement roster

Each of the following 22 lawn designs has a limit of one. Older cities keep their extra hospitals and other excess buildings.

| Category | Buildings |
| --- | --- |
| Main | Main Headquarters, War Council, Embassy, Academy, Commander's Hall, Treasury, Warehouse |
| Military | Barracks, Stables, Archery Range, Mounted Archery Camp, Siege Workshop, Blacksmith, Hospital, Scout Camp, Training Grounds |
| Economic | Marketplace, Caravan Station, Workshop |
| Special | Festival Grounds, Tavern, Migration Camp |

Each producer type gains one slot at HQ levels 1, 5, 10 and 15. A new settlement can eventually contain 42 lawn buildings plus the permanent tower group. Each instance can reach level 21. [Steppe.json](../Steppe.json) lists each target level, price, required HQ and building levels, duration and hourly yield. The [December 16 reference](../docs/Steppe.txt) keeps HQ and Academy costs and times unchanged. Each other building costs at least 40% of the higher same-level total and takes at least 40% of the longer duration. For Iron Mine, Stone Quarry and Gold Mine, both floors rise to 45%, 50% and 55% respectively. See the [economy report](../docs/EconomyImpact.md), [power table](../docs/BuildingPower.md) and [full milestone report](../docs/CityMilestone.md).

| Building | Resource | Level 1 per hour | World source |
| --- | --- | ---: | --- |
| Livestock Pasture | Food · Хүнс | 300 | Grain Farm |
| Lumber Camp | Wood · Мод | 300 | Logging Camp |
| Stone Quarry | Stone · Чулуу | 210 | Stone Quarry |
| Iron Mine | Iron · Төмөр | 135 | Iron Mine |
| Gold Mine | Gold · Алт | 90 | Gold Wash |

Production runs in both views and while the game is closed. Upgrades keep the previous output until completion. The upper-right counters show live balances. Select a producer and choose Info to see its hourly income. **Gather** credits up to ten units per worksite level, bounded by the remaining reserves and wallet space. The wallet holds 999,999,999,999,999 of each resource. The Warehouse displays protection reserved for future gameplay. It never limits income.

### Backpack and local tests

**B** opens the [backpack](Screenshots/HUD/Backpack.png). Each HQ upgrade awards one 1,000 pack of every resource and two 5-minute speedups. Full stacks queue rewards until there is room. Choose a stack, enter a quantity or select Max, then review the preview. Automatic suggestions always require confirmation. For a manually selected speedup that finishes a job, the game asks for confirmation only if more than five minutes would go unused. An eight-hour item finishes a job with 7h 56m left immediately. Unused time never transfers to another job.

In local editor or Development builds use **F8** or **B → Tools → Enter test profile**. The test panel switches to an isolated save with the normal starting wallet and 999,999,999 of every stack on its first use. Fill and Refill replace counts. Use the time controls to advance the test clock in seconds or finish the selected job. **Return to normal** reloads the player city. **Reset test profile** requires confirmation. Shipping excludes the controls and rejects test saves.

Alliance and neutral structures are reserved for the world. Sacred Ovoo, Sanctuary, Sacred Mountain and Great Kurultai identify the four world objective tiers. The art kit retains Ancestral Shrine, Great Assembly and the retired Horse Ranch. None can be built in the city.

### Saves

The **CityLayoutV4** slot now uses revision 6. Existing revision 4 and 5 cities migrate in place. Completed Watchtower levels and active upgrades move to the permanent perimeter record, and older cities without Watchtowers receive level 1 lookouts. Paid upgrades keep their remaining seconds and UTC settlement time. New jobs also record their original duration and cost. Power is reconstructed from completed levels on each load. The slot stores the layout, levels, stable job IDs, outstanding seconds, wallet, fractional production, UTC timestamp, gathering, stacks, queued rewards and processed requests together. The game saves after actions and completions, periodically during production, and on normal exit. The first load imports CityLayoutV3, CityLayoutV2 or CityLayout in that order. Originals remain intact. V3 lawn positions and paid upgrades survive. V1 and V2 use the closest free positions and repack only if necessary. Old Silver Mines become Gold Mines. World-only designs stay in the source slot. Unreadable saves are protected from automatic replacement. Editor and packaged games keep separate saves.

The designs are original interpretations. The felt roofs, rope bindings and painted frames draw on [UNESCO’s account of Mongol ger craftsmanship](https://ich.unesco.org/en/RL/traditional-craftsmanship-of-the-mongol-ger-and-its-associated-customs-00872). The settled quarters, stone bases and colored roof tiles draw on [archaeological mapping of Karakorum](https://www.cambridge.org/core/journals/antiquity/article/mapping-karakorum-the-capital-of-the-mongol-empire/6E86EC9807E3354074D101D1AA15056F) and the [Great Hall excavations](https://orchontal.de/en/monuments/karakorum/great-hall/). The [horsehair standards](https://afe.easia.columbia.edu/mongols/pop/genghis/standard_pop.htm) and [Naadam traditions](https://ich.unesco.org/en/RL/naadam-the-mongolian-festival-of-the-three-manly-games-00395) informed the court and festival designs. The colors and mythic details belong to the game.

### Editing city assets

[Steppe.json](../Steppe.json) is the balance source. Keep it one directory above Steppe.uproject. [GenerateBalance.py](Tools/GenerateBalance.py) validates and generates the native data during the Unreal build. [Buildings.inl](Source/Steppe/Buildings.inl) maps stable keys to JSON IDs and defines placement, scale, bilingual text and the order of meshes and icons in [Content/City](Content/City). [SteppeCity.h](Source/Steppe/SteppeCity.h) sets the grid dimensions and scale. [SteppeCity.cpp](Source/Steppe/SteppeCity.cpp) handles tile picking, layout and the city camera. [SteppeResources.h](Source/Steppe/SteppeResources.h) binds the five grid IDs to resource names and worksites. [SteppeEconomy.cpp](Source/Steppe/SteppeEconomy.cpp) handles orders, stock, gathering and production. [SteppeCitySave.cpp](Source/Steppe/SteppeCitySave.cpp) manages persistence and migration. [SteppeTravel.cpp](Source/Steppe/SteppeTravel.cpp) handles the flight between views. [SteppeCityHUD.cpp](Source/Steppe/SteppeCityHUD.cpp) renders the controls.

Model sources are [ordo.py](Tools/Sites/ordo.py), [civic.py](Tools/Sites/civic.py), [camps.py](Tools/Sites/camps.py) and [trade.py](Tools/Sites/trade.py). [activity.py](Tools/Sites/activity.py) marks moving parts for [CityMotion](Tools/Materials/CityMotion.hlsl) and [CityColor](Tools/Materials/CityColor.hlsl). [CityFloor](Tools/Materials/CityFloor.hlsl) draws the build grid, paving and shadows. Each occupied tile stores its building's centre, shadow index, side length and model scale. Run `.\Tools\Steppe.ps1 CityFloor` with the editor closed to rebuild just this material.

Run `.\Tools\Steppe.ps1 City` after changing other city shaders, models or catalog order. This builds C++, runs [city.py](Tools/Sites/city.py) with uv and imports the two detail levels, icons, terrain and shadows into Content/City. It replaces direct edits to those generated assets and leaves the world level and grid intact. It requires the world grid and scenery material. A new bilingual proof sheet is written to Saved/Exchange/Sites/City/Catalog.png. Run Package.cmd to refresh the independent build.

Follow the [upgrade screen UI rule](Tools/Art/README.md) for menus and popups. Run `.\Tools\Steppe.ps1 UpgradeHUD` to rebuild the shared [resource and hourglass icons](Tools/Art/Items), parchment and trim. Run `.\Tools\Steppe.ps1 CityHUD` to rebuild the white controls and panel mask from [CityHUD.svg](Tools/Art/CityHUD.svg).

[SteppePlotHUD.cpp](Source/Steppe/SteppePlotHUD.cpp) draws the building controls, [SteppeUpgradeHUD.cpp](Source/Steppe/SteppeUpgradeHUD.cpp) handles the upgrade preview [SteppeBackpackHUD.cpp](Source/Steppe/SteppeBackpackHUD.cpp) draws the manual list and [SteppeQuickHUD.cpp](Source/Steppe/SteppeQuickHUD.cpp) shows the combined previews from [SteppeInventory.cpp](Source/Steppe/SteppeInventory.cpp). [SteppeWorksite.cpp](Source/Steppe/SteppeWorksite.cpp) creates a shared worksite mesh and attaches it to each active building for the duration of its job.

[SteppeWorkers.cpp](Source/Steppe/SteppeWorkers.cpp) routes residents over unoccupied tiles and assigns crews. Run `.\Tools\Steppe.ps1 Workers` to rebuild the four models, both detail levels, contact shadow and animation material from [workers.py](Tools/Sites/workers.py), [WorkerMotion](Tools/Materials/WorkerMotion.hlsl) and CityColor.

Run `.\Tools\Steppe.ps1 MilestoneTour` for isolated city power, watchtower, delivery, camera gesture and HUD checks with Mongolian captures. The [test commands](../docs/CityMilestone.md) cover developer tools and read-only inspection.

Run `.\Tools\Steppe.ps1 CityTour` to verify arrival at the city exterior from a resource or the atlas, flight reversal, the backpack position, worker assignments, grid edges, the four settlement categories, the ordinary progression replay, all 43 placements, limits, production, upgrades, moving, collision rejection, cancellation, removal and isolated save migrations. The tour leaves your own layout untouched. It captures the city, controls and sample buildings under Saved/Screenshots/WindowsEditor. For the packaged game add `-CityTour` to the development check below.

## Mountain passes

Press **M** and follow the mountain chain around Start C. Select the twin towers just northeast of the label to see the pass above the river meadow. Hover over a gatehouse on the atlas to see which zones it joins. The camera can still cross any ridge.

| Border | Passes | Route |
| --- | ---: | --- |
| I to II | 8 | Two exits from each of the four starting areas |
| II to III | 6 | From the development zone into the contested basin |
| III to IV | 4 | Into the central region |

The outer rim and mountain divides block travel and settlement. Each pass has a single reserved crossing cell. The travel grid treats that cell as a potential route through the doors. Ownership, opening the doors and moving troops are future work. Ordinary river fords remain within the zones.

**F1**, then **Tab** four times from the default view, shows the travel survey. Cyan diamonds mark the passes at atlas scale. The ridge above the meadow shows the same terrain at an intermediate zoom.

## World and code

- [SteppeWorld](Content/SteppeWorld.umap) contains 81 terrain tiles and 204,795 scenery instances. The 56 source models are native static meshes in [Scenery](Content/Scenery). The [Art](Content/Art) materials handle ground color, water, heat, shadows, selection, wind and fire.
- [Sites.inl](Source/Steppe/Sites.inl) lists the bilingual names, inspection stories, placement keys and scales. The original grid names are stable lookup keys. Hover over an atlas symbol to see the name. The close view leaves the model unobstructed. The only holy site with a lit hearth is Eternal Flame.
- [SteppeGrid.cpp](Source/Steppe/SteppeGrid.cpp) reads [Steppe.grid](Content/WorldData/Steppe.grid). Seed 1206 contains 384 × 384 cells, 2,220 worksites, 43 holy sites and 18 gates. Coordinates are metres east and north in game logic. Unreal X points north, Y points east and Z points up, in centimetres.
- [SteppeGame.cpp](Source/Steppe/SteppeGame.cpp) owns navigation, input, inspection and survey state. [SteppeHUD.cpp](Source/Steppe/SteppeHUD.cpp) draws and picks the desktop HUD.
- Worksites start at the grid capacity. Gathering reduces the reserves of the chosen node and credits its resource in the city. The desktop port uses keyboard and mouse.

## Source conversion

The five resource meshes, twelve landmark meshes and gatehouse each have two levels of detail. [The generator](Tools/Sites/bake.py) reads the original interchange files and writes a new kit, shadow field, terrain and matching camera heights under Saved/Exchange/Sites. It uses `uv run` to resolve NumPy, SciPy and Embreex for the terrain and lighting bake. Python and uv are only needed to regenerate assets. The full import runs this step automatically.

[zones.py](Tools/Sites/zones.py) defines the gate coordinates and wall headings. The same distance field shapes the ground, travel cells and atlas tracing. The bake replaces the old river bridges with [passgate.py](Tools/Sites/passgate.py) and upgrades the grid from version 1 to 2. It relocates 184 worksites while preserving levels, yields and zone populations. It tests four-way access and diagonal isolation with the gates removed, then checks reachability of every worksite and holy site with the passes available.

### Resource nodes

The [worksite popup](Screenshots/HUD/Node_Farm.png) shows the level, resource name in the selected language, and remaining reserves. Drag the map, select the same node again, or tap clear ground to dismiss it. **Gather** shows how much fits in the wallet. When gathering is unavailable, the reason takes its place.

The globe in the backpack switches the city, map and resource panels together. The language setting lives in GameUserSettings.ini separately from settlement data.

The shared HUD uses [AGFutura Mon Regular](Content/Fonts/AGFuturaMon.ttf) for all in-game labels. The Windows package includes the font, so players do not need to install it. Preview the upgrade screen in [English](Screenshots/HUD/CityUpgrade.png) and Mongolian, or see the [UI reference and drawing conventions](Tools/Art/README.md) for new controls.

[harvest.py](Tools/Sites/harvest.py) builds the farm, [materials.py](Tools/Sites/materials.py) builds the camp and quarry, and [metals.py](Tools/Sites/metals.py) builds the iron mine and gold wash. With the editor closed, run `.\Tools\Steppe.ps1 Nodes` to rebuild the five `SM_Node*` meshes in the existing project. This replaces direct edits to those five assets. It uses the existing scenery material and leaves the level, grid, site models and placements intact. Run Package.cmd to include the changes in the independent game.

[SteppeHUD.cpp](Source/Steppe/SteppeHUD.cpp) anchors the [bronze tag](Tools/Art/T_ResourceTag.png) to the lower-right edge of each worksite. The tag, level number and click area scale with the projected node radius. At a camera distance of 90 metres they disappear together. The model remains clickable up to the usual 215-metre cutoff. The [Unreal texture](Content/Art/T_ResourceTag.uasset) is independent of the worksite meshes.

### Landmarks and full imports

Edit [mountains.py](Tools/Sites/mountains.py), [waters.py](Tools/Sites/waters.py), [court.py](Tools/Sites/court.py), [approaches.py](Tools/Sites/approaches.py) and [horses.py](Tools/Sites/horses.py) for geometry. Reimport after changing geometry, placement or scale. For changes to the text alone, rebuild C++.

The shipped level and grid are a fixed export. Normal editing, building and playing require no Unity installation. The native meshes, placement data and camera height samples correspond to each other. Moving gameplay features in the level alone will leave their grid positions unchanged.

**Keep the six input files directly inside Saved/Exchange.** They are the source data for regenerating the world now that the Unity project has been retired. For a new full import, copy those files into Saved/Exchange in an empty Unreal project copy with Source, Config, Tools, Steppe.uproject and Content/Art/T_ResourceTag.uasset. From that copy run the following commands.

```powershell
.\Tools\Steppe.ps1 Import
.\Tools\Steppe.ps1 City
.\Tools\Steppe.ps1 Workers
```

[BuildSteppeCommandlet.cpp](Source/SteppeImport/BuildSteppeCommandlet.cpp) converts Saved/Exchange into native assets, the map and its grid. The importer expects the original grid dimensions. The editor module stays out of the packaged executable. For world shader edits, change the [HLSL files](Tools/Materials) and run `.\Tools\Steppe.ps1 Materials` with the editor closed. This regenerates both world materials and their textures, replacing direct edits to those assets.

## Repeatable checks

Run `.\Tools\Steppe.ps1 BagTour` after building to exercise both backpack tabs, keyboard input, the costs panel, confirmations and profile isolation on temporary slots. See the [milestone report](../docs/ProgressionReport.md) for the full verification results.

Run `.\Tools\Steppe.ps1 PassTour` for a close view of every gate and a wider view of the southern ridge. The check compares the rendered pass meshes with the grid and checks for paths around the doors, including diagonal steps. For the packaged build add `-PassTour` to the check command below.

Run `.\Tools\Steppe.ps1 Check` after building. [SteppeChecks.cpp](Source/Steppe/SteppeChecks.cpp) checks both detail levels and placement for all 2,220 resources, tests the gold wash tag before and after zooming, clicks the level tag on the 78,000 food farm and captures all five worksite types. The test gathers from all five types, verifies wallet limits and depletion, reloads the balances and selects the same farm on both sides of the screen, verifies popup placement and checks dismissal by dragging, tapping outside or selecting the same node again. It also checks resource searches, navigation, selection, the atlas round trip, Home and the survey. Results go to Saved/Logs/SteppeCheck.log and Saved/Screenshots/WindowsEditor.

Run `.\Tools\Steppe.ps1 Tour` to match the 43 mesh instances against the grid, visit all twelve designs and save one screenshot per design. For the packaged build add `-SiteTour` to the check command below.

For the packaged development build, launch `.\Builds\Windows\Steppe.exe -SteppeCheck -RenderOffscreen -windowed -ResX=1280 -ResY=720`. The test exits automatically. Its log and captures are under Builds/Windows/Steppe/Saved.

Keep Config, Content, Source, Tools, the command files and the project descriptor together. Content includes the grid. Unreal regenerates Intermediate, DerivedDataCache and Binaries. Rebuild the independent Windows folder with Package.cmd when needed.

## Migration verification · 15 December 2026

The original migration passed 16 runtime checks in the editor game process and the packaged Development executable. The original central platform shows the model before the sacred places update.

The one-time export used Unity CLI 1.3.0 in batch mode. The packaged game only needs the files in Builds/Windows.
