# Project Focus

## What this repository is

**HaloCEWXR** is a fork of the [HaloCEVR](https://github.com/LivingFray/HaloCEVR) PC VR mod for
*Halo: Combat Evolved* (2003, 32-bit Windows / DirectX 9). It exists for one reason: to re-target the
parent mod from **SteamVR / OpenVR on a desktop PC** to the **WinlatorXR XrAPI** — a 6DOF tracking
bridge used by [WinlatorXR](https://github.com/lvonasek/WinlatorXR) to run Windows x86 PC games
inside Android VR containers (Quest, Pico, Play for Dream, etc.) on standalone headsets.

The mod is still, at its core, the same technique as the parent: a **proxy `d3d9.dll`** that Halo
loads instead of the real DirectX 9 runtime. It intercepts `Direct3DCreate9`/`Direct3DCreate9Ex`,
proxies to the real system DLL, wraps the returned devices, and uses **MinHook** to detour the game's
own x86 functions (camera, weapon view-model, UI drawing, mouse/keyboard input) so it can substitute
VR poses and controller input for the flat-screen ones.

The difference is everything behind `IVR`. Where the parent project talks to a local OpenVR
compositor over `openvr_api.dll`, this fork implements `IVR` with **`WinXrApi`**, which receives
6DOF poses and button state over a **loopback UDP socket** broadcast by the WinlatorXR runtime
inside the container, and sends haptics/FOV back the same way.

> **This is a descendant, not a contribution.** The README is explicit: it makes breaking API
> changes relative to `HaloCEVR`, issues and feature requests for this port must **not** be filed
> against LivingFray's project.

## Relationship to the parent project

* Remote `upstream` → `https://github.com/LivingFray/HaloCEVR.git`
* Remote `origin` → `https://github.com/WinlatorXR/HaloCEWXR.git`
* `git merge-base upstream/master master` → `0b415fc9` (the fork point)
* **~125 fork commits** on top of upstream, first fork commit `5469353` "First Commit" (2025-08-21),
  most recent `bf9992c` "Left handed mode improved" (2026-03-19)
* `git diff --stat upstream/master master` → **89 files changed, ~9.4k insertions, ~26.7k deletions**
  (the large deletion count is mostly a vendored copy of `ThirdParty/nlohmann/json.hpp` (~25k lines)
  that upstream carries and this fork no longer needs, plus the removal of OpenVR haptics config)
* Internal project/solution names are **not** renamed — the assembly, `.sln`, `.vcxproj`, macros and
  log prefixes are all still `HaloCEVR`. The fork identity lives in the remote, the README, and the
  `WinXrApi*` / `HWXR_*` file names.

### What was kept from the parent

Everything structural: `Game`, `InGameRenderer`, `WeaponHandler`, `InputHandler`, the `UI/*` overlay
system, `Hooking/` (MinHook detours + `SigScanner`), `DirectXWrappers`, `Config/Config.h`,
`Maths/`, `Helpers/`, `Profiler`, and the `IVR` interface itself. The fork adds new *implementations*
of `IVR` and *patches* the shared engine-facing code where WinlatorXR's constraints demand it.

### What was replaced or removed

| Upstream artifact | Fork status |
| --- | --- |
| `VR/OpenVR.{cpp,h}` | **Removed from the build** (`HaloCEVR.vcxproj` no longer compiles it); file retained on disk as a reference |
| `VR/VREmulator.{cpp,h}` | Removed from build; the `Emulated-VR` solution configuration still exists but its `vr = new VREmulator()` line is commented out (`Game.cpp:47`) |
| `VR/WinXrApi.{cpp,h}` | **New** — the active `IVR` implementation (`Game.cpp:49`) |
| `VR/WinXrApiUDP.{cpp,h}` | **New** — Winsock2 listener/dispatcher |
| `VR/UDP_NoThread/WinXrApiUDP.*` | **New** — alternative single-threaded receive variant, not in the build |
| `WeaponHapticsConfig.{cpp,h}` | **Deleted** — per-weapon haptics reimplemented as plain `config.txt` float properties; `IVR::SendHapticVibration` re-documented in `IVR.h:66` |
| `Extras/Bindings/actions.json`, `haptics.json`, `manifest.py`, `HaloCEVR/knuckles_right.json` | **Deleted** — no SteamVR action manifest is needed |
| `ThirdParty/nlohmann/json.hpp` (~25k lines) | **Deleted** — was only for the haptics JSON |
| `Extras/Bindings/*.json` (knuckles/touch left+right) | Kept but gutted (11 lines each) |
| `openvr_api.dll` shipping (`makerelease.bat`) | Commented out |
| `SendInput()` synthetic Escape key (upstream `InputHandler.cpp`) | **Commented out** — no OS-level key injection; the WinlatorXR menu owns that input |
| Desktop mirror window / shared-texture compositor path | **Disabled** — the container's own surface is the display; `DrawEye`/`PostDrawFrame`/`CreateSharedTarget`'s `eyeSurface_VR` mirroring is commented out |
| Upstream 3DOF-aiming mode (`bUse3DOFAiming`, `c_3DOFWeaponOffset`, `c_3DOFWeaponSmoothingAmount`) | **Deleted** — irrelevant to a headset-only target |
| `Game::Shutdown()` body | **Unreachable** — `return;` on the first line with the comment "Don't allow shutdown for WinlatorXR" (`Game.cpp:70-71`) |
| `settingsMenu->CreateMenus()` in `OnInitDirectX` | **Commented out** with `//!!! WinlatorXR specific code change !!!` (`Game.cpp:180-181`) — the in-game settings menu is not built; the external ConfTool is used instead |

## The WinlatorXR XrAPI integration (the core of this fork)

### 1. Activation handshake — marker files on a filesystem path

On `WinXrApi::Init()` (`WinXrApi.cpp:170-294`) the mod probes for the container's shared drive and
tells WinlatorXR "I am a VR game" by writing plain files:

* `Z:/tmp/xr/vr` — created if `Z:/` exists. Contains the text `VR`.
* `Z:/tmp/xr/version` — API version, currently `0.2` (`0.3` when Non-VR mode is on).
* Fallback when `Z:` is absent (desktop testing): `D:/xrtemp/vr` and `D:/xrtemp/version`.
* `Z:/tmp/xr/system` — read back if present; two lines give HMD make and model, which selects
  controller-orientation quirks (see below).
* `WinXrApi::Shutdown()` deletes the `vr` marker file.

This is why the README says that if the game never gets past the loading HALO screen, it is not
receiving UDP data — the marker tells the runtime to start streaming.

### 2. Tracking data in — UDP port 7872

`VR/WinXrApiUDP.{h,cpp}` is a small Winsock2 layer. A detached `std::thread` binds `INADDR_ANY:7872`
and `recvfrom()`s into a 1 KB buffer, parsing the payload with an `std::istringstream` imbued with
the `C` locale (mandatory: the container sends `.` decimals).

The wire format is **ASCII, space-separated** — deliberately human-readable and easy to reproduce from
another tool or a second device:

```
client0
  L quat QX QY QZ QW      floats[0..3]
  L stick TSX TSY         floats[4..5]
  L pos x y z             floats[6..8]
  R quat QX QY QZ QW      floats[9..12]
  R stick TSX TSY         floats[13..14]
  R pos x y z             floats[15..17]
  HMD quat QX QY QZ QW    floats[18..21]
  HMD pos x y z           floats[22..24]
  IPD                     floats[25]
  FOV_H                   floats[26]
  FOV_V                   floats[27]
  <OpenXR Frame ID int>   -> Game::instance.OpenXRFrameID
  <21 x 'T'/'F'>          -> buttonBools[0..20]
  <HMD name string>       -> parsed but deliberately ignored (WinXrApi.cpp:558)
```

**28 floats exactly.** The comment block documenting the layout lives at `WinXrApi.cpp:594-604`, and
a real captured packet is quoted at `WinXrApi.cpp:538`.

Button string order (`WinXrApi.cpp:602-604`): `L_GRIP, L_MENU, L_THUMBSTICK_PRESS, L_THUMBSTICK_LEFT,
L_THUMBSTICK_RIGHT, L_THUMBSTICK_UP, L_THUMBSTICK_DOWN, L_TRIGGER, L_X, L_Y, R_A, R_B, R_GRIP,
R_THUMBSTICK_PRESS, R_THUMBSTICK_LEFT, R_THUMBSTICK_RIGHT, R_THUMBSTICK_UP, R_THUMBSTICK_DOWN,
R_TRIGGER`, plus the v0.3 extras `IS_IMMERSIVE` and `IS_SBS` at indices 19 and 20. Only index 19 is
actually consumed (Non-VR mode, `WinXrApi.cpp:588`); SBS is parsed and dropped because the mirror
window it was designed for does not exist here.

The parsed data lands in the `WinXrApi` public fields (`HMDPos`, `HMDQuat`, `LHandPos`,
`RHandQuat`, `LThumbstick`, `LTrigger`, `LGrip`, `LClick`, `R_A`, `R_B`, …) which stand in for the
`vr::` structs the parent read out of OpenVR.

`GetRetData()` hands the last packet to the render thread and blocks on a
`std::condition_variable` until a packet has actually arrived — this is what makes the game stall on
the loading screen rather than spin with stale poses.

### 3. Frame pacing via the red pixel

Because WinlatorXR's compositor runs at its own rate and there is no OpenXR runtime in the process,
there is no `WaitGetPoses`/`Submit` to synchronise against. The fork invents its own:

* The receiver thread compares the incoming frame ID against the one the game last rendered
  (`WinXrApiUDP.cpp:88-94`). A repeat sets `Game::instance.OpenXRFrameWait = 1` and the packet is
  dropped.
* `InputHandler::UpdateInputs()` and `InputHandler::UpdateMouseInfo()` early-return while
  `OpenXRFrameWait == 1` (`InputHandler.cpp:71`, `InputHandler.cpp:307`), freezing input until fresh
  tracking arrives.
* `InGameRenderer::DrawRenderTarget()` draws a **10x10 px quad in the top-left corner of the last
  pass**, coloured `D3DCOLOR_ARGB(255, OpenXRFrameID, 0, RenderEyeValue)`
  (`InGameRenderer.cpp:487-541`). WinlatorXR's `renderer.c` scrapes that pixel to know which eye and
  which frame the game just presented. It is drawn inside a `BeginStateBlock`/`EndStateBlock` capture
  so the game's D3D state is restored afterwards.

The `RenderEyeValue` blue channel (0 / 255) is the **AER** signal — which of the two eye passes is
currently being drawn.

### 4. Haptics and FOV out — UDP port 7278

`WinXrApi::SendHapticVibration()` (`WinXrApi.cpp:486-517`) sends a 6-field ASCII packet to
`127.0.0.1:7278`:

```
<leftVibration> <rightVibration> <mode> <aerFlag> <targetFovW> <targetFovH>
```

`mode` is `1` for VR or `2` for Non-VR; `aerFlag` is `2` when AER is on. It is emitted on every
`SendHapticVibration` call and once at `Init()`. Per-weapon amplitudes come from new
`config.txt` float properties (`PlasmaPistolHapticStrength` … `FuelRodHapticStrength`,
`Game.cpp:1203-1213`), resolved in `WeaponHandler::HandleWeaponHaptics()`
(`WeaponHandler.cpp:922-970`). This replaces the parent's OpenVR `vr::VRAction`/haptics JSON path.

**FOV is negotiated, not assumed.** The container reports its FOV_H / FOV_V; the mod applies a
six-variable affine transform loaded from `VR/fov.txt` and echoes the *result* back:

```
FOVH = fovVarA * floats[26] + fovVarB
FOVH = fovVarC * floats[27] + fovVarD      (typo in comment; the FOVV line is this one)
```

`fovVarA..fovVarD` are read line-by-line from `VR/fov.txt` with `104.5`/`104.5` defaults for
`fovVarE/F` (`WinXrApi.cpp:121-165`, defaults at `WinXrApi.h:227-232`). This is how one build works
across Quest 3, Quest 3S, Pico 4 Ultra and desktop windows.

### 5. The `IVR` interface, reimplemented

`VR/IVR.h` is upstream's interface, kept intact (only a comment on `SendHapticVibration` changed).
`WinXrApi : public IVR` implements it entirely from the UDP-fed fields. Notable deviations from
`OpenVR`:

* `GetViewWidth/Height()` return `GetSystemMetrics(SM_CXSCREEN/SM_CYSCREEN)` — the container window
  *is* the VR surface (`WinXrApi.cpp:519-525`).
* `GetViewWidthStretch()`, `GetViewHeightStretch()`, `GetAspect()` all return `1.0f`; `GetScopeWidth/Height()`
  are hardcoded `800x600` — there is no HMD to read render-scale from.
* `SetMouseVisibility`, `GetMousePos`, `GetMouseDown`, `RegisterBoolInput/GetBoolInput/
  RegisterVector2Input/GetVector2Input` are a **fake input layer**. `RegisterBoolInput` just returns
  an index into a 14-entry `bindings[]` table; `GetBoolInput` reads `bPressed`; `GetVector2Input`
  reads `axes1D[4]`. The real mapping from Quest buttons to game actions is hardcoded in
  `WinXrApi::UpdateInputs()` (`WinXrApi.cpp:1010-1186`) rather than being user-rebindable via
  SteamVR — there is a `//TODO: New remap system to allow more control remapping(s) for XrAPI?`
  at `WinXrApi.cpp:1037`.
* `ShowKeyboard` / `IsKeyboardVisible` / `HideKeyboard` / `GetKeyboardInput` are keyboard-emulation
  stubs for WinlatorXR's own on-screen keyboard, not a SteamVR overlay keyboard.
* `SendHapticVibration` is the only output path (see above).

### 6. Window / display handling

* `Game::OnInitDirectX` strips `WS_THICKFRAME | WS_BORDER | WS_CAPTION` and `SetWindowPos`es the
  game window to the full screen (`Game.cpp:126-148`) — the container's window *is* the VR viewport,
  so the red pixel has to land in the exact corner.
* `Game::PostDrawFrame` forces the window rect to the full render target and rewrites the mirror
  aspect maths to use `sWidth`/`sHeight` instead of the old 640x480 assumption, explicitly to "Remove
  the black borders for WinlatorXR" (`Game.cpp:506-555`). The red pixel cannot tolerate letterboxing.
* The mouse is pinned and hidden at startup: `SetCursorPos(0, 0); ShowCursor(FALSE);`
  (`Game.cpp:51-52`).
* On resolution change the window is re-fitted to the display (`Game.cpp:720-735`).

### 7. AER (Alternate Eye Rendering) — single-eye rendering

Upstream renders the scene twice (left eye, then right eye) into two render targets and the OpenVR
compositor picks them up. WinlatorXR does not need that, so the fork makes the *second* eye pass
conditional on `bAltEyeRender` (`Hooks.cpp` `DrawFrame` hook). With AER off, only one pass runs —
half the GPU cost. With AER on, the passes alternate and the `RenderEyeValue` blue channel flips so
the compositor always knows which is which. This is what makes stereo 3D possible on a standalone
headset at all.

`Game::SetupConfigs` forces `mirrorSource = ERenderState::LEFT_EYE` (`Game.cpp:1238-1239`) and
repurposes the parent's `MirrorEye` config value: `0` = off, anything else = AER on
(`Game.cpp:1241-1246`).

### 8. Alternate Roomscale ("non-stationary boundary") locomotion

Ported back from the parent's newer `bAltRoomscaleMode` code, and gated by the `altroomscale.txt`
marker file. Movement is derived from HMD translation rather than thumbstick, using the same
threshold maths as WinlatorXR's own `host_vr.c` (credited inline to Luboš at
`WinXrApi.cpp:1221-1222`): compare player world position deltas, decide the player's facing from the
roll-inverted HMD quaternion, and shift the virtual locomotion anchor so the in-game body "catches up"
to where the player physically walked. Tunable via `NonstationaryWalkScale`.

### 9. Controller-orientation quirks per headset

`WinXrApi::Init()` reads the make/model from `Z:/tmp/xr/system` and remaps:

* `OCULUS` → `META`
* `EUREKA` / `PANTHER` (Pico 4) → treated as `QUEST 3`
* any `META` → `QUEST 2` (`SEACLIFF` = Quest Pro untested, `HOLLYWOOD` = Quest 2 "hands upside down",
  `MONTEREY` = Quest 1 unsupported — annotated at `WinXrApi.cpp:338-341`)
* `PICO`, `QUEST 2`, `PLAY FOR DREAM`, or `handsfix.txt` present → `UpsideDownHandsFix = true`,
  which applies a 180° roll to the hand bone matrices (`WinXrApi.cpp:684-690`, `WinXrApi.cpp:810`)

### 10. Haptics/robustness patches in shared code

* `Hooks.cpp` wraps `DrawHUD.Original()` + `PostDrawHUD()` in `__try`/`__except`, with a
  `fallback` retry of `PostDrawHUD()` alone. The comment is candid: "Brute force avoiding crashing
  from the scopes / zoom sniper rifles … and you know you're running in a sandboxed Windows container
  that gets RAM wiped every time the game starts anyway". This replaces upstream's
  `ShouldUseOriginalScope()` / cutscene-skip logic.
* The mirror-draw branch in the `DrawFrame` hook is commented out entirely ("Removed for now -
  WinlatorXR").
* Second-zoom scope render target is created at full size rather than half
  ("WinlatorXR get rid of second zoom", `Game.cpp:170-172`).

### 11. Input mapping summary (from `WinXrApi::UpdateInputs`, default right-handed)

| Quest input | Game action |
| --- | --- |
| Left stick | Move / UI arrows |
| Right stick | Turn (X = look, Y = switch weapon up / melee down) |
| Left Grip | Jump (or Grenade in left-handed) |
| Right Grip | Grenade (or left-handed Grip) |
| Left Trigger | Zoom / Scope, or ENTER on UI panels (left-handed) |
| Right Trigger | Shoot (left-handed) |
| Left Click (thumbstick press) | Crouch (camera height unchanged) |
| Left Menu | Escape / Menu |
| X | Switch Grenades |
| Y | Flashlight |
| A | Action |
| B | Reload (or Action when Use+Reload is combined) |

Optional modes, each toggled from the ConfTool: **combined Use+Reload**, **always two-handed**,
**AER**, **Non-VR (seated, flat)**. `A`/`B` also double as on-the-fly AER and always-two-handed
toggles while a menu is open (`WinXrApi.cpp:1476-1500`). `thumbflip.txt` swaps the two thumbsticks
entirely. The latest commit (`bf9992c`) reworked the left-handed preset.

## Configuration surface

Two files plus a set of marker files, all under the `VR/` folder next to `halo.exe`.

**`VR/config.txt`** — the parent's config system, extended. New WinlatorXR-specific keys registered in
`Game::SetupConfigs` (`Game.cpp:1195-1214`): `MeleeSwingVelocitySensitivity`, `NonstationaryBoundary`,
`NonstationaryWalkScale`, `EnableButtonMelee`, `EnableHaptics`, `DisableThumbstickMovement`,
`DisableThumbstickRotation`, and the ten per-weapon haptic strengths. A reference copy of the
parent's file ships at `ThirdParty/config.txt`.

**`VR/fov.txt`** — six bare numbers, one per line (`A B C D 104.5 104.5`), the FOV affine transform
and the FOV echoed back to WinlatorXR. Only the ConfTool writes this.

**Marker files** — existence is the signal; contents are human-readable notes only:

| File | Effect | Read at |
| --- | --- | --- |
| `nonvr.txt` | Seated Non-VR mode. Its single number is the head-rotation scale (default `2.0`). Forces AER off. | `WinXrApi.cpp:180-209` |
| `altroomscale.txt` | Alternate roomscale movement method (overrides `NonstationaryBoundary`) | `WinXrApi.cpp:183, 211-214` |
| `handsfix.txt` | Force the upside-down hand fix on regardless of detected HMD | `WinXrApi.cpp:345-349` |
| `thumbflip.txt` | Swap left/right thumbsticks | `WinXrApi.cpp:352-356` |
| `istr.txt` | **Kiosk mode.** First line is a savegames directory; on load every subfolder of it is deleted and `VR/New001` is copied in as the new `New001`. The only file *not* managed by the ConfTool — it must be created by hand. | `WinXrApi.cpp:78-118` |

## Tooling (`Tools/`)

Two Windows Forms utilities ship as source plus versioned ZIPs, because the game-side settings menu
is disabled.

**`Tools/XrAPI/XrAPITestUDP/`** (.NET 8 WinForms) — the development harness. It *speaks the game side
of the protocol*: it synthesizes a full 28-float tracking packet plus frame ID, 21-character T/F
button string and HMD name, and sends it to port 7872 at ~72 Hz. This is what lets the mod be
developed and debugged on a desktop with no headset: tick "Send UDP", leave the target as
`localhost`, and the game receives fake 6DOF. It has 19 button checkboxes, an `IS_IMMERSIVE` /
`IS_SBS` pair for the v0.3 API, per-body quaternion/position/trackbar controls, a 0-255 frame-ID
trackbar with auto-increment, packet copy/import round-tripping, and a full keyboard→controller
emulation map (WASD left stick, IJKL right stick, `E`+numpad = HMD rotation, `Q`+numpad = left-hand
rotation, `Z`/`X`/`C`+numpad = right-hand/left-hand/HMD position, digits for triggers/grips/face
buttons, `Y` for menu). It also listens on **7278** and displays the rumble packets the game sends
back, so the haptic path is testable too.

**`Tools/ConfTool/HWXR_ConfEdit/`** (.NET Framework 4.8 WinForms, "HWXR Conf Editor") — the
user-facing settings front end, dropped into the Halo `VR` folder. It edits `config.txt` and
`fov.txt` in place (with single-generation `.bak` rotation) and creates/deletes the four marker files.
It fetches FOV presets from a raw GitHub URL with an embedded fallback resource, and its advanced
section auto-saves on toggle. It encodes the inter-option constraints the game enforces (disabling
thumbstick movement force-enables boundless mode; alt-roomscale and boundless are mutually exclusive;
Non-VR mode and AER are mutually exclusive), and hacks the combined Use+Reload option by flipping the
sign of `HandRelativeMovement` to a negative value — the game reads `< 0` as "combine Use+Reload"
(`Game.cpp:1248-1253`).

## Build and deploy

**Build** — MSVC, **x86/Win32 only** (Halo CE is 32-bit), Visual Studio 2022, `HaloCEVR.sln` with
three configurations: `Debug`, `Release`, `Emulated-VR`. The `Emulated-VR` configuration defines
`EMULATE_VR` but is currently non-functional, since its `VREmulator` instantiation is commented out —
`WinXrApi` is the only active backend. The only submodule is MinHook
(`ThirdParty/MinHook`, TsudaKageyu). `initinstall.bat` sets `HALOCEVR_DIR` / `HALOCEVR_EXE`
environment variables so the debugger can auto-launch Halo; `makerelease.bat` assembles
`HaloCEVR.zip` from `Extras/{Bindings,Fonts,Images}` plus the Release DLLs.

**Deploy** — per the README: copy `d3d9.dll` into the Halo install folder inside the container,
alongside chimera's `strings.dll` and the `VR/`, `Fonts/` folders. The mod also needs the MSVC
runtime DLLs (`vcruntime140`, `msvcp140`) and `webservices.dll` / `ws2_32.dll` / `ws2help.dll`
dropped into the container's `System32` and `SysWow64` — the last group exists because the fork now
links against `ws2_32.lib` for its UDP sockets, which the container image does not ship.

**Runtime dependencies** — Chimera is strongly recommended (30 fps entity animation, fog, reverb);
DSOAL for hardware-accelerated EAX audio, with `alsoft.ini` and `chimera.ini` pre-tuned in
`ThirdParty/`. Wine Mono must be installed in the container. Recommended container settings:
1400x1400, DXVK 1.10.1, Box64 Performance preset, in-game audio variety/quality set to LOW.

## Design constraints that explain most of the odd code

* **No local VR runtime in the process.** No `openvr_api.dll`, no `VR_Init`, no compositor, no
  HMD-reported render scale or IPD defaults. Everything must arrive over UDP or be derived from
  `GetSystemMetrics`.
* **The container is the compositor.** WinlatorXR scrapes the presented frame, not a shared texture
  handle. Hence the red pixel, the border removal, the forced full-screen window, and the
  frame-ID-based input freeze.
* **Container RAM is wiped on every start.** Hence the kiosk save-reset (`istr.txt`) and the
  `__try`/`__except` guard around the HUD draw.
* **Shared memory is a luxury; a socket is not.** Shared D3D textures / `D3DUSAGE_SHARED` handles
  between the game and the runtime are not reliably available, so the entire eye-texture sharing path
  from the parent is disabled.
* **Performance is razor thin.** Doubling eye renders was unaffordable, hence AER.
* **No SteamVR input system.** All rebinding was replaced with hardcoded button maps plus a small
  set of binary modes; per-user rebinding is delegated to the ConfTool's checkboxes.

## Licensing posture

The README states that **code added or modified from the parent project in this fork/port to
WinlatorXR's XrApi is licensed LGPLv3**, explicitly so other C++ PC VR game/mod authors can reuse the
XrAPI bridge pattern. No `LICENSE` file is present in the repository — the grant lives in the README
prose. Credits go to LivingFray and the original HaloCEVR contributors
(97saundersj, slipperfish, codyherzog, HaMM4R, teddybear082, kyanite-rock, s-ilent,
TheKrisSodroski, MasoElCaveman), to Luboš and the WinlatorXR team, to the TeamBeef Discord members
who suggested the combined Use+Reload and combined 6DOF/Non-VR modes, and to MasoElCaveman for the
upstream multiplayer fix.

Releases are published separately at <https://github.com/bigelod/HWXR-Release>, not from this repo.

## Known gaps

From the README and `TODO.txt`:

* HUD UI glitches briefly when a cutscene ends or when exiting a vehicle (the sole listed known bug)
* **Stretch goals:** restore a mirror window and use SBS via a `/sbs` marker for true 3D depth;
  per-hand flipping of movement/turn sticks (`thumbflip.txt` currently flips both sticks together)
* Debugging the pause-panel UI toggle flicker, title-screen UI drift, cutscene camera offset
  "spazzing", audio stutter under container load, and general performance tuning
* `udpFallbackPort` (7873) is declared but disabled, pending a future XrAPI `0.4` that supports
  fallback ports
* The `Emulated-VR` build configuration and `VR/VREmulator.*` are dead code
* Per-weapon haptic strengths are plumbed through `config.txt` but the ConfTool's UI for them is
  commented out as a future feature
* **Multiplayer fix — implemented, but not yet tested.** A selective port of upstream PR #153
  landed in `df6a9e5`: local-player resolution, projectile ownership isolation, multiplayer
  movement basis, and Halo Coop Evolved duplicate-projectile compatibility. It adds no new files
  and no new config, and it builds clean in Release x86. Scope and rationale:
  `Docs/Completed/`.
* **Runtime testing is the next step, and it has not happened yet.** The port has only been built
  and code-reviewed, so treat multiplayer as unverified until a real two-player LAN session
  confirms: the correct local player resolves on both the host and a joined client, movement
  direction is right for every `HandRelativeMovement` value, remote players' shots (including a
  Warthog gunner or passenger) are not relocated onto the local VR hands, and no duplicate
  projectiles appear on an official Coop Evolved map. Full checklist:
  `Docs/Completed/CURRENT_MP_PROGRESS.md`.

## Source layout

```
HaloCEVR/            The d3d9 proxy + game hooks (project name kept from parent)
  dllmain.cpp        DllMain + Direct3DCreate9/Ex interception, real-DLL loading
  Game.cpp/.h        Orchestration, render-state machine, config registration, window fitting
  Hooking/           MinHook detours into halo.exe + pattern scanner
  DirectXWrappers/   IDirect3D9Ex / IDirect3DDevice9Ex proxies, render-target bookkeeping
  VR/
    IVR.h            Parent's runtime interface (only a comment changed)
    WinXrApi.*       THE FORK: the XrAPI-backed IVR implementation
    WinXrApiUDP.*    THE FORK: Winsock2 listener on 7872, haptics sender on 7278
    UDP_NoThread/    Alternative single-threaded receiver, not built
    OpenVR.*         Parent's backend, unbuilt, kept for reference
    VREmulator.*     Parent's debug backend, unbuilt and unreachable
  WeaponHandler.*    6DOF weapon/grenade posing, scopes, melees, haptics
  InputHandler.*     Game control application, frame-wait gating, holsters, two-hand grip
  InGameRenderer.*   2D overlay quads, room centre, THE RED PIXEL
  UI/                Detached floating UI + settings menu (menu not constructed in this fork)
  Config/, Helpers/, Maths/, Profiler.*   Inherited from parent
Tools/XrAPI/         XrAPITestUDP — 6DOF emulator / protocol debugger
Tools/ConfTool/      HWXR_ConfEdit — config + marker file editor
ThirdParty/          MinHook (submodule), OpenVR (unused), stb, alsoft.ini, chimera.ini, config.txt
Extras/              Fonts, Images, vestigial OpenVR binding files
Docs/                This file
Docs/Completed/      Archived multiplayer port (MULTIPLAYER_UPDATE_PLAN + CURRENT_MP_PROGRESS)
initinstall.bat      Sets HALOCEVR_DIR/HALOCEVR_EXE for debugger auto-launch
makerelease.bat      Packs HaloCEVR.zip for distribution
TODO.txt             Working notes, checked-off items and open problems
```
