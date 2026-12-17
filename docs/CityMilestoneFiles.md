# City milestone file inventory

[Return to the report](CityMilestone.md)

Compared with `d248dd0`, this pass changes 32 existing files and adds 64 files to the project working tree, including this inventory. The gallery contains the selected landscape references. Extra local captures, test logs, backups and generated build files are listed separately below.

## Project, balance and packaging

- Changed [`.gitignore`](../.gitignore)
- Changed [`README.md`](../README.md)
- Changed [`Steppe.json`](../Steppe.json)
- Changed [`Steppe/Config/DefaultGame.ini`](../Steppe/Config/DefaultGame.ini)
- Changed [`Steppe/README.md`](../Steppe/README.md)

## Game code

- New [`Steppe/Source/Steppe/SteppeAttributes.cpp`](../Steppe/Source/Steppe/SteppeAttributes.cpp)
- New [`Steppe/Source/Steppe/SteppeAttributes.h`](../Steppe/Source/Steppe/SteppeAttributes.h)
- Changed [`Steppe/Source/Steppe/SteppeBackpackHUD.cpp`](../Steppe/Source/Steppe/SteppeBackpackHUD.cpp)
- Changed [`Steppe/Source/Steppe/SteppeChecks.cpp`](../Steppe/Source/Steppe/SteppeChecks.cpp)
- Changed [`Steppe/Source/Steppe/SteppeCity.cpp`](../Steppe/Source/Steppe/SteppeCity.cpp)
- Changed [`Steppe/Source/Steppe/SteppeCity.h`](../Steppe/Source/Steppe/SteppeCity.h)
- Changed [`Steppe/Source/Steppe/SteppeCityHUD.cpp`](../Steppe/Source/Steppe/SteppeCityHUD.cpp)
- Changed [`Steppe/Source/Steppe/SteppeCitySave.cpp`](../Steppe/Source/Steppe/SteppeCitySave.cpp)
- New [`Steppe/Source/Steppe/SteppeDebugCity.cpp`](../Steppe/Source/Steppe/SteppeDebugCity.cpp)
- New [`Steppe/Source/Steppe/SteppeDeliveries.cpp`](../Steppe/Source/Steppe/SteppeDeliveries.cpp)
- Changed [`Steppe/Source/Steppe/SteppeEconomy.cpp`](../Steppe/Source/Steppe/SteppeEconomy.cpp)
- Changed [`Steppe/Source/Steppe/SteppeEconomyChecks.cpp`](../Steppe/Source/Steppe/SteppeEconomyChecks.cpp)
- Changed [`Steppe/Source/Steppe/SteppeGame.cpp`](../Steppe/Source/Steppe/SteppeGame.cpp)
- Changed [`Steppe/Source/Steppe/SteppeGame.h`](../Steppe/Source/Steppe/SteppeGame.h)
- Changed [`Steppe/Source/Steppe/SteppeHUD.cpp`](../Steppe/Source/Steppe/SteppeHUD.cpp)
- Changed [`Steppe/Source/Steppe/SteppeHUD.h`](../Steppe/Source/Steppe/SteppeHUD.h)
- Changed [`Steppe/Source/Steppe/SteppeInventory.cpp`](../Steppe/Source/Steppe/SteppeInventory.cpp)
- New [`Steppe/Source/Steppe/SteppeLedgerHUD.cpp`](../Steppe/Source/Steppe/SteppeLedgerHUD.cpp)
- New [`Steppe/Source/Steppe/SteppeMilestoneChecks.cpp`](../Steppe/Source/Steppe/SteppeMilestoneChecks.cpp)
- Changed [`Steppe/Source/Steppe/SteppePlotHUD.cpp`](../Steppe/Source/Steppe/SteppePlotHUD.cpp)
- New [`Steppe/Source/Steppe/SteppePointer.cpp`](../Steppe/Source/Steppe/SteppePointer.cpp)
- New [`Steppe/Source/Steppe/SteppePowerHUD.cpp`](../Steppe/Source/Steppe/SteppePowerHUD.cpp)
- Changed [`Steppe/Source/Steppe/SteppeQuickHUD.cpp`](../Steppe/Source/Steppe/SteppeQuickHUD.cpp)
- Changed [`Steppe/Source/Steppe/SteppeTestProfile.cpp`](../Steppe/Source/Steppe/SteppeTestProfile.cpp)
- Changed [`Steppe/Source/Steppe/SteppeUI.h`](../Steppe/Source/Steppe/SteppeUI.h)
- Changed [`Steppe/Source/Steppe/SteppeUpgradeHUD.cpp`](../Steppe/Source/Steppe/SteppeUpgradeHUD.cpp)
- New [`Steppe/Source/Steppe/SteppeWatchtower.cpp`](../Steppe/Source/Steppe/SteppeWatchtower.cpp)
- New [`Steppe/Source/Steppe/SteppeWatchtower.h`](../Steppe/Source/Steppe/SteppeWatchtower.h)
- New [`Steppe/Source/Steppe/SteppeWorkerChecks.cpp`](../Steppe/Source/Steppe/SteppeWorkerChecks.cpp)
- Changed [`Steppe/Source/Steppe/SteppeWorkers.cpp`](../Steppe/Source/Steppe/SteppeWorkers.cpp)
- Changed [`Steppe/Source/Steppe/SteppeWorkers.h`](../Steppe/Source/Steppe/SteppeWorkers.h)
- New [`Steppe/Source/Steppe/SteppeWorkProps.h`](../Steppe/Source/Steppe/SteppeWorkProps.h)
- Changed [`Steppe/Source/Steppe/SteppeWorksite.cpp`](../Steppe/Source/Steppe/SteppeWorksite.cpp)

