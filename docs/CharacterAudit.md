# Character production and inspection

## What shipped before this pass

I inspected the resident generator, both exported levels of detail for each resident, the Unreal importer and materials, and the city actor and animation paths. I then rendered the actual exported geometry in Blender 5.3 before starting a new model. The measurements below come from the exchange files that feed Unreal. The counts include props hidden at rest. They are source triangle counts, independent of any later GPU vertex packing.

| Export | LOD 0 | Resting figure | LOD 1 | Resting figure | Unreal static mesh size in bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Worker0 | 2,392 | 2,136 | 1,068 | 812 | 99,936 |
| Worker1 | 2,320 | 2,076 | 1,156 | 912 | 102,911 |
| Worker2 | 2,348 | 2,092 | 1,068 | 812 | 91,611 |
| Worker3 | 2,404 | 2,160 | 1,240 | 996 | 97,318 |

- [workers.py](../Steppe/Tools/Sites/workers.py) generates original triangle meshes in Python. It calls [mesh.py](../Steppe/Tools/Sites/mesh.py) to assemble tapered beams, boxes, ring profiles and low-sided oval shells. There are no Blender primitive calls or Blender files in this original path. No editable human base, licensed base package, FBX, glTF or commander model was present in the project. The historical Blender nature-kit notes in [the design log](plan.md) concern scenery.
- A face shell with a few horizontal rings supports protruding eye and nose pieces, separate bar-shaped brows and a mouth. Hands are oval masses with no fingers. Arms, shoulders, torso, hips, boots and hair intersect. These are disconnected surfaces with open ends and no facial or joint loops designed to deform. No subdivision pass, sculpt, bone hierarchy, skin weights, face shapes or animation clips are involved.
- The deel has its own tapered profile, sash, piping and contrasting trim. The first three-quarter review exposed shoulder seams, a thick belt floating away from the waist, and a split mouth. Front and side views of Worker3 show the mouth bar crossing into the jaw and a bead-like nose. Back and wire views expose straight segmented hair, creased intersections and a largely conical skirt without cloth folds. LOD 1 removes the eyes and mouth entirely. Model complexity was already within the desired range for map characters.
- Each body has one shared material slot, **M_Worker**. [bake.py](../Steppe/Tools/Sites/bake.py) applies sampled ambient and sunlight occlusion to RGB pigments at triangle corners, stores one face normal per triangle, swaps horizontal axes and reverses index order. Each 36-byte vertex holds position, normal, color and a single UV pair carrying joint and side. No character-specific UV unwrap, atlas, painted face, normal or roughness maps exist. The grain texture is shared, 256 x 256 grayscale from 65,536 bytes in Grain.raw. [CityColor.hlsl](../Steppe/Tools/Materials/CityColor.hlsl) combines this grain with vertex colors, directional shading and glints in an unlit two-sided material. A separate WorkerShade mesh provides ground contact.
- [BuildSteppeCommandlet.cpp](../Steppe/Source/SteppeImport/BuildSteppeCommandlet.cpp) writes both static mesh LODs with full-precision UV0 and supplied normals. The second uses a screen-size threshold of 0.069. [SteppeCity.cpp](../Steppe/Source/Steppe/SteppeCity.cpp) spawns movable, non-colliding meshes. [SteppeWorkers.cpp](../Steppe/Source/Steppe/SteppeWorkers.cpp) drives individual Pose material parameters. [WorkerMotion.hlsl](../Steppe/Tools/Materials/WorkerMotion.hlsl) calculates gait, hem movement, leaning, two-link arms, tool swing and debris through vertex offsets. This low-cost setup cannot deform lips, eyelids or fingers for a commander portrait.
- Tiny extras in [activity.py](../Steppe/Tools/Sites/activity.py) are a separate population. One walking villager adds 304 triangles, or 328 with a bale. Villagers, wrestlers and sawyers are embedded in building meshes and use CityMotion channels. Their coarse geometry is part of the building budget. No standalone army or commander pawn pipeline was found.
- Existing city-tour captures show residents at gameplay scale. The previous worker bake had no automatic character turntable, close-up or topology review. The repository cannot establish whether an artist inspected earlier screenshots privately.

## Inspection evidence

