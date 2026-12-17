# The Great Steppe · Их Тал

A 4X strategy game in development for Windows with Unreal Engine 5.9 and C++.

## Run locally

Install Unreal Engine 5.9, the Visual Studio C++ toolchain, a Windows SDK and Python 3. Open [Editor.cmd](Steppe/Editor.cmd) to build missing modules and launch the editor, then press **Alt+P** to play. Set `UE_ROOT` for a custom engine location.

See the [project guide](Steppe/README.md) for controls, screenshots, packaging and asset generation. Packaged builds and test logs linked in the reports are local outputs.

## Project files

- [Steppe](Steppe/) contains the Unreal project, source code, assets and tools.
- [Steppe.json](Steppe.json) defines game balance. Keep it at the repository root and run `python Steppe/Tools/GenerateBalance.py` to validate changes.
- [Saved/Exchange](Steppe/Saved/Exchange/) holds the world inputs used for asset regeneration.

The [UI guide](Steppe/Tools/Art/README.md) links to the screenshots and motion reference kept in Git. Other captures in `Steppe/Screenshots/` stay local.

## Design and development

- [City improvements, power and production](docs/CityMilestone.md)
- [Building power by level](docs/BuildingPower.md) and [resource economy impact](docs/EconomyImpact.md)
- [Character inspection and Blender workflow](docs/CharacterAudit.md)
- [Original design plan](docs/plan.md)
- [Settlement balance reference](docs/Steppe.txt)
- [Settlement report](docs/SettlementReport.md)
- [Progression report](docs/ProgressionReport.md)