## Asset import

- Changed [`Steppe/Source/SteppeImport/BuildSteppeCommandlet.cpp`](../Steppe/Source/SteppeImport/BuildSteppeCommandlet.cpp)

## Unreal art

- New [`Steppe/Content/City/SM_Resident0.uasset`](../Steppe/Content/City/SM_Resident0.uasset)
- New [`Steppe/Content/City/SM_Resident1.uasset`](../Steppe/Content/City/SM_Resident1.uasset)
- New [`Steppe/Content/City/SM_Resident2.uasset`](../Steppe/Content/City/SM_Resident2.uasset)
- New [`Steppe/Content/City/SM_Resident3.uasset`](../Steppe/Content/City/SM_Resident3.uasset)
- Changed [`Steppe/Content/City/T_UpgradeTrim.uasset`](../Steppe/Content/City/T_UpgradeTrim.uasset)

## Tools and source art

- Changed [`Steppe/Tools/Art/README.md`](../Steppe/Tools/Art/README.md)
- Changed [`Steppe/Tools/Art/UpgradeTrim.svg`](../Steppe/Tools/Art/UpgradeTrim.svg)
- New [`Steppe/Tools/BalanceReport.py`](../Steppe/Tools/BalanceReport.py)
- New [`Steppe/Tools/Characters/check.py`](../Steppe/Tools/Characters/check.py)
- New [`Steppe/Tools/Characters/resident.py`](../Steppe/Tools/Characters/resident.py)
- New [`Steppe/Tools/Characters/studio.py`](../Steppe/Tools/Characters/studio.py)
- Changed [`Steppe/Tools/GenerateBalance.py`](../Steppe/Tools/GenerateBalance.py)
- Changed [`Steppe/Tools/Steppe.ps1`](../Steppe/Tools/Steppe.ps1)

## Game captures

