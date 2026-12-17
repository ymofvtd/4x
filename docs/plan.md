# Project: ИХ ТАЛ — The Great Steppe

You are acting as a senior Unity game developer, technical artist, game designer, and software architect.

We are beginning development of an original mobile-first multiplayer 4X strategy game inspired by the Mongolian steppe and the period preceding the formation of the Mongol Empire.

You have access to my existing Unity project and configured MCP tools, including Unity and Blender where available. Use these tools to inspect, create, implement, and verify actual project assets and functionality rather than merely providing code examples or instructions.

## 1. Game vision

Working title: ИХ ТАЛ (The Great Steppe) - Use the English name for the game.

The game takes place in a fictionalized version of the medieval Mongolian Plateau.

Players begin as minor noyon leaders, develop nomadic settlements, raise armies, gather resources, form alliances, compete for territory, and eventually establish their own empires.

The game draws inspiration from the accessibility and persistent-world strategy of Rise of Kingdoms, but must establish its own original visual identity, world structure, gameplay mechanics, and assets.

The primary audience is Mongolian players.

Target platforms:

- Android and iOS first.
- Desktop support in the future.
- Landscape orientation.
- Mongolian-first localization, with future support for English.

Core design philosophy:

**Peaceful by nature, competitive by necessity.**

The world should feel beautiful, relaxing, welcoming, and alive during peaceful gameplay, while its geography and uneven distribution of resources naturally create strategic competition between players.

## 2. Current development objective

Implement Phase 01: World Map Foundation.

Do not attempt to implement the complete game.

The objective is to create a functional, visually appealing, extensible 3D world map prototype that can serve as the foundation of future settlement, resource gathering, army movement, territory ownership, alliance, and multiplayer systems.

Prioritize environmental beauty, camera responsiveness, map readability, mobile performance, and clean architecture.

## 3. Inspect the existing project

Before making changes:

- Inspect the Unity version.
- Inspect the currently configured render pipeline.
- Inspect installed packages and input systems.
- Inspect existing scenes, assets, scripts, and project settings.
- Check the capabilities of connected MCP tools.
- Preserve existing working configurations.
- Identify potential compatibility issues.

Use the existing compatible rendering pipeline. Prefer URP for mobile development where appropriate, but do not perform an unnecessary pipeline migration.

Do not install unnecessary packages or introduce paid third-party dependencies.

After inspection, proceed with implementation.

## 4. Visual art direction

Create a colorful, stylized, handcrafted-looking 3D environment inspired by the natural landscapes of Mongolia.

The environment must not resemble a dark, desaturated, gritty medieval warfare game.

Avoid:

- Excessive gray and brown colors.
- Photorealistic military aesthetics.
- Dark fantasy environments.
- Heavy fog and depressing lighting.
- Excessive bloom.
- Generic European medieval architecture.
- Visually noisy terrain.
- An obviously flat procedural test environment.

Aim for:

- Rich green rolling grasslands.
- Clear turquoise rivers and lakes.
- Warm golden sunlight.
- Colorful wildflowers.
- Soft, rounded hills.
- Distinctive mountain silhouettes.
- Snow-covered mountain peaks.
- Beautiful clusters of stylized trees.
- Warm sandy desert regions.
- Open, expansive pastures.
- Soft natural shadows.
- A welcoming and peaceful atmosphere.
- Strong readability at different camera zoom levels.

The environment should feel like a beautiful miniature living world.

Use original stylized geometry and materials. Create reusable low-poly environmental assets using Blender MCP where appropriate.

Visual quality should come from thoughtful composition, color harmony, lighting, silhouettes, and environmental variety rather than high polygon counts or expensive effects.

## 5. World map structure

Create a handcrafted-feeling prototype map inspired by Mongolia's geography, without attempting to reproduce modern national borders or exact geographic scale.

Use an initial configurable map size of approximately 1024 × 1024 Unity world units.

Treat this size as a prototype value, not a permanent production-world dimension.

Include six connected geographic regions:

### Central Grasslands — Төвийн тал

- Green rolling hills.
- Wide open pastures.
- Small rivers.
- Abundant food and livestock potential.
- Suitable starting area for players.