The Blender MCP status and scene requests both failed on localhost port 9876. The bridge reported an outdated installed add-on and no connected Blender instance. I used a fresh background process of local Blender 5.3.0, without changing the user's add-on or active scene. No cloud services, generated assets or credits were used.

[check.py](../Steppe/Tools/Characters/check.py) rebaked all four workers in memory and matched each existing binary byte for byte. It checks finite positions, unit normals, identical motion tags across each triangle, side assignments for the paired joints, LOD ordering and the near triangle budget. [studio.py](../Steppe/Tools/Characters/studio.py) reads those same indexed buffers. It displays the original vertex pigments, normals and topology in a neutral standing pose. Only the work prop and its effects are omitted from the resting view. The Cycles studio lighting is for geometry and material inspection. It does not emulate Unreal's world-space grain or animation shader.

## Updated city residents

[Open the inspection studio in Blender 5.3](Characters/Studio.blend) to examine Resident3. The file includes the original triangle topology for each exported resting LOD, motion tags, vertex pigment, a gray floor, soft key, fill and rim lights, and five cameras. Select a camera and use Ctrl+Numpad 0 to make it active. F12 renders the material preview. The **Topology** material is available in the material picker. Toggle both viewport and render visibility together when switching LODs.

| Before | After |
| --- | --- |
| ![Worker0](Characters/Worker0-ThreeQuarter.jpg) | ![Resident0](Characters/Resident0-ThreeQuarter.jpg) |
| ![Worker1](Characters/Worker1-ThreeQuarter.jpg) | ![Resident1](Characters/Resident1-ThreeQuarter.jpg) |
| ![Worker2](Characters/Worker2-ThreeQuarter.jpg) | ![Resident2](Characters/Resident2-ThreeQuarter.jpg) |
| ![Worker3](Characters/Worker3-ThreeQuarter.jpg) | ![Resident3](Characters/Resident3-ThreeQuarter.jpg) |

The new [resident generator](../Steppe/Tools/Characters/resident.py) uses continuous profiles for the jaw, nose bridge, fitted coat, flared sleeves and turned-up boots. Facial contours are projected onto the actual cheek and brow triangles. A second inspection caught a gap between the lip and jaw in profile and a raised line of piping over the chest. Projecting the lip and piping onto the corresponding surfaces corrected these defects. The upper eyelid, iris, pupil, catchlight, brows and curved smile replace the original protruding features. The near LOD has separate fingers and thumbs. The far LOD keeps the facial expression with fewer surfaces and simplified hands.

A folded sash, asymmetric pleated hem, single and twin overlapping plaits, tied knots and distinct robe lengths give the figures different silhouettes. The two formerly bare-chested residents wear shorter blue and plum deels over trousers. Existing tool channels, contact frames, orientation, actor scale and all four original meshes are preserved. The city chooses the corresponding original asset if an updated package is absent. The delivery pool reuses the city meshes. These changes do not add material slots, texture maps or skeletal animation work.

| Export | LOD 0 | Resting figure | LOD 1 | Resting figure |
| --- | ---: | ---: | ---: | ---: |
| Resident0 | 3,530 | 3,274 | 1,814 | 1,558 |
| Resident1 | 3,626 | 3,382 | 1,910 | 1,666 |
| Resident2 | 3,790 | 3,534 | 1,896 | 1,640 |
| Resident3 | 3,942 | 3,698 | 1,894 | 1,650 |

| Camera | Original Worker3 | New Resident3 |
| --- | --- | --- |
| Front | ![Worker3 front](Characters/Worker3-Front.jpg) | ![Resident3 front](Characters/Resident3-Front.jpg) |
| Side | ![Worker3 profile](Characters/Worker3-Side.jpg) | ![Resident3 profile](Characters/Resident3-Side.jpg) |
| Back | ![Worker3 back](Characters/Worker3-Back.jpg) | ![Resident3 back](Characters/Resident3-Back.jpg) |
| Face | ![Worker3 face](Characters/Worker3-Face.jpg) | ![Resident3 face](Characters/Resident3-Face.jpg) |
| Wireframe | ![Worker3 topology](Characters/Worker3-Wire.jpg) | ![Resident3 topology](Characters/Resident3-Wire.jpg) |
| Distant LOD enlarged for inspection | ![Worker3 distant LOD](Characters/Worker3-Distance.jpg) | ![Resident3 distant LOD](Characters/Resident3-Distance.jpg) |

