# Menu and overlay v3.4

## Protected-mode feature repair (December 3, 2026)

The repaired build is under `build-protected\Release`. Both launch configurations use the prebuilt antialiased regular and semibold font atlas and polling input path.

Option **[1]** (`--protected`) now initializes Aim, Movement, and Tools exclusively through heap-allocated IL2CPP class vtable/data slots (`PatchClassVirtualSlot`, zero `.text` writes, threadless):
- **Main-thread loop:** `Game.BuiltInUpdater.Update` drives `noclip::OnMainThreadTick`, `aimbot::OnMainThreadTick`, `weapon::OnMainThreadTick`, and `tools::OnMainThreadTick` synchronously on Unity's main thread (with a per-thread VEH fault guard and a Present render-thread fallback until the main-thread hook fires).
- **Aim:** `LookInputUpdater.Update` (camera tracking), `BattleInputUpdater.Update` -> `BattleInputDataModel` (shot-only redirection), recoil/spread updaters (`SpriteRecoilModelUpdater`, `OpticsShootRecoilAnimationUpdater`, `PlayerCameraShotAnimationUpdater`, `PlayerFakeSpreadModelUpdater`, `WeaponSpreadArgsSystem`, `WeaponSpreadSystem`), target bone poses, and wall-obstruction checks all run in protected mode without inline hooks.
- **Movement:** all 6 `IBroadPhaseCallback.HandleContact` implementations, `SimulatePreviousTicksUpdater`, `BattleCharacterPhysicsPredictionPositionUpdater`, `UpdateCharactersRuntimeModelsUpdater`, flight/noclip, anchors, and safe-door toggle run on the main thread in protected mode.
- **Tools:** `RevealContainerModel.ContainsKey` and `get_RevealingCount` vtable hooks plus main-thread `RevealContainerModel.Clear()` provide instant container reveal in protected mode.

Isolated regression coverage (26/26 CTest tests) verifies both direct/native and protected data-vtable paths, including shifted Metadata v39 `Il2CppClass` layouts; live-match behavior should still be verified in-game.

The native renderer test is `renderer_lifecycle`; it covers both input backends through real window messages and deterministic polling snapshots, and writes visual previews under `build\ui-preview`. The font generator is `scripts\bake_ui_font_atlas.py`; regeneration requires Python and Pillow, while the compiled renderer has no new font dependency.

## Historical startup notes (v3.4.3)

The startup behavior and validation below describe the older v3.4.3 build and do not describe the current option **[1]** implementation.

Use `bin\RobRunLoader.exe --launch-and-attach --no-pause` or interactive option **[3]** to request Steam startup, wait for `ROB RUN.exe` and `GameAssembly.dll`, and then load the adjacent `RobRunInternal.dll`. The loader validates the DLL before launching Steam and stops if process access is denied or runtime readiness times out.

For an already running process, choose option **[2]** or run `bin\RobRunLoader.exe --wait --no-pause`. An explicit `--pid <pid>` attaches directly to that process; the DLL worker handles runtime initialization. Use `--dll <path>` to select another x64 DLL. Paths containing spaces or Unicode characters are accepted. Repeating an attachment to the same full DLL path does not add another module reference.

`bin\RobRunLoader.exe --launch --no-pause`, its `--steam` alias, interactive option **[1]**, and `bin\Launch-ROB-RUN.cmd` retain normal Steam startup without loading a DLL. Option **[4]** exits. Choose only one action per command. `--exe` changes the displayed game path; Steam remains responsible for starting the installed game.

A successful attachment confirms that Windows mapped the requested DLL. Runtime startup and feature readiness are reported separately in `RobRunInternal.log`.

The runtime build excludes the former protection-interception module, including its initialization and per-frame callbacks. The System page displays that exclusion. Normal Steam authentication and reporting remain under the game's control.

The latest earlier injected run (v3.4.2, December 1, 2026 at 18:47 local) still raised `MethodAccessException` in `CompositeUpdaterExtension.Update`, followed by Steam ticket timeouts. The exact offending hook has not been established. Runtime field-binding and interface-slot tests use isolated fixtures; they do not verify the overlay in a live match. Explicit attachment modes report access failures without changing process protection.