### Northern Forests — Хойд тайга

- Dense stylized forest clusters.
- Lakes and streams.
- Abundant timber.
- Limited horse pastures.

### Western Mountains — Алтайн нуруу

- Large mountain formations.
- Snow-covered peaks.
- Narrow strategic passages.
- Abundant iron.
- Limited food production.

### Eastern Steppe — Дорнод тал

- Vast open grasslands.
- Gentle elevation changes.
- Excellent horse pastures.
- Limited timber and iron.

### Southern Desert — Говь

- Warm golden sandy terrain.
- Rock formations.
- Sparse vegetation.
- Valuable mineral and trade opportunities.
- Limited food and water.

### River Valley — Голын хөндий

- A winding river.
- Fertile land.
- Natural river crossings.
- High food potential.
- Strategic transportation routes.

Ensure transitions between regions appear organic and visually natural.

Do not divide the world into obvious rectangular biome sections.

The map should contain meaningful geographic obstacles, open travel corridors, river crossings, mountain passes, valleys, and natural strategic chokepoints.

## 6. Strategic resource distribution

The long-term gameplay objective is for geography to influence player decisions.

Every region should offer advantages and disadvantages. No single region should contain abundant quantities of every resource.

Create an editable resource distribution configuration for these initial resources:

- Food — Хүнс
- Wood — Мод
- Iron — Төмөр
- Horses — Адуу
- Silver — Мөнгө

Use the following relative distribution as an initial design target:

| Region             | Food      | Wood      | Iron      | Horses    | Silver    |
| ------------------ | --------- | --------- | --------- | --------- | --------- |
| Central Grasslands | High      | Medium    | Low       | High      | Low       |
| Northern Forests   | Medium    | Very High | Low       | Low       | Medium    |
| Western Mountains  | Low       | Medium    | Very High | Low       | High      |
| Eastern Steppe     | High      | Low       | Low       | Very High | Low       |
| Southern Desert    | Very Low  | Very Low  | High      | Low       | Very High |
| River Valley       | Very High | Medium    | Low       | Medium    | Medium    |

Represent these resource opportunities with simple recognizable environmental objects or temporary visual markers.

Resource scarcity should eventually motivate trade, diplomacy, settlement migration, territorial expansion, and warfare.

Do not implement the actual resource economy, gathering timers, inventory, or resource consumption yet.

## 7. Terrain and map architecture

Build the map using an extensible, data-driven architecture.

Separate the following concepts:

- Visual terrain.
- Logical world coordinates.
- Geographic regions.
- Terrain types.
- Resource opportunities.
- Movement properties.
- Future territory ownership.
- Future settlement placement.

Prepare a configurable logical grid underneath the visually organic 3D world.

The grid must not be visible during normal gameplay.

Use stable tile or cell identifiers and world-to-grid coordinate conversion.

Each logical cell should be capable of storing or referencing:

- Grid coordinates.
- World position.
- Elevation.
- Terrain type.
- Region identifier.
- Movement cost.
- Walkability.
- Resource potential.
- Settlement suitability.

Do not create a separate GameObject for every logical grid cell.

Keep world data independent from visual representations to support future authoritative multiplayer simulation.

Use ScriptableObjects or other appropriate serializable configurations for editable map definitions and biome settings.

Use deterministic seeded generation for repeated environmental placement where appropriate, while allowing manually authored landmarks and terrain composition.

## 8. Camera system

Implement a smooth, responsive strategy-game camera.

The camera should use a tilted perspective suitable for an isometric-style strategy game.

Mobile controls:

- Single-finger drag to pan.
- Two-finger pinch to zoom.
- Smooth movement and deceleration.
- Touch input that does not interfere with UI.
- Map boundary constraints.

Desktop development controls:

- Mouse drag to pan.
- Mouse wheel to zoom.
- WASD or arrow-key movement.
- Optional configurable keyboard shortcuts.

Camera requirements:

- Adjustable tilt.
- Adjustable minimum and maximum zoom.
- Smooth zoom transitions.
- Zoom-dependent movement sensitivity.
- Terrain-aware minimum camera height.
- No clipping through mountains or terrain.
- No abrupt movement.
- Frame-rate-independent camera behavior.

