# Watchtowers and construction activity

## Four permanent lookouts

Four copies of the two-LOD lookout sit on timber decks above the diagonal corner walls from city level 1. Their offsets use the lawn dimensions and the wall geometry in [ordo.py](../Steppe/Tools/Sites/ordo.py). The flagstone walk passes inside the decks. The shared tower level and upgrade job are stored at a permanent ID outside the playable lawn. Older saves migrate their previous tower level and any active upgrade to this ID, freeing the old placement.

[SteppeWatchtower.cpp](../Steppe/Source/Steppe/SteppeWatchtower.cpp) gives the components absolute world transforms. A ray through any lookout, including the deck, selects the same shared upgrade state. Each lookout uses the same current-level height and material and shares work stages. Upgrade carriers deliver along the perimeter walk. The settlement has a fixed boundary today. If the wall expands, keep its margin and diagonal trim in sync with `TowerCentre`.

## From payment to delivery

1. A successful order keeps the five paid quantities and original duration with the job. This keeps discounts stable after a boost expires. Older saves without a receipt use the new target level's configured cost for visuals. Nothing is charged on load.
2. [SteppeDeliveries.cpp](../Steppe/Source/Steppe/SteppeDeliveries.cpp) applies the thresholds in `deliveryWorkers` in [Steppe.json](../Steppe.json). Free jobs have zero deliveries. The 50-person moving population budget includes roaming residents and site crews. The fixed carpenter is geometry in each scaffold. Carriers are assigned one per site before extra hands are added.
3. A reverse shortest-path search starts on accessible ground around each site. It prefers the flagstone perimeter and forbids diagonal shortcuts through occupied corners. A completed, idle producer takes priority over the warehouse, HQ and gate depots. A disconnected courtyard can use its nearest reachable local cache. A completely enclosed site keeps its scaffold crew and timer.
4. Each dispatch credits each resource by its paid quantity. The resource with the largest credit is sent and loses the total order value in credits. This distributes cargo proportionally over successive trips even with one carrier. High-cost orders include a cart on every sixth assignment starting with the fourth worker. Return trips retrace the route empty in the opposite lane. Departures are staggered and carriers yield behind slower traffic.
5. The worker pool grows with peak demand. The two-LOD resident bodies use the shared walk shader and reusable cargo geometry. Distant carriers update at 20 Hz and offscreen carriers at 4 Hz. The city lawn and its perimeter walk occupy the same flat ground plane. Rebuilds after placement, movement, completion or load derive all routes from active orders. No worker positions enter a save.

[SteppeWorksite.cpp](../Steppe/Source/Steppe/SteppeWorksite.cpp) builds the shared material stacks, carts, frame, foundation, animated scaffold and completion effects. New construction shows foundations, timber framing, muted architecture and finishing color in successive quarters. Existing buildings retain their appearance during upgrades. Speedups change the observed stage on the next city tick. Completed upgrades emit rising gold sparks, an expanding ground-level wave and a brief level plaque. Headquarters upgrades add a second wave and a longer chime.

## Developer checks

The following console commands are available in standalone editor and development builds. Use the F8 test profile for simulations. Select a plot or leave the selection empty for HQ.

| Command | Effect |
| --- | --- |
| `Steppe.City low` | Preview a starter delivery, using level 2 for the free-start HQ |
| `Steppe.City high` | Preview deliveries for a level 21 order |
| `Steppe.City cleanup` | Clear the simulation and resume any real orders |
| `Steppe.City workers` | Toggle deliveries while preserving order timers |
| `Steppe.City paths` | Toggle route overlays |
| `Steppe.City cargo` | Toggle cargo labels |
| `Steppe.City input` | Show input state and resident and delivery counts |

The city tour exercises real concurrent orders, fallback sources, reload and speedup cleanup. [WorkerChecks](../Steppe/Source/Steppe/SteppeWorkerChecks.cpp) exercises simulated demand on a fully developed, isolated city. It checks all threshold boundaries, weighted rotation, walkable segments, producer origins, carts, returns, pool reuse and unchanged wallet and revision.