Earlier validation on December 1, 2026: all 20 then-existing regression tests passed. The deployed launcher completed normal Steam startup at 19:00:08 local time; the current run contained neither `MethodAccessException` nor a Steam ticket timeout. This run did not load the DLL. The v3.4.3 runtime and ESP inside the game remain unverified.

Loader integration validation on December 1, 2026: all 21 CTest tests passed, including loading an isolated copy of the actual runtime DLL into a local test host. The loader tests also cover default sibling DLL lookup, renamed DLL overrides, repeated attachment, invalid files and PIDs, and conflicting actions. No live game was used for these checks.

## Navigation

- **Aim:** camera tracking, activation binding, target bone, distance/obstacle filters, response settings, and separate weapon controls.
- **ESP:** skeletons, boxes, health, role/distance labels, teammate filtering, equipped weapon names and icons.
- **Movement:** existing movement settings and saved anchors.
- **Tools:** instant container reveal, 360 model spin, and session diagnostics.
- **Models:** local character model tabs: Own character, Garamaraman, and Tung Tung Tung Sahur.
- **Appearance:** Midnight, Graphite, or Light surfaces; five accent presets or custom HSV; opacity, scale, corners, role colors, and detailed overlay rendering controls.
- **Profiles:** Default plus three independent configuration slots.
- **System:** shortcut bindings and runtime status.

Drag the header to move the panel. The panel scales to fit the viewport. Use Tab / Shift+Tab to move focus, Enter / Space to activate controls, and Left / Right to adjust sliders and choices. Click a binding to capture the next key; Escape cancels. Activation bindings support mouse buttons. Menu and unload bindings use the keyboard.

The v3.2 menu uses grouped section panels, segmented tabs, regular-weight settings text, and stronger heading/value emphasis. Hover and keyboard-focus states identify the active control. Sliders show a numeric value and a larger handle; choices have explicit previous/next arrow buttons. Clicking the label or the current value between those arrows focuses the choice without changing the selected value.

Each main page remembers its last selected tab during the current session. Switching between Aim, Appearance, and System returns to the tab last used on that page.

The configured menu key defaults to Insert. F4 always opens or closes the panel as a recovery shortcut. Close the panel to use activation-dependent features.

The optional compact status HUD appears while the menu is closed. Opening the menu hides that HUD so it cannot overlap the panel on smaller viewports.

## Container reveal

Open **Tools > Instant container reveal** to reveal available item details as soon as a container opens. Changes apply on the next inventory opening; reopen an already open container to apply a change. The setting starts disabled. Save the active profile to persist it; its INI entry is `instantLootReveal` under `[tools]`.

The Tools runtime panel reports whether the reveal hook is connected, callback and instant-reveal request counts, and unavailable or invalid data encountered during the current session. The status banner shows the current feature state. Item data must arrive from the server before it can be displayed.

## Character models

The **Models** page swaps the local character's visual model with one of two baked meme models. The tabs themselves are the selector: **Own character**, **Garamaraman** (`garamararam-3d-model-free.zip`, `source/Garamraman.fbx`, the Garam figure) and **Tung Tung Tung Sahur** (`tung-tung-tung-sahur.zip`, `source/tung tung tung sahur.fbx`). Selecting a model tab applies it on the next Unity main-thread tick; selecting **Own character** clears `forceRenderingOff` from the character's renderers and hides the replacement parts. The selection is stored as `characterModel` (`0`, `1`, `2`) under `[appearance]` and saves with the active profile.

