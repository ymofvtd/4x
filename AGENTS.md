# Steppe game UI

- Use the [building upgrade screen](Steppe/Screenshots/Upgrades/CityUpgrade.png) as the visual standard for new and revised menus, dialogs and popups. Follow the [HUD guide](Steppe/Tools/Art/README.md) and reuse `PaperWindow` and `SteppeUI::FUpgradeArt` for the parchment, brass trim, title, close seal, cards and buttons.
- Draw resource and time icons through `ASteppeHUD::ItemIcon` using the PNGs in [Items](Steppe/Tools/Art/Items). Use the same artwork at every size. Use `CornerControl` for the white action icons at the lower right.
- Show a building’s name and level on selection. Hovering a building leaves the city view clear.
