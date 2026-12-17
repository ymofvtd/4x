# The Great Steppe · Backpack and city progression

15 December 2026 · Unreal Engine 5.9 · Win64

[Play with existing saves](../Steppe/Builds/Windows/Steppe.exe) · [Shipping build](../Steppe/Builds/MilestoneShipping/Windows/Steppe.exe) · [Controls](../Steppe/README.md#controls) · [Test totals](../Steppe/Saved/MilestoneVerification/Tests.csv)

## Playing and testing

- **B** or the satchel opens Resources and Speedups. The language button switches between English and Mongolian. The grid scrolls with the wheel or arrows. Select an item, enter a count or choose Max, review the exact result, then use it. Escape cancels confirmation or closes the panel.
- **C** or the hammer opens construction. Select a design or a placed building for costs and shortages. Open packs on the appropriate row, close the backpack and click Build or Upgrade separately. A valid ground click submits a placement. Shift keeps a producer blueprint selected between jobs without queuing any charge.
- **F8** or **B → Tools → Enter test profile** opens the local developer controls in editor and Development games. **Return to normal** restores the original city. **Reset test profile** requires confirmation. Only a new or reset test profile starts with all 51 stacks full and ordinary starting funds. Fill replaces all counts. Refill replaces the selected count. The other controls set wallet amounts, clear the backpack, advance the test clock in seconds and finish a selected job.
- The existing desktop launch path uses the updated Development package. A [separate Development package](../Steppe/Builds/MilestoneDevelopment/Windows/Steppe.exe) contains no player saves. The test profile uses `SteppeLocalTestV4` and requires a standalone local controller. The Shipping target excludes these controls and rejects sandbox data in the normal slot.

## Findings and decisions

The old initial grant was 1,000 per resource. Both production and gathering applied a separate 2,000 limit plus 500 per Warehouse level. A level 1 Warehouse therefore stopped income at 2,500. The old controller used floating-point stocks, 32-bit getters and a 32-bit save validation ceiling. The HUD reflected these limits. There was no separate producer buffer, replicated wallet or network economy payload in the project.

The old catalog capped levels at three, calculated costs and times from linear formulas and only reported HQ requirements through level three. The loader also compared paid work to the old duration curve. The new code reads target rows for levels 1–21. The controller checks the completed HQ level, current instance, free builder, slot on placement, collision and wallet. Level 21 displays MAX. Each producer type gains slots at HQ 1, 5, 10 and 15. The original controller had no builder count, so new work uses one builder. Simultaneous paid jobs imported from old saves finish independently. The starter HQ is movable and protected from demolition. A legacy layout with no HQ can place the free first row.

[Steppe.json](../Steppe.json) is the only build-time balance source. UnrealBuildTool invokes [GenerateBalance.py](../Steppe/Tools/GenerateBalance.py) with the engine's Python and writes `SteppeBalance.inl` under Intermediate. The generator checks exact resource fields, item identities, level coverage, duplicate keys and integer bounds. The balance data covers 588 building levels. The original mesh, icon and save keys keep their order. [Buildings.inl](../Steppe/Source/Steppe/Buildings.inl) maps each key explicitly. Headquarters maps to `main_headquarters`, the other 27 map from PascalCase to snake_case, and legacy `SilverMine` resolves to `GoldMine`. The five resource indexes remain Food, Wood, Stone, Iron and Gold. The baked landscape's 32-bit node capacity is widened on import.

The five producers use the exact hourly curves for completed levels. HQ controls unlocks and gives each newly completed level one 1,000 pack of each resource and two 5-minute speedups. Full stacks queue rewards and deliver them as space becomes available. The Warehouse displays `protectedEach` for future protection. No protection gameplay or additional stat curves are defined for the 21 other non-producing designs. Their existing visuals, descriptions, placement and progression remain available.

## Saves and timing

`CityLayoutV4` imports V3, V2 or V1 in that order. It preserves the old files, V3 plots, gathered reserves, balances, completed levels and paid work. V3 fractions convert to the nearest 1/3,600 unit and outstanding timers round up to a whole second. Older layouts without wallet fields receive starting funds at conversion. The old saves had no elapsed-time timestamp, so offline settlement begins at migration. Completed HQ levels receive no retroactive rewards.

The game thread settles UTC seconds before transactions. An injectable clock supplies deterministic tests. The standalone game has no server clock and ignores backward movement until local time catches up. Crediting splits at each completion and retains the prior rate while upgrading. The technical ceiling is 999,999,999,999,999 per resource. Sealed packs never pay charges. Job IDs survive relocation, stale requests are rejected, and transaction IDs persist across restarts. A single snapshot holds the balances, carried fractions, timestamp, jobs, inventory, rewards, transaction history and depletion. Windows replaces the file by same-directory rename after serializing the snapshot. Damaged or incompatible saves disable writes.

## Verification

The [editor](../Steppe/Saved/Logs/FinalBuild.txt), [Development](../Steppe/Saved/Logs/FinalDevelopment.txt) and [Shipping](../Steppe/Saved/Logs/FinalShipping.txt) builds succeeded. The [Development package](../Steppe/Saved/Logs/MilestoneDevelopmentPackage.txt) and [Shipping package](../Steppe/Saved/Logs/MilestoneShippingPackage.txt) cooked successfully. The final Shift-click fix only changed C++ and tests. Both packages received the relinked binaries. The counts below include repeated runs at different window sizes.

| Test run | Editor game | Windows Development |
| --- | ---: | ---: |
| [City and economy](../Steppe/Saved/MilestoneVerification/FinalCity/FinalCity.log) | 439 | [439](../Steppe/Saved/MilestoneVerification/WinFinalCity/WinFinalCity.log) |
| [Backpack at 1440 × 900](../Steppe/Saved/MilestoneVerification/FinalBag/FinalBag.log) | 36 | [36 at 1280 × 720](../Steppe/Saved/MilestoneVerification/WinFinalBag/WinFinalBag.log) |
| [Backpack at 720 × 1000](../Steppe/Saved/MilestoneVerification/FinalNarrow/FinalNarrow.log) | 36 | [36 at 640 × 960](../Steppe/Saved/MilestoneVerification/WinFinalNarrow/WinFinalNarrow.log) |
| [World and gathering](../Steppe/Saved/MilestoneVerification/FinalWorld/FinalWorld.log) | 105 | [105](../Steppe/Saved/MilestoneVerification/WinFinalWorld/WinFinalWorld.log) |
| [Site tour](../Steppe/Saved/MilestoneVerification/Sites/Sites.log) | 18 | [18](../Steppe/Saved/MilestoneVerification/WinSites/WinSites.log) |
| [Pass tour](../Steppe/Saved/MilestoneVerification/Passes/Passes.log) | 5 | [5](../Steppe/Saved/MilestoneVerification/WinPasses/WinPasses.log) |
| **Total passed** | **639** | **639** |

- The ordinary replay completed 902 paid jobs without developer grants or opening packs, covered every unique target row, reached level 21 on all 43 plots and rejected level 22 without payment. A separate JSON replay matched its 24,848,514 simulated seconds and final balances.
- Checks crossed 2,499 to 2,501 with a level 1 Warehouse, exceeded 32-bit totals, preserved exact balances on reload and stopped at the technical cap. From zero, 199,999,999 five-million packs yielded exactly 999,999,995,000,000. Another pack failed without loss. The half-hour pasture upgrade fixture produced 400 food in one hour.
- Tests covered the 3,601-second job, a one-second remainder, confirmation for 3,599 excess seconds, 30 seconds of excess, exact finish, no job, cancellation, expiry during use, changed quantities, duplicate requests, interrupted sessions, reward overflow, test reset and profile switching.
- A copy of the actual V3 save retained all 46 buildings including four hospitals, every plot and level, and all five balances at 2,500 through two loads. The copied city reached HQ 4 for the correct price and received one reward set. The three original saves still match the [pre-test SHA-256 hashes](../Steppe/Saved/PreMilestoneSaveHashes.csv).
- A separate real-time [restart check](../Steppe/Saved/MilestoneVerification/ReleaseCheck.txt) opened a V3 copy in Development, resumed V4 in Shipping, interrupted Shipping after its save and reopened it in Development. All five balances and remainders matched both elapsed intervals exactly. The Shipping binary retained normal item IDs and omitted the test save name and developer controls.

The offscreen tests exercised real rendered HUD buttons and keyboard input. Shipping was smoke-tested with isolated saves. The automated tours themselves compile out of Shipping. Windows sleep and resume were simulated by advancing the clock, without suspending the user's machine. Physical touch devices, non-Windows platforms and multiplayer were outside these runs. The existing Unreal Fab plugin dependency warning remains. Deliberately damaged test saves emitted the expected write-protection warnings.

## Changed files

| Area | Files |
| --- | --- |
| Source data integration | `Tools/GenerateBalance.py`, `Source/Steppe/Steppe.Build.cs`, `Buildings.inl`, `SteppeResources.h`, `SteppeCity.h` |
| Game, economy and saves | `SteppeGame.h/.cpp`, `SteppeGrid.h/.cpp`, `SteppeCity.cpp`, `SteppeEconomy.cpp`, `SteppeInventory.cpp`, `SteppeCitySave.cpp`, `SteppeTestProfile.cpp` |
| HUD | `SteppeHUD.h/.cpp`, `SteppeCityHUD.cpp`, `SteppeBackpackHUD.cpp`, `SteppeFormat.h` |
| Automation | `SteppeChecks.cpp`, `SteppeEconomyChecks.cpp`, `SteppeBagChecks.cpp`, `Tools/Steppe.ps1` |
| Documentation and output | `README.md`, `ProgressionReport.md`, `Screenshots/Progression`, Windows packages under `Builds` |

C++ filenames above are relative to [Source/Steppe](../Steppe/Source/Steppe). Run `Build.cmd` and then `.\Tools\Steppe.ps1 CityTour`, `BagTour`, `Check`, `Tour` or `PassTour` from the project directory. The extra three real-save checks in BagTour run when its game process also receives `-SampleV3=<path-to-a-copy>`. The three supplied references remain unchanged.