Create an attractive default camera position overlooking a green valley, a winding river, nearby trees, and distant mountains.

The first impression when entering Play Mode should be visually appealing.

## 9. Environmental assets

Create a reusable collection of original stylized environmental assets.

Initial asset targets:

- Three to five grass variations.
- Three wildflower variations.
- Three deciduous tree variations.
- Three conifer tree variations.
- Five rock variations.
- Three mountain or cliff variations.
- Two desert rock variations.
- A small Mongolian ger.
- A grazing horse or simple horse placeholder.
- Small resource deposit markers.

Use Blender MCP where available to create original low-poly meshes.

Keep asset proportions, materials, silhouettes, and color palettes visually consistent.

Use shared materials, instancing, LODs, and other appropriate optimization techniques.

The Mongolian ger and horse are environmental scale references for now, not functional gameplay entities.

Do not spend excessive time on detailed character models or animations.

## 10. Living world atmosphere

Add lightweight environmental details that make the map feel alive:

- Subtle grass movement where performant.
- Gentle tree movement where appropriate.
- Flowing or softly animated river water.
- Small clusters of wildflowers.
- Grazing horse placeholders.
- Soft environmental movement.

Prioritize simple, inexpensive effects.

The world should communicate tranquility and natural beauty even when no battles or player actions are happening.

## 11. Developer debug tools

Create an optional developer-only debug overlay.

The overlay should support:

- Showing and hiding the logical grid.
- Displaying region boundaries.
- Displaying resource opportunities.
- Displaying movement restrictions.
- Inspecting a selected grid cell.
- Displaying world coordinates.
- Displaying terrain type.
- Displaying region name.
- Displaying current frame rate.

Debug visualization must be disabled by default during normal gameplay.

Include simple color-coded region and resource overlays to help verify map balance.

## 12. Suggested project organization

Organize newly created assets within a dedicated project directory:

Assets/\_Game/

- Art/
  - Environment/
  - Materials/
  - Models/
  - Textures/
  - Shaders/
- Audio/
- Data/
  - Biomes/
  - Regions/
  - Resources/
- Prefabs/
  - Environment/
  - World/
- Scenes/
- Scripts/
  - Core/
  - World/
  - Camera/
  - Input/
  - Resources/
  - Debug/
- Settings/
- UI/
- Editor/
- Tests/

Adapt this structure if the existing project already has a suitable organization.

Use clear English identifiers in source code and stable internal IDs. Keep player-facing Mongolian strings separate from gameplay logic.

## 13. Mobile performance requirements

Design for mid-range mobile devices from the beginning.

Prioritize:

- Shared materials.
- GPU instancing where supported.
- Efficient terrain rendering.
- Limited real-time shadow distance.
- Appropriate LOD groups.
- Culling.
- Low draw calls.
- Efficient vegetation placement.
- Minimal per-frame allocations.
- Lightweight shaders.
- Configurable quality settings.

Target 30 FPS on representative mid-range mobile hardware, with a 60 FPS option for capable devices.

Treat these as performance goals, not verified results until actual device testing is completed.

Avoid premature complexity, but do not build systems that obviously prevent future scaling.

## 14. Scope restrictions

Do not implement:

- Multiplayer networking.
- Authentication.
- Backend infrastructure.
- Payment systems.
- Commander recruitment.
- Combat.
- Army movement.
- City construction.
- Alliance systems.
- Complete resource gathering.
- Fog of war.
- Final production UI.
- A full historical simulation.

Prepare sensible extension points for these future systems without implementing them prematurely.

## 15. Deliverables

Complete the following:

1. A playable Unity scene named WorldMap_Prototype.
2. A colorful, visually coherent 3D environment.
3. Six geographically distinct regions.
4. A configurable logical world grid.
5. Region and terrain data definitions.
6. Configurable resource distribution.
7. Smooth mobile and desktop camera controls.
8. Reusable environmental prefabs.
9. Optional developer debug visualization.
10. A clean, extensible project structure.
11. Basic tests for coordinate conversion and map data consistency.
12. A project README describing architecture, controls, implemented features, known limitations, and next steps.