How it works: `src/character_models.cpp` resolves the IL2CPP Unity APIs at runtime, builds one `Mesh` + `Texture2D` + `Material` + `MeshRenderer` object per baked part from `src/character_models_data.inl` (1024 px JPEG textures decoded with `stb_image` and uploaded as raw RGBA32 with mipmaps off), hides the original `CharacterCustomizationView.GetRenderers()` renderers with `Renderer.forceRenderingOff`, and drives the replacement parts from the character root transform's position and rotation every frame on the main thread. The root comes from `CharacterMovementView._transform`, foot bones anchor the mesh when that transform sits at capsule centre, and the shoulder yaw is only a fallback when the root rotation cannot be read. Garam's companion figure (Ramar) is excluded so the tab renders one character instead of two giant heads side by side. Sahur's source texture (`shaded.png`) ships as flat mosaic blocks; the baker pre-blurs it (radius 6 in source pixels), collapses it through a 192 px rebuild plus unsharp pass before JPEG encoding, and the runtime explicitly pins the Texture2D to Bilinear/Repeat so the close-up no longer shows glitched-looking blocks. Models are normalized to metres with feet at the local origin and face +Z. The swap is client-side only; the server and other players keep the normal character. Nothing is written to game files or game code; the parts are created with `DontDestroyOnLoad` so map and lobby transitions do not destroy them, and shutdown restores the original renderers before destroying the parts.

**Tools > 360 spin** continuously rotates the active replacement model around the vertical axis at **360 spin speed** (0.1–5.0 revolutions per second, default 1.0). The toggle is stored as `characterModelSpin` and the speed as `characterModelSpinSpeed` under `[tools]`; the toggle defaults off and neither option affects the original character model.

## Weapon FOV override

**Aim > Weapon controls > Override field of view** pins the requested FOV (60–120°) by building a custom `Camera.projectionMatrix` from the desired vertical FOV every main-thread tick (and resetting it on disable, camera swap, and shutdown). Setting `Camera.fieldOfView` alone was overwritten by CinemachineBrain's LateUpdate before the frame rendered; the custom projection matrix survives that rewrite, so the game view zooms and the ESP/aim projection (which reads the same `Camera.projectionMatrix`) stays aligned instead of drifting. Both `projectionMatrix` and `nonJitteredProjectionMatrix` are pinned.

The baked data is generated from the two FBX sources with `python scripts\bake_character_models.py` (needs Python, numpy, Pillow). It writes `src/character_models_data.inl` and software previews under `build/models-preview`. The FBX and texture sources live in `assets/models_src/`. Live-game rendering of these models has not been verified in this workspace; the renderer tests cover the tab wiring, previews and configuration round-trip only.

## Target distance and obstacles

**Aim > Camera tracking > Maximum target distance** limits camera acquisition independently of the ESP distance. Its default is 100 m and its range is 10–500 m. Pending camera corrections recheck the current distance before applying, including after a setting change or player movement. Silent aim retains its separate distance setting.

Both camera tracking and silent aim have independent **Ignore targets behind walls** switches, enabled by default. Their checks use the game's shooting collision query. Solid walls and intact glass remain blocking; broken colliders are excluded by the game's current break state. Foliage that does not obstruct shots does not block acquisition. A solid wall beyond foliage still blocks. The selected bone is checked during acquisition and again before rotation or shot redirection.

The check uses a private, rooted raycast model so it does not overwrite the game's shared query results. Missing metadata, invalid scene/body state, or failed queries block acquisition when the filter is enabled. The Aim banner reports collision-query state. **System > Runtime** shows query readiness and count. Native dispatch, layout, response handling, and consumer gates have isolated regression coverage; these do not establish live-map glass or foliage behavior.

## Noclip safety

Noclip validates the current local physics body, scene membership, enabled state, and vehicle state before changing movement or suppressing local contacts. Invalid or detached bodies disable noclip with a diagnostic in the runtime log. Exit a vehicle before enabling noclip; it disables while the player is inside one. Re-enable it after a transition once the local physics state is available.

The native null body value is -1; body index zero is valid. Failed native movement leaves character transform writes untouched, and idle flight no longer repeatedly warps the body. Global prediction bookkeeping continues normally; correction suppression is scoped to the local character. These safeguards address invalid movement paths, but isolated tests do not confirm resolution of a particular live crash without its crash trace.

## Silent targeting

Silent aim is implemented under **Aim > Silent aim**. It has its own enable switch, target bone, ally/death/obstacle filters, distance limit, and optional screen-radius restriction. The shot-consumer connection and redirected-shot count are available under **System > Runtime**.

Its isolated regression tests exercise shot-input capture and restoration. Those tests do not establish live-match behavior or server hit acceptance.

## Saved profiles

Profiles are editable INI files under `%LOCALAPPDATA%\RobRunInternal\profiles`.

