# City development milestone

**The Great Steppe · Их Тал** · Unreal Engine 5.9 · Windows · 17 December 2026

[Gallery](../Steppe/Screenshots/CityPower/README.md) · [Character audit](CharacterAudit.md) · [Watchtowers and workers](CityVisuals.md) · [Power table](BuildingPower.md) · [Economy impact](EconomyImpact.md) · [File inventory](CityMilestoneFiles.md)

The Windows Development game is in `Steppe/Builds/Windows/Steppe.exe`. Select HQ and choose **Хотын үзүүлэлт** or **City Attributes**. Select any active attribute to see its calculation. The upper-left **Хүч чадал** medallion opens the power distribution and building list in both the city and the world. Scroll with the wheel, drag the list or use its arrows. Select a building to see its name and level. To move a selected building, hold it for 0.36 seconds before dragging. A normal drag pans the camera.

![City actions at the headquarters](../Steppe/Screenshots/CityPower/Milestone_Headquarters.png)

## Balance and compatibility

[Steppe.json](../Steppe.json) remains the single authoritative balance file. Its schema version is now 2. The previous active file already contained the 40% floors. There was no newer active `Steppe_40pct.json` to merge. [GenerateBalance.py](../Steppe/Tools/GenerateBalance.py) validates IDs, ratios, progression, prices, unlocks and item data, then generates the definitions used by the C++ build.

| Measure | Result |
| --- | ---: |
| Designs × completed levels | 28 × 21 = 588 rows |
| Fully developed city under the current limits | 43 buildings, 26,550,000 power |
| Total investment | 24,114,095,568 resources |
| Change from the previous prices | +1,490,326,564 resources, +6.59% |
| Sequential construction | 5,319 days 03:06:20 |
| Extra resource waiting in one passive replay | 2 days 23:50:05 |

Stone Quarry, Iron Mine and Gold Mine account for all 63 price changes and 61 duration changes. Their independent cost and duration floors are 50%, 45% and 55% of the higher same-level HQ or Academy reference. Food and wood stay at 40%. Production, warehouse protection, unlocks, prerequisites, higher existing values and zero resource components were preserved. The final two tiers take 61.7% of sequential construction time. This is the main pacing constraint in the modeled city.

Snapshot revision 5 keeps the installed V4 slot names. Jobs retain their identity, remaining seconds and settlement timestamp. New orders store the quantities actually paid and the agreed duration. Older active orders did not store those fields. Their cargo and progress estimates use the target row and remaining time. Loading never reprices a job. Older cities can exceed the limits for new construction. Migration preserves those plots.

## Architecture

