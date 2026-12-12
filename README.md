# RAINLINE // NIGHT DISPATCH

<p align="center">
  <img src="Media/rainline-chase.gif" alt="Animated Rainline night-run briefing: a rooftop runner races through the rain as the interceptor closes in" width="100%">
</p>

<p align="center">
  <strong>ONE CORE. SIX DISTRICTS. ONE INTERCEPTOR ON YOUR TRAIL.</strong><br>
  A single-player, first-person rooftop chase built with Unreal Engine 5.8.4.
</p>

<p align="center">
  <b>1.74 KM ROUTE</b> &nbsp; // &nbsp; <b>18 CHECKPOINTS</b> &nbsp; // &nbsp; <b>6 DISTRICTS</b> &nbsp; // &nbsp; <b>5 MIN TARGET</b>
</p>

> **DISPATCH:** Carry the relay core from Signal Yard to North Terminal. Your pursuer remembers the route you take. Move fast, choose your lines, and make the delivery.

## Enter the run

**Windows / Unreal Engine 5.8.4**

1. Install Unreal Engine 5.8.4 and Visual Studio 2022 with the **Game development with C++** workload, MSVC and a Windows SDK.
2. Extract the entire project ZIP into a new writable folder.
3. Double-click **Play_Rainline.bat** and allow the first shader compilation to finish.
4. Click the game window and press **E** to take the dispatch. Press **H** for controls or **P** to pause.

The launcher compiles the editor target, imports the included artwork and sound, creates the native level, then starts the game in its own window. The editable C++ project and source assets are included; your installed Unreal Editor generates the binary `.umap` and `.uasset` files on first launch. No Marketplace content, Python installation or manual input mapping is required.

## Your controls

| Input | Action |
| --- | --- |
| W A S D / mouse | Move / look |
| Hold left Shift while moving forward | Sprint and build speed |
| Space | Jump. Near a low barrier, press while moving forward to vault |
| Hold Space alongside a wall while airborne | Run on the wall. Release and tap Space again to kick away |
| Hold Space approaching a high ledge | Catch the lip. Tap Space again to pull up. Ctrl drops the hold |
| Hold left Ctrl or C | Slide at speed or crouch at walking speed. Release to stand when overhead clearance allows |
| Tap Ctrl or C just before landing | Absorb the impact with a moving roll |
| R / T | Return to the last checkpoint with an eight-second penalty / restart from dispatch |
| H / P | Show controls / pause. Q quits from the pause screen |

## Pick your line

From the dispatch roof, follow the amber markings left for the upper route. Sprint up the steps, move close to the painted wall on your left and hold Space as you jump toward the gap. A second tap kicks you away from the wall.

The mint markings on the right lead to the service deck. Vault the concrete barrier, accelerate again, and start your slide just before the mint stripe under the duct. Both routes rejoin at the next relay. You can switch routes at any shared roof.

## Pursuit systems

- **Movement:** Unreal's swept character capsule, acceleration, gravity, air control and floor collision. Traversal tests wall normals, top surfaces and available capsule space. A ledge hold can resolve into a climb or a drop.
- **Weather:** Rain changes braking and acceleration, darkens exposed surfaces and reduces wall contact time. Steel loses more grip than masonry. Canopy sections shelter part of the lower route. Fog, rain streaks, rain audio, a distant flash and thunder follow the weather cycle.
- **Animation:** An articulated first-person arm rig uses two-bone elbow placement, individual fingers and hand targets derived from the contacted surface. A separate procedural body rig animates the interceptor. The project includes no motion-capture recordings.
- **Pursuit:** The interceptor records your path through each fork, follows it over obstacles and can cut a nearby corner when a clearance sweep and supporting-floor check pass. Spatial footsteps and the distance display tell you how close it is.
- **City and sound:** A 4K window atlas, original surface and normal textures, Nanite-enabled rooftop machinery imports, Lumen settings, rooftop signage, six district landmarks, moving street lights representing traffic, and 16 original WAV files.
- **Mission loop:** A briefing, 18 relay checkpoints, recovery from falls or capture, six sector splits, a delivery screen and a locally saved personal best.

## More ways to play

Press **N** on the briefing or results screen to switch between **Night Dispatch** and **Grid Blackout**. Press **E** to start. Grid Blackout begins in a rain band and uses both sides of the existing rooftop district. Approach each labeled breaker within about two metres and press **E**. Restoring the third circuit ends the mission. Checkpoint recovery keeps restored circuits online. **T** restarts the mission and resets all breakers.

To author another mission after the first launch, open the project in Unreal Editor. In the Content Browser, duplicate `Relay/Maps/GridBlackout` and open the copy. Move, duplicate, or delete `RelayTerminal` actors in the World Outliner. Leave at least one breaker. Put actor origins on reachable roofs, leave space around the cabinets and give every breaker a distinct world X coordinate. The mission reads actors from west to east (increasing world X). Press **Play** to test the copy. Save the level and add it to **Project Settings > Packaging > List of maps to include** if packaging. The **N** shortcut selects the two bundled maps. To visit a custom map from the development game, open the console and enter e.g. `open /Game/Relay/Maps/MyBreakerRun` using the name of your saved map.

## Open in Unreal Editor

Open **Rainline.uproject** and accept the project-module build if prompted. The first editor session prepares the content automatically. Once the city appears, choose **Play** and press **E**. After preparation the level is available at **Content / Relay / Maps / NightDispatch**. The level contains the district actor, its lighting rig and a player start. The actor builds the city from the route definitions and batches repeated geometry. Its **Rebuild** button recreates the preview.

If UE is installed in a custom location that the Windows launcher cannot find, run the following from PowerShell in the project folder. Use the directory containing the Engine folder.

```powershell
.\Launch.ps1 -EngineRoot "D:\Epic Games\UE_5.8"
```

The launcher saves C++ compiler output in **Saved/Logs/RainlineBuild.txt**. Open this file if Unreal displays “Rainline could not be compiled.” Asset preparation errors appear in **Saved/Logs/Rainline.log**. The launcher retries incomplete content preparation on the next run. The map and materials are generated locally before the first standalone session.

## Verification

The course geometry was checked outside Unreal against the capsule dimensions and movement settings. Checks covered 34 lane-to-hub transitions, 18 upper gaps, 18 vault paths, 18 crouch clearances and six high ledges. The three machinery FBX files were independently reimported to verify their dimensions and material slots. The first-run editor script also issues 54 collision probes in your installed engine and reports the result in the Output Log.

Unreal Editor 5.8.4 and the Windows build toolchain were unavailable in the authoring environment. The complete UE build, shader compilation, frame rate and a timed human playthrough remain unverified.

## Project files

| Location | Contents |
| --- | --- |
| `Source/Rainline/RoutePlan.h` | Block dimensions, district offsets, heights and gap profiles |
| `Source/Rainline/RelayMovement.*` and `RelayRunner.*` | Traversal physics, character inputs, landing response and view |
| `Source/Rainline/RelayFigure.*` and `RelayPursuer.*` | First-person animation, interceptor body and pursuit decisions |
| `Source/Rainline/RelayDistrict.*`, `RelayGameMode.*` and `RelayHUD.*` | City construction, rain, game rules, audio and interface |
| `SourceArt` | Included FBX, PNG and WAV source files |
| `Content/Python` | First-run import and native level creation |