- New [`Steppe/Screenshots/CityPower/CityMenu.png`](../Steppe/Screenshots/CityPower/CityMenu.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Attributes.png`](../Steppe/Screenshots/CityPower/Milestone_Attributes.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Delivery.png`](../Steppe/Screenshots/CityPower/Milestone_Delivery.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Detail.png`](../Steppe/Screenshots/CityPower/Milestone_Detail.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Development.png`](../Steppe/Screenshots/CityPower/Milestone_Development.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Gain.png`](../Steppe/Screenshots/CityPower/Milestone_Gain.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Headquarters.png`](../Steppe/Screenshots/CityPower/Milestone_Headquarters.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Info.png`](../Steppe/Screenshots/CityPower/Milestone_Info.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Power.png`](../Steppe/Screenshots/CityPower/Milestone_Power.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Production.png`](../Steppe/Screenshots/CityPower/Milestone_Production.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Replenish.png`](../Steppe/Screenshots/CityPower/Milestone_Replenish.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Speed.png`](../Steppe/Screenshots/CityPower/Milestone_Speed.png)
- New [`Steppe/Screenshots/CityPower/Milestone_TowerUpgrade.png`](../Steppe/Screenshots/CityPower/Milestone_TowerUpgrade.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Upgrade.png`](../Steppe/Screenshots/CityPower/Milestone_Upgrade.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Watchtowers.png`](../Steppe/Screenshots/CityPower/Milestone_Watchtowers.png)
- New [`Steppe/Screenshots/CityPower/Milestone_Workers.png`](../Steppe/Screenshots/CityPower/Milestone_Workers.png)
- New [`Steppe/Screenshots/CityPower/README.md`](../Steppe/Screenshots/CityPower/README.md)

## Documentation

- New [`docs/BuildingPower.md`](../docs/BuildingPower.md)
- New [`docs/CharacterAudit.md`](../docs/CharacterAudit.md)
- New [`docs/CityMilestone.md`](../docs/CityMilestone.md)
- New [`docs/CityMilestoneFiles.md`](../docs/CityMilestoneFiles.md)
- New [`docs/CityVisuals.md`](../docs/CityVisuals.md)
- New [`docs/EconomyImpact.md`](../docs/EconomyImpact.md)

## Character studio and review images

- New [`docs/Characters/Resident0-ThreeQuarter.jpg`](../docs/Characters/Resident0-ThreeQuarter.jpg)
- New [`docs/Characters/Resident1-ThreeQuarter.jpg`](../docs/Characters/Resident1-ThreeQuarter.jpg)
- New [`docs/Characters/Resident2-ThreeQuarter.jpg`](../docs/Characters/Resident2-ThreeQuarter.jpg)
- New [`docs/Characters/Resident3-Back.jpg`](../docs/Characters/Resident3-Back.jpg)
- New [`docs/Characters/Resident3-Distance.jpg`](../docs/Characters/Resident3-Distance.jpg)
- New [`docs/Characters/Resident3-Face.jpg`](../docs/Characters/Resident3-Face.jpg)
- New [`docs/Characters/Resident3-Front.jpg`](../docs/Characters/Resident3-Front.jpg)
- New [`docs/Characters/Resident3-Side.jpg`](../docs/Characters/Resident3-Side.jpg)
- New [`docs/Characters/Resident3-ThreeQuarter.jpg`](../docs/Characters/Resident3-ThreeQuarter.jpg)
- New [`docs/Characters/Resident3-Wire.jpg`](../docs/Characters/Resident3-Wire.jpg)
- New [`docs/Characters/Studio.blend`](../docs/Characters/Studio.blend)
- New [`docs/Characters/Worker0-ThreeQuarter.jpg`](../docs/Characters/Worker0-ThreeQuarter.jpg)
- New [`docs/Characters/Worker1-ThreeQuarter.jpg`](../docs/Characters/Worker1-ThreeQuarter.jpg)
- New [`docs/Characters/Worker2-ThreeQuarter.jpg`](../docs/Characters/Worker2-ThreeQuarter.jpg)
- New [`docs/Characters/Worker3-Back.jpg`](../docs/Characters/Worker3-Back.jpg)
- New [`docs/Characters/Worker3-Distance.jpg`](../docs/Characters/Worker3-Distance.jpg)
- New [`docs/Characters/Worker3-Face.jpg`](../docs/Characters/Worker3-Face.jpg)
- New [`docs/Characters/Worker3-Front.jpg`](../docs/Characters/Worker3-Front.jpg)
- New [`docs/Characters/Worker3-Side.jpg`](../docs/Characters/Worker3-Side.jpg)
- New [`docs/Characters/Worker3-ThreeQuarter.jpg`](../docs/Characters/Worker3-ThreeQuarter.jpg)
- New [`docs/Characters/Worker3-Wire.jpg`](../docs/Characters/Worker3-Wire.jpg)

## Local outputs

These files and folders are on the development machine and excluded from source control.

| Location | Contents |
| --- | --- |
| `Steppe/Builds/Windows/Steppe.exe` | Packaged Windows Development launcher and adjacent cooked game |
| `Steppe/Binaries/Win64/Steppe-Win64-Shipping.exe` | Compiled Shipping binary |
| `Steppe/Saved/BeforeCityPower/SaveGames/` | Five original saves copied before packaging |
| `Steppe/Screenshots/CityPower/Portrait/` | English 720 × 1280 captures using the same 15 Milestone filenames as the gallery |
| `Steppe/Saved/CharacterStudio/Residents/` | Full-resolution before and after renders, with individual studio scenes |
| `Steppe/Saved/CityPowerTestCopy/` | Local migration run logs, settings and packaging metadata. The temporary executables, asset data and copied saves were removed. |
| `Steppe/Saved/Exchange/Sites/City/` | Generated resident geometry for Unreal import |
| `Steppe/Saved/Logs/` | MilestoneBuild, MilestoneShipping, ImportResident, CityPowerPackage, SteppeCheck, CityTour, BagTour, MilestoneTour, MilestonePortrait, CopyConverted, CopyReloaded and CopyTestV4 logs |
| `Steppe/Builds/Windows/Steppe/Saved/Logs/` | PackagedSteppeCheck, PackagedCity, PackagedBagEnglish, PackagedMilestone, PackagedPass and PackagedSites logs |
