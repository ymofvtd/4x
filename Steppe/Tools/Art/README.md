# Game UI

Use the versioned `actionColors` in [Steppe.json](../../../Steppe.json) through [ActionFaceAt](../../Source/Steppe/SteppePowerHUD.cpp). The brass nine-slice and white inner mask give raised actions their tint. Flat controls use the same colors and icon masks. The original power tamga, parcel, statistics, confirmation and cancel marks are part of [UpgradeTrim.svg](UpgradeTrim.svg). Keep the disabled face gray. The [city attributes and power views](../../Source/Steppe/SteppeLedgerHUD.cpp) reuse the shared parchment and motion. Capture them with `MilestoneTour`.

The [upgrade screen](../../Screenshots/Upgrades/CityUpgrade.png) is the visual standard for all new and revised menus, confirmations and popups. See the current [upgrade](../../Screenshots/HUD/CityUpgrade.png), [landscape backpack](../../Screenshots/HUD/Backpack.png), [portrait backpack](../../Screenshots/HUD/BackpackPortrait.png), [confirmation](../../Screenshots/HUD/ConfirmPacks.png) and [resource popup](../../Screenshots/HUD/Node_Farm.png).

- Use [PaperWindow](../../Source/Steppe/SteppeUI.cpp) for the brass rim, illustrated parchment, knot banner and centered heading. Dismiss popups by dragging or tapping outside. Keep headers free of close icons. Reuse [FUpgradeArt](../../Source/Steppe/SteppeUI.h) for parchment cards, brass actions, flat faces and the shared palette. Use the flat style of `ActionFaceAt` for Gather and building actions. Leave the map visible around anchored popups.
- Use [AGFutura Mon Regular](../../Content/Fonts/AGFuturaMon.ttf) for both English and Mongolian. Use the HUD's `Label` helper with a maximum width next to other controls. Use `FTextTransformer::ToUpper` for uppercase headings. Show one language at a time through `Local`, including names, levels, resources and time units.
- Use `ItemIcon` for every resource or time icon, including wallet counters, prices, inventory, world nodes and atlas shortcuts. Keep quantities and levels live. Show building names and levels on selection. [Building actions](../../Screenshots/HUD/BuildingActions.png) and the backpack [open over 220 ms](../../Screenshots/HUD/PopupMotion.mp4).
- Use `CornerControl` for the [outlined white backpack, hammer and globe](../../Screenshots/HUD/CityStarter.png). In the city, the backpack sits left of the globe and the hammer above it. Wallet icons extend over the left, top and bottom edges of the translucent `Panel` from [CityHUD.svg](CityHUD.svg).
- Use a lowercase `x` for dimensions and multipliers. The supplied font shows a Cyrillic Ч at the multiplication sign's code point.
- Keep the backpack and Speed Up menus open during drags. Use the same visible bounds for dragging and clipping the rows. A drag cancels a pending button click. Only popups, including confirmations over these menus, dismiss on drag.

Use the shared `FPopupMotion` in SteppeUI.h for the 220 ms entrance and 160 ms exit. Each closing popup loses its controls immediately. Show worksite and speedup progress with `ProgressLine` under the countdown and keep the action icon borderless.

## Building upgrades

[SteppeUpgradeHUD.cpp](../../Source/Steppe/SteppeUpgradeHUD.cpp) uses [UpgradeTrim.svg](UpgradeTrim.svg) for the brass frame, Хээ угалз, cards and buttons. The source sheet uses a 512 × 512 coordinate system. The game sizes the corners independently of the stretched centers. [UpgradeParchment.png](UpgradeParchment.png) leaves the bottom margin clear for the level and timer.

### Shared item icons

The 512 × 512 transparent PNGs in [Items](Items) are the editable sources. The importer packs [food](Items/Food.png), [wood](Items/Wood.png) and [stone](Items/Stone.png) above [iron](Items/Iron.png), [gold](Items/Gold.png) and the [hourglass](Items/Hourglass.png). The order follows `EResource` with the time icon in the final slot. [UpgradeItems.png](UpgradeItems.png) is the original artwork kept for reference.

Run `.\Tools\Steppe.ps1 UpgradeHUD` from the project directory to rebuild `Content/City/T_Upgrade*.uasset` from the six icons, parchment and trim. Run `.\Tools\Steppe.ps1 CityHUD` for the white controls. Check the rendered panels with `CityTour`, `BagTour` and `Check`. To record the selection, information card, upgrade preview and backpack opening and closing, add `-PopupFrames -UseFixedTimeStep -FPS=30` to the `-SteppeCheck -CityTour` command. The 180 PNGs start at `PopupFrame000.png`. Use `-SteppeMN` for a Mongolian map or city tour. These checks leave the player’s language preference untouched.