- **Input.** [SteppePointer.cpp](../Steppe/Source/Steppe/SteppePointer.cpp) samples mouse or touch once. A press records the control or world candidate. Modal windows and controls own their gestures. Crossing the threshold cancels the candidate, and a pinch consumes all remaining contacts. Losing focus clears the gesture. [DefaultGame.ini](../Steppe/Config/DefaultGame.ini) configures 8 mouse pixels and 12 touch pixels before DPI scaling, plus the hold delay. The original city and world camera code owns limits, zoom and easing.
- **One tower record.** The existing 4 × 4 plot becomes the drum and banner signal post. Four non-colliding lookout components follow the wall geometry. Picking any corner resolves to the post. Use the post to relocate the plot. Upgrade, selection, prerequisites, attributes, cost and power all use that single record.
- **Construction.** The economy pays for the order once. The visual system reads the receipt, allocates a shared pool of up to 50 moving people and distributes cargo across trips in proportion to paid amounts. Walkable routes prefer roads and completed producers. Warehouse, HQ and local depots provide fallbacks. The four work stages read the existing timer. Loading rebuilds the workers, and completion clears them. [CityVisuals.md](CityVisuals.md) describes route choices and limits.
- **Power.** [SteppeAttributes.cpp](../Steppe/Source/Steppe/SteppeAttributes.cpp) totals signed 64-bit contributions from completed logical plots and groups equal designs and levels for display. A new site starts at zero. An upgrade keeps completed power, with only the difference pending. Demolition removes the completed value. Replacing a category through `PublishPower` avoids repeated grants. A load resets the display baseline. During play the HUD combines rapid changes and animates the difference over 0.86 seconds.
- **Attributes.** The city caches statistics by economy revision and settlement time. Each source publishes its current effects through `PublishModifiers`. Effects have a stat ID, resource scope, flat and percentage amounts, source labels and optional UTC expiry. Flat changes precede additive percentages. Construction divides base seconds by one plus the speed bonus and rounds up. Production settlement splits at expiry, including offline. Wallet, warehouse protection, exposed stock, packs and potential stock remain distinct. See the [runtime rules](EconomyImpact.md#runtime-rules-and-migration).
- **Presentation.** [SteppeLedgerHUD.cpp](../Steppe/Source/Steppe/SteppeLedgerHUD.cpp) renders the tabbed bilingual windows and per-attribute details. [SteppePowerHUD.cpp](../Steppe/Source/Steppe/SteppePowerHUD.cpp) draws the badge, previews, notifications and shared button states using the data palette and the original tamga in [UpgradeTrim.svg](../Steppe/Tools/Art/UpgradeTrim.svg). The HUD reuses the upgrade window, trim, item artwork and corner control convention.
- **Characters.** Four new resident static meshes each have two levels of detail and use the shared walk material. The original workers remain available. The [Blender studio](Characters/Studio.blend) and [audit](CharacterAudit.md) document the before-and-after geometry, repeatable import tests and separate commander review path.

## Development controls

The following tools are available to a local standalone player in the editor or a Development build. For changes, use **F8** to enter the separate test profile, return to the city and close open panels. The `developed` command replaces the test city and inventory. The regular player profile remains separate.

| Command | Result |
| --- | --- |
| `Steppe.City power` or `Steppe.City validate` | Recalculate completed and pending power. Log categories and building rows. Check unique coverage, totals, production and reachability of every prerequisite. |
| `Steppe.City attributes` | Log base and effective attributes, sources, percentages, flat values and expiry. |
| `Steppe.City animate` | Preview the counting effect without granting power. |
| **F9** or `Steppe.City input` | Toggle gesture state, distance, target, residents and carrier counts. |
| `Steppe.City level N` or `Steppe.City hq N` | Set the selected building or HQ to an integer level from 1 to 21. |
| `Steppe.City upgrade` or `Steppe.City finish` | Complete the selected order or advance its level, or finish every active order. |
| `Steppe.City developed` | Create the fully developed 43-building test city. |
| `Steppe.City boost` or `Steppe.City clearboost` | Apply or remove five minutes of +25% production, +100% construction speed and 10% lower cost. |
| `Steppe.City workers`, `Steppe.City paths`, `Steppe.City cargo` | Toggle delivery simulation, route lines and cargo labels independently. |
| `Steppe.City low`, `Steppe.City high`, `Steppe.City cleanup` | Preview light or heavy deliveries at the selection or HQ, then return to real jobs. |

## Build and test evidence

Win64 Development Editor and Win64 Shipping compiled. BuildCookRun cooked, packaged and archived the Win64 Development game successfully. The engine reported an existing Fab plugin dependency warning for ToolsetRegistry. The Shipping executable was compiled only. The packaged runs used Development so the test harness was available. Inspection of the two executables found the `Steppe.City`, `MilestoneTour` and `SteppeLocalTestV4` strings in Development and none of those three in Shipping. The pre-existing HUD still recognizes `-SteppeCheck` for temporary language selection. Its controller test entry point is compiled out in Shipping.

The counts below are logged passing checks in the final runs. Repeated tests cover different builds or aspect ratios. The packaged total is **773** across six runs. No failed check, error, assertion, or ensure appeared in the final logs.

| Suite | Editor game | Packaged Windows | Coverage |
| --- | ---: | ---: | --- |
| Check | 124 | 124 | World data, resource nodes, selection, dragging, zoom, map routes |
| CityTour | 511 | 511 | Economy, long progression replay, all designs, relocation, tower, jobs, speedups, reload and production |
| BagTour | 55 | 56 | Stacks, presets, quantity, overflow, modal capture, language, spending, isolation. Packaged run includes the V3 city copy. |
| MilestoneTour | 59 | 59 | Four corner hits, input, pinch, focus, power, stats, paid jobs, carriers, completion and UI captures |
| PassTour | — | 5 | Mountain passes |
| SiteTour | — | 18 | Holy sites |
| MilestoneTour in English portrait | 59 | — | Second pass at 720 × 1280. The main milestone pass was Mongolian at 1440 × 900. |

The city tests exposed a stale HQ button region during relocation. Scoping controls to the active plot and retesting the hold gesture resolved it. The backpack suite expects an English start, switches to Mongolian itself and uses wall-clock timing. Runs with a forced Mongolian start or accelerated time failed those assumptions. The standard real-time English runs passed.

**Save verification.** I copied all five packaged save files to `Steppe/Saved/BeforeCityPower/SaveGames` before packaging. After the tests, all five originals had the same names and SHA-256 hashes. Testing used disposable slots and copies.

| Input | Observed result |
| --- | --- |
| Real V3 copy | Repeated migration retained the 46 legacy plots, levels and wallet. |
| Real V4 city copy | Loaded 16 of 16 buildings, then reopened the upgraded snapshot. Both loads reported 13,949 completed power and zero pending. |
| Real V4 sandbox copy in the isolated speedup slot | Loaded 31 of 31 buildings, with 2,418,718 completed power and 34,994 pending. Validation passed. |
| Controlled migration and job fixtures | Verified active timers, paid amounts, offline completion, inventory isolation, power reconstruction and silent reload. |

Logs are local under `Steppe/Saved/Logs` and `Steppe/Builds/Windows/Steppe/Saved/Logs`. The file inventory lists the final runs. From the repository root, the following commands validate the data and repeat the main editor tests.

```powershell
python Steppe/Tools/GenerateBalance.py
python Steppe/Tools/BalanceReport.py
.\Steppe\Tools\Steppe.ps1 Build
.\Steppe\Tools\Steppe.ps1 Check
.\Steppe\Tools\Steppe.ps1 CityTour
.\Steppe\Tools\Steppe.ps1 BagTour
.\Steppe\Tools\Steppe.ps1 MilestoneTour
```

## Scope and remaining checks

- The game currently has fixed walls and one Watchtower mesh design. All corners change size and work stage together. A future expanding wall must update the same corner geometry. Night lighting and separate architectural models for each tier remain future art work.
- A completely enclosed construction site can lack a walkable delivery station. Its scaffold crew and job continue. Moving workers may briefly overlap in a crowded camera view. The worker budget was tested at capacity. Physical mobile performance was not benchmarked.
- The city uses the localized **My city** label and the name supplied by Unreal PlayerState. The project has no persistent custom city name, player portrait, alliance or tribe profile. The HUD reserves the upper left for power. Unimplemented systems have unavailable rows or zero published power. Military, technology, commander and other source definitions are ready for future gameplay.
- The Unreal tests exercised touch and pinch via injected input on Windows. Physical touch hardware and audio playback remain unverified. The automated runs used `-nosound`. The gain notification and button chimes use procedural audio.
- The live Blender MCP connection was unavailable. Blender 5.3 ran locally in background mode. Local interchange tests used project geometry. Third-party AI models, a licensed body base, rig deformation, facial animation and a finished Alungoo commander were outside the verified resident pass.

## Implementation and validation checklist

- [x] 01 · Inspect geometry, topology, materials, rig and animation support. Document MCP availability and test local imports. Deliver a repeatable studio, renders, audit and character improvements.
- [x] 02 · Check four corner meshes, shared plot, level, construction, cost, prerequisites, selection, power and save lifecycle.
- [x] 03 · Check pending clicks, mouse and touch thresholds, pinch, focus cancellation, UI capture, pan from objects, placement and relocation.
- [x] 04 · Check cost-based delivery routes, fallback, proportions, cargo, carts, construction stages, pooled budget, completion, speedups and reload.
- [x] 05 · Apply shared action colors, state feedback, icons, labels and Mongolian localization.
- [x] 06 · Connect the HQ action, scrolling views, attribute details, live economy, modifier sources and expiry. Distinguish unavailable systems.
- [x] 07 · Validate all 588 power entries, contributions, pending gains, upgrades, demolition, movement, developer changes and reload.
- [x] 08 · Validate cost and time floors, unlocks, production, preserved fields and complete economic impact.
- [x] 09 · Inspect power emblem, HUD, gain animation, breakdown and building previews.
- [x] 10 · Check centralized configuration, save migration, active timers, inventory, wallet and positions.
- [x] 11 · Exercise development tools with an isolated profile and check Shipping exclusions.
- [x] 12 · Compile and run regression and milestone checks, inspect captures and record limitations.
- [x] 13 · Deliver progression and impact tables, character report, screenshots, file inventory, architecture, test results and controls.