Save **Default** to load that configuration automatically at the next startup. The other slots load only when selected. Changes apply live, but must be saved to persist. Reset restores configurable defaults without overwriting a saved profile. Failed or malformed profile loads leave current settings intact.

## Equipped weapons

ESP can display the currently equipped weapon in one compact row beneath the character box: the real family icon, family name, and a separate **MK I**, **MK II**, or **MK III** marker. The family label omits the tier so it does not repeat the badge. Name, icon, and tier are separate controls.

Variant availability is proven by exact prefab paths in the installed bundles: 13 families have Mk1/Mk2/Mk3; DP-9, LBR44, and Vulture50 have Mk1/Mk2; LMG has Mk2 only. These are 46 verified variants across 17 families. Supported tiers share the actual default family icon. The numbered `_s_N` skin sprites have no verified Mk binding and are not presented as tier art. Unknown live IDs retain their raw label without a guessed icon or tier; empty hands remain hidden.

Metadata is refreshed on the main thread at a bounded 150 ms interval, then copied into the render snapshot. Textures are cached on the render device; bundles are not opened during rendering.

See `assets/README.md` and `assets/weapon_icons.json` for provenance and regeneration. Commercial and redistribution rights to the game artwork have not been verified.

## Overlay rendering

The v3.1 overlay uses thin neutral boxes and skeletons with optional dark outlines. Role colors appear as small box/label accents and subdued snaplines. The health bar uses a continuous red-to-green color progression with the current health ratio. Optional numeric health joins the role/distance label above the box; weapon information stays in the compact row below it.

Open **ESP > Customize overlay** or **Appearance > Rendering** for the rendering controls. **Appearance > ESP styling** contains role hues, skeleton line weight, label scale, and the render preview.

| Control | Profile setting | Behavior |
| --- | --- | --- |
| Outline geometry | `espOutline` | Adds dark geometry edges and text shadows. |
| Avoid overlapping labels | `espDeclutter` | Gives nearer characters first choice of text space; crowded weapon rows fall back to nearby compact icons. |
| Show health numbers | `espHealthNumbers` | Adds numeric HP when health is available and the target has enough screen space. |
| Show weapon variant | `espWeaponTier` | Shows a tier marker only for verified Mk variants. |
| Box line weight | `espBoxThickness` | Sets box strokes from 0.5 to 3 pixels. |
| Weapon icon scale | `espWeaponScale` | Scales the equipment image from 0.5x to 1.5x. |
| Skeleton opacity | `espSkeletonOpacity` | Sets skeleton opacity from 0.1 to 1. |
| Label background opacity | `espLabelOpacity` | Adjusts the translucent label backdrop from 0 to its full configured strength. |

Projected geometry is clipped to the viewport and label rectangles are clamped inside it. Text is shortened when necessary. Enabled, recognized weapon icons remain visible regardless of the character's projected height. When equipment text would collide, its row becomes a compact icon and searches a fixed set of nearby positions; a short leader connects displaced icons to their character. If all nearby positions are occupied, the icon stays at its character anchor. Unknown weapon IDs and empty hands do not receive invented weapon images.

With decluttering enabled, small targets progressively lose secondary detail: skeletons below 18 pixels in height, top labels below 26, head dots below 36, role names below 45, equipment text below 48, and health numbers below 55. Text is also slightly smaller below 65 pixels. Disabling decluttering keeps those details enabled and allows overlapping labels, while viewport clipping still applies.

The menu preview and generated render images use synthetic character snapshots through the same drawing module as the live overlay. They demonstrate styling and layout, not live-game capture or weapon-data validation.

The ESP death filter is independent of aim settings. Styling changes do not add smoothing to camera-aligned snapshots or change projected bone coordinates.

## Build and validation

Run `build.bat` from a Windows x64 environment with Visual Studio 2022 C++ tools and CMake installed. It updates the DLL and loader under `bin`.

To build the isolated tests, configure with `-DRR_BUILD_TESTS=ON`, build Release, then run `ctest --test-dir build --output-on-failure`. The renderer test creates native UI previews under `build/ui-preview` without starting the game. These instructions do not report a build or test result. Synthetic previews and isolated tests do not confirm live equipped-weapon data on every game build.