## Reproduce the review

From the repository root with Blender 5.3, uv and the existing UE 5.9 editor toolchain installed, run the following PowerShell commands. The first check makes missing original exchange files on a clean checkout and compares any existing files in memory. The resident bake only writes its own four intermediate files.

```powershell
uv run Steppe/Tools/Characters/check.py --originals
uv run Steppe/Tools/Characters/resident.py
uv run Steppe/Tools/Characters/check.py

$blender = "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe"
foreach ($set in 'Worker','Resident') {
    foreach ($index in 0..3) {
        & $blender --background --factory-startup --python-exit-code 1 --python Steppe/Tools/Characters/studio.py -- "$set$index"
        if ($LASTEXITCODE) { throw "Inspection failed for $set$index" }
    }
}
```

Each subject gets a Studio.blend and seven 768 x 768 PNGs under Steppe/Saved/CharacterStudio/Residents. Use **--views Front Face** for a partial pass or **--review** to render compact JPEGs for this report. The complete pass produced 56 PNGs for the eight subjects. I reopened the included studio and verified both triangle counts, the active camera and the wireframe material. The final data check matched all eight binary exports, including both LODs, byte for byte.

The independent commandlet rebuilds only SM_Resident0 through SM_Resident3. The local UE 5.9 run built and saved all four packages. Steppe/Saved/Logs/ImportResident.log reported zero errors and zero warnings. Set UE_ROOT to the local engine installation first if it is not already set.

```powershell
.\Steppe\Tools\Steppe.ps1 Build
$project = (Resolve-Path Steppe/Steppe.uproject).Path
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" $project -run=BuildSteppe -ResidentOnly -nullrhi -unattended -nop4 -nosplash
```

## Commander intake

Alungoo remains a future showcase character. Her mature face, expressive eyes, long black braids, ceremonial turquoise deel, ivory cloth, gold details and relaxed posture need their own art and deformation pass. The resident models have rigid expression geometry and an inexpensive walking shader. Enlarging one for a portrait would reveal faceted features, overlapping joints and rigid fingers. They also have no tactile fabric maps or hair simulation. The small building extras retain their original geometry. The city renderer still uses vertex color and shared grain instead of a painted atlas.

The separate **--commander** path imports a source model into an isolated Blender review scene. It attaches the source hierarchy to a review parent, preserves local transforms, records the supplied provenance and writes candidate.json under Steppe/Saved/CharacterStudio/Commanders alongside its own scene and six renders. The report includes triangle and material counts, meshes without UVs, armatures, bones, texture dimensions and actions. A UV layer alone does not prove a valid unwrap. Inspect seams, density and overlaps before approval. The importer does not register a gameplay commander or write any project assets.

```powershell
& $blender --background --factory-startup --python-exit-code 1 --python Steppe/Tools/Characters/studio.py -- --commander $sourceModel --provenance $sourceAndLicense --facing=-Y --face-height 1.78
```

- **Import test** — I exported an in-project resident as GLB, glTF, FBX and OBJ and inspected the imported results. All four reported 3,698 triangles, one material and no rig. GLB and glTF retained the colors. FBX retained the Pigment layer but lost the shader connection. I added and tested **--pigment Pigment** to reconnect that layer for review. The test OBJ discarded the layer, leaving the mesh white. Prefer GLB for this workflow. These tests verify local static geometry import. A live MCP transfer, an external AI model, skeletal animation and a commercial base mesh were outside this test.
- **Candidate review** — A professional base or AI-generated model can enter this workflow when its source and permissions are documented. Record author, source, version, allowed game distribution and modification terms, and attribution obligations. Confirm the license covers the intended use before adopting it. Keep the original separate from the working copy.
- **Showcase review** — Target 15,000–40,000 triangles and 2,048 px maps where detail warrants them. Review deformation loops around eyes, mouth, shoulders, elbows and fingers. Check brows, blink, smile, cloth folds and braid clearance in motion. Test a weighted rig, idle breathing, hand poses and facial controls before preparing a dedicated Unreal skeletal asset. This stage remains future work.