Where appropriate, use Unity Editor tools to make world generation and configuration repeatable.

## 16. Acceptance criteria

Phase 01 is considered complete when:

- The scene opens successfully in Unity.
- There are no project compilation errors introduced by this phase.
- Entering Play Mode presents an attractive Mongolian-inspired environment.
- Camera movement and zoom work smoothly.
- Camera movement remains within map boundaries.
- All six regions are visually distinguishable.
- Terrain transitions look natural.
- Resource opportunities differ meaningfully between regions.
- Logical map data can be inspected independently from visual terrain.
- Environmental assets are reusable.
- Debug overlays work correctly.
- The project remains suitable for future mobile development.

Verify these criteria using available Unity tools and tests.

## 17. Execution instructions

Work incrementally.

First inspect the project, then establish the scene, terrain, camera, world data, environmental assets, resource distribution, lighting, optimization, and testing.

Use the configured MCP tools to perform actual implementation wherever possible.

Do not merely describe what should be done.

Avoid modifying unrelated project files. Do not delete existing assets or overwrite important work without necessity.

If a tool or capability is unavailable, implement an appropriate local alternative where possible and clearly document the limitation.

Make reasonable technical decisions independently when they are reversible.

At completion, provide a report containing:

- Implemented features.
- Created and modified files.
- Architectural decisions.
- Controls.
- Test results.
- Known limitations.
- Performance observations.
- Screenshots if supported.
- Recommended next development milestone.

The priority is to create a beautiful world that players will want to inhabit before we introduce the systems that make them fight over it.

Begin Phase 01 now and update this plan on every change.

## Phase 01 development log · 2026-12-12

- Checked the existing Unity 6000.7.0f1 project, desktop and mobile URP settings, Input System, test dependencies, sample content and installed tools. Saved a local baseline archive. Created WorldMap_Prototype with Unity Pipeline in Assets/_Game and separated the runtime assembly. The original scene and packages remain intact.
- Added the editable six-region world definition, travel rules, five resource weights and deterministic cell opportunities. The row-major grid uses centred XZ coordinates and stores data without per-cell GameObjects.
- Shaped the six biomes with blended elevation and colour fields. Added the Altai ridge and saddles, tributary, northern lakes, central camp terrace, paths, meandering main channel and shallow crossings. Connected Blender 5.3 through the installed add-on.
- Authored the Blender nature kit generator in Tools/Nature.py with three grasses, three wildflowers, six trees, five rocks, three crags, two sandstone formations, a felt ger, three horses, resource deposits, a berry bush and a ribbon cairn.
- Added URP shaders for warm stylized lighting, distant haze, tree and grass sway, drifting cloud shade, shoreline foam and moving turquoise water. The developer survey is a material overlay on the same ground.
- Corrected the reserved shader name reported by DX12 and standardized shader line endings.
- Built terrain in independently culled patches with a shared height lattice. Added spatial vegetation batches, instancing, distant tree meshes and a generated single-channel contact shadow texture.
- Connected seeded resource markers and groves to the world model. Composed the river camp, cairns, grazing horses, stepping stones, tree stands and wildflower drifts. Added runtime regeneration and the mobile frame-rate choice.
- Added adjustable tilt and zoom, drag inertia, keyboard and multi-touch gestures, interface exclusion, clamped focus, home navigation and height checks along the camera sightline.
- Implemented a development-only survey panel and region bookmarks. Added toggles for the grid, colour-coded boundaries, actual opportunities and movement costs, plus tap-to-inspect cells and a frame counter.
- Replaced the deprecated Unity 6.7 development build symbol and added a runtime check for the developer panel.
- Added repeatable Unity Editor commands to import the Blender output, create shared materials, mesh assets and prefabs, configure the camera and sun, and put the prototype first in the build list. Chose landscape rotation and the English product name.
- Imported 30 prefabs through Unity, saved the configured scene, and preserved SampleScene as a second build scene.
- First Play Mode review identified excessive camera lift near steep peaks, early tree simplification and two trees on the water. Bounded the lift, clamped the eye, reduced close spurs, adjusted snow and sky colours, expanded tree detail and relocated the east-bank grove.
- Added a repeatable Play Mode sweep for camera bounds, minimum terrain clearance, zoom limits and the northern lake regression.
- Camera sweep passed 4,900 poses at the default scale. Added Edit Mode checks for grid edges, round trips, deterministic opportunities, geography, crossings, travel connectivity, regional advantages, shaders and prefabs.
- All nine initial Edit Mode cases passed. Refined far trees into tiered pines and trunked birches, shortened the mobile detail range, faded distant contact shadows, and suppressed drags starting outside the game window.
- Verified all survey layers in Play Mode. Changed the camera to orbit upward based on the steepest intervening sightline and moved the forest and Altai bookmarks to frame the river mouth and mountain pass.
- The revised sweep passed with 20 units of minimum sampled clearance. Added a Play Mode check that drives temporary Unity Input System devices and restores the view.
- The unfocused Editor routed the first synthetic events away from the game. The input check now uses temporary player-like routing during the test and restores the original settings in a finally block.
- Unity disposed its default transient settings when replaced. Removed the temporary devices and changed the input check to save and restore the two routing flags directly.
- Explicitly enabled the three virtual devices in the input check because the Editor initially disables devices added while unfocused.
- All six simulated input checks passed. Saved and reopened the editable Blender source with 30 models in the active scene. Kept nine reviewed Unity captures, one for each region and three survey views.
- Restored the temporary editor input defaults after the earlier test fixture caused a Play Mode exit assertion. Repeated the corrected input suite through a start and stop cycle, verified zero errors and warnings, reopened the prototype, and reran the camera sweep.
- Documented the controls, architecture, art regeneration, scene build, results, nine screenshots and limitations in My4XGame/README.md. At the default camp the Windows Editor reported 4,199 submitted instances, 93 draws and 675,824 triangles at 2560 × 1440. Android and iOS testing remains outstanding.