The built-in image generator created the original item sheet and parchment with the following prompts.

<details>
<summary>Resource and time icons</summary>

```text
Use case: stylized-concept
Create one transparent game sprite atlas for The Great Steppe, a Mongolian medieval city-building strategy game. Landscape 1536 x 1024 with a perfectly regular 3-column 2-row grid of 6 equally sized square slots. Fill each slot with ONE isolated inventory icon. Invisible grid. True transparent alpha between and all around each icon. Each centered exactly in its square with about 12% padding on all four sides. Absolutely no overlap, no cutoffs. 
Top row, left to right: (1) A ripe golden wheat sheaf of six plump distinct full ears fanning out, tied with a cord, angled from bottom left to upper right. (2) A neat bundle of three cinnamon brown timber logs tied with rope, end grain round golden rings visible facing lower left. (3) A stack of three chunky rough-cut cool pale blue-grey quarry stone blocks, hewn granite with chipped edges.
Bottom row, left to right: (4) Several refined metallic dark steel iron ingots in a low pyramid stack, polished silver glinting top faces and deep indigo sides, crisp chamfered oblong shapes. (5) Shiny warm golden coins, a stack with one big tilted coin bearing a simple embossed Mongolian endless knot symbol. (6) An upright ornate antique hourglass with bronze-gold finials, dark wooden posts and turquoise sand trickling inside clear luminous glass.
Illustrated 3D hand-painted fantasy strategy-game HUD art. Bold, elegant, high-end painterly realism with simplified forms, warm light from top left, sculpted depth, rich deep shadow edges, vibrant colors and bright edge highlights. Chunky shapes legible at 50 pixels against navy blue. Consistent scale, sharp focus, slight isometric view. No words, no letters, no numbers, no frame, no tile, no badge, no backdrop or ground, no cast shadows, no glow effects, no extra objects.
```

</details>

<details>
<summary>Parchment and landscape</summary>

```text
Use case: illustration-story
A very wide 2:1 landscape texture, a blank sheet of light warm peach-cream parchment filling the entire picture from edge to edge, with a delicate SMALL traditional watercolor landscape painted ONLY along the leftmost third. This is stationery for a historical Mongolian game UI. Authentic subtle fiber grain, softly mottled warm honey around the edges, very lightly textured and clean. Base paper color about #FFE6BF. No paper edges, no borders, no fold lines, no text or symbols, no composition in the right two-thirds.
On the extreme left, in the middle height of the page, a beautiful luminous atmospheric vignette of the Mongolian steppes, successive layers of misty distant smoky blue and desaturated teal Altai mountains with snow-capped crags, golden ochre rolling grasslands, small clusters of fine ink pines framing just the extreme left edge. Very subtle cream cloud wisps. Use finely detailed brushwork, beautiful faded gouache-and-ink illustration on paper. Muted colors with exquisite detail. The painted area is feathered seamlessly into the bare paper by 38% of the image width. The center and whole right 62% must be entirely blank light warm apricot parchment. Leave a border of pure parchment empty across the top 12% and bottom 24%, the land fades away gradually into empty paper below. Full bleed. No people, no buildings, no horses, no obvious sun or moon, no objects, no writing, no frame, no lettering, no decorative border, no harsh lines, no torn edges.
```

</details>

## Resource level tag

[T_ResourceTag.png](T_ResourceTag.png) is the source for [the HUD texture](../../Content/Art/T_ResourceTag.uasset). The built-in imagegen tool adapted the supplied pendant photo. The square PNG keeps the pendant centered and the round face at 66% of the image height. The game draws the current level there.

For a reimport, keep the UI texture group, UserInterface2D compression and Sharpen2 mip generation.

### Image prompt

> Edit the supplied bronze pendant photo into one transparent game HUD sprite. Keep the original front view, silhouette, warm aged bronze, top hanging loop, ornate raised guardian face crest and broad circular metal rim. Remove all lettering from the round lower face. Leave that disk blank, dark matte brown patinated bronze with a subtle texture, ready for a level number drawn separately. Strengthen the warm gold highlights on the raised edges and deepen the shadows for legibility at 30 pixels wide. Keep the whole pendant upright, symmetrical and tightly framed on a portrait canvas. Fully transparent outside the pendant and through the loop. No shadows outside its silhouette, no background, text, numbers or other objects.