## Phase 01 map revision · 2026-12-13

- Levelled the plains, lowered the northern and western ridges, and removed the tributary and its source pond. The narrower main river retains three fords.
- Cleared the opening meadow, removed ger and animal placements, and reduced the default tree count from 2,485 to 970. Horse opportunities remain in the resource survey.
- Raised the starting camera pitch from 21° to 54° and the fully zoomed-out pitch to 70°. Updated the scene builder and refreshed the six region and three survey views.
- Verified the revised scene in a separate Unity 6000.7.0f1 project copy. All nine Edit Mode tests, 4,900 camera poses and six input checks passed. Regenerating seed 1206 produced the same placement counts and 9,845 level settlement cells.

## Three-zone world and development frame limit · 2026-12-13

- Preserved the old southwest map as Zone 1, including the original six biomes, meadow, fords and 1,386 opportunities. A cell-by-cell checksum of terrain, elevation, region, settlement eligibility and resources matched the original seed 1206 map.
- Expanded the grid to 384 × 384 at 8-unit spacing. The north and east approaches through Zone 2 cover twice the original area. Zone 3 covers six times that area. The hub at (1024, 1024) contains 1,631 opportunities across 3,228 cells. All five resources are reachable from camp.
- Adjusted the terrain lattice, backdrop, camera, vegetation culling, shadow mask and survey coordinates for the expanded world. Added the Zones overlay, focus and selection labels, and 7–9 bookmarks. The gold centre marks the richest ground.
- Capped Play Mode and development builds at 60 FPS and verified the prior Editor target returns on exit. Preserved mobile release settings.
- All 11 Unity Edit Mode cases passed. Play Mode passed 49,005 camera poses, 24 corner checks, simulated input including the zone shortcuts and survey inspection. A 640 × 480 batch Editor sample ran at about 60 FPS at each bookmark and full overview. Regeneration took about 3.3 seconds and reproduced all 317,169 placements by count. No mobile device was tested.
- Added a Unity .gitignore and verified that a new repository in the inner Unity directory would include 272 files totaling about 10.22 MiB. No changes were published.
