# Stereo SBS Rendering — As Built

Status: **shipped.** The README lists it in *Done* as "Optional experimental SBS 3D support (toggled via the
HWXR_ConfTool, with known limitations on weapon scopes)". First runtime testing found two blocking
bugs — a four-slice frame (see *Fixed bug: quadruple rendering*) and a halved FOV (*§4*) — both
fixed before release (SBS removed from the A-button cycle; the per-eye `fov = eyeAspect` override
removed) and confirmed on device: correct two-slice frame, usable FOV. One known limitation
remains, in the README's *Known Bugs*: the weapon scope takes up the entire screen instead of a
floating reticle — see *Scope and zoom*.

This is a record of what the code actually does now, not a plan. Every line reference below was
checked against the current tree. Where something is unproven, it says so; where something was
designed and then turned out wrong, it says that too, because those are the parts most likely to
be re-broken by someone trusting the old reasoning.

Scope is **this repository only**. Everything described is game-side. The WinlatorXR runtime is a
separate codebase that this document does not read or depend on; it is the consumer of what the game
sends. Where its behaviour is unknown, this document stops rather than guessing. It is unrelated to
`Helpers/Renderer.cpp` / `Renderer.h`, which are this mod's own helpers (`RendererFrustum`,
`RendererWindowViewport`) and share only a filename fragment with it.

## What it does

Stereo renders both eyes into a single presented frame, left eye in the left half of the existing
game window and right eye in the right half, and reports over UDP that the frame is side-by-side so
the runtime splits it into a stereo pair. The game decides the format and states it; the runtime does
not choose.

It works by rendering each eye at **half the container's width** into its own half-width surface, then
issuing two 1:1 `StretchRect`s into explicit dest rects that tile the backbuffer. It reuses the
existing window, the existing D3D device, and the existing present blit. No new HWND, no new
swapchain, no new device.

The entire stereo effect comes from the per-eye viewpoint offset that already existed in
`WinXrApi::UpdateCameraFrustum`:

```cpp
frustum->position += rightVec * DIST * static_cast<float>(2 * eye - 1);
```

Stereo calls it twice in the same frame, once with `eye = 0` and once with `eye = 1`. That is the
whole difference between SBS and a single image drawn twice.

## The four modes

Four reported states, three video formats. Non-VR sends a **mono** video stream — its `MODE_3D` is
`0`, identical to Mono VR — and what distinguishes it is `MODE_VR = 2`, which puts the runtime in
screen mode so it keeps sending 6DOF head and hand tracking back to HWXR. That trick is load-bearing:
**the 6DOF data arrives because the runtime believes it is talking to a mono VR app.** Do not give
Non-VR a special 3D value, and do not let the Stereo work disturb it.

| # | Mode | Selected by | `MODE_VR` | `MODE_3D` | Video | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | **Mono VR** | default | `1` | `0` | mono | Best performance, no depth. |
| 2 | **AER** | `MirrorEye = 1` | `1` | `2` | AER | Existing. Blue framesync pixel carries the left/right flag. |
| 3 | **Non-VR** | `nonvr.txt` | `2` | `0` | mono | Existing. Mono video specifically so 6DOF keeps flowing. |
| 4 | **Stereo (SBS)** | `MirrorEye = 2` | `1` | `1` | SBS | This document. Both eyes in one presented frame. |

**The game owns the format and reports it.** The `MODE_3D` value meaning "user controlled" is
deliberately never sent — it would hand format authority to the runtime, inverting the ownership
the game needs. A knock-on effect: because the game cannot delegate the choice, it cannot delegate
the *switching* of it either, which was one of the two independent reasons Stereo was originally kept out
of the A-button cycle (see *The runtime toggle that shipped anyway*).

## Changes, in the order they were made

### 1. The flag — `Game.h:110`, `Game.cpp:1463-1477`, `VR/WinXrApi.cpp:188`

```cpp
bEnableSBSRendering    = (c_MirrorEye->Value() == 2);  // new — only ever true in Stereo
bEnableAltEyeRendering = (c_MirrorEye->Value() == 1);  // narrowed from != 0
```

(The current tree expresses this as an equivalent if/else pair at `Game.cpp:1463-1477`; the two
boolean assignments above are the semantics, not the literal code.)

A second boolean, not a tri-state enum. AER already *is* `bEnableAltEyeRendering`, so every existing
AER check site keeps working untouched, and "do not touch AER" becomes structural rather than a rule
to remember. The narrowing from `!= 0` to `== 1` is the one line that must change: without it,
`MirrorEye = 2` would set *both* booleans and AER would render on top of Stereo.

Values `0` and `1` keep their exact existing meaning; any other value falls back to Mono quietly.
There is deliberately no warning log — a user who typos `MirrorEye` gets Mono rather than an error
they'd have to go read a log file to find.

`VR/WinXrApi.cpp:188` gains one line beside the existing AER suppression in the `nonvr.txt` block:

```cpp
Game::instance.bEnableAltEyeRendering = false;  //AER mode disabled now
Game::instance.bEnableSBSRendering = false;     //SBS mode disabled now
```

This is the **only shared-path change in the whole feature**, and it is a line being *disabled*, not
one whose semantics move. It has to live here rather than next to the `MirrorEye` read in
`SetupConfigs` because of initialisation order: `SetupConfigs()` runs at `Game.cpp:70` and assigns
the flag *before* `vr = new WinXrApi()` at `Game.cpp:84` and `vr->Init()` at `Game.cpp:90`, so at that
moment the game has not yet read `nonvr.txt`. `WinXrApi::Init()` is the first place where the config
value, the flag file, and the `vr` object are all known.

Useful consequence: `bEnableSBSRendering` is assigned exactly twice — here and at `VR/WinXrApi.cpp:188`
— and the second assignment can only ever clear it. Nothing sets it true after startup. **This was
briefly violated:** an intermediate version of the A-button handler turned it into a three-way cycle
that set the flag at runtime, which produced the quadruple-render bug below. **The working tree
restores the invariant**: the handler is now guarded with `toggleRenderMode &&
!bEnableSBSRendering` (`VR/WinXrApi.cpp:1500-1507`), never touches `bEnableSBSRendering` at all, and
`A` is a complete no-op while Stereo is active — so the flag's only writers are again the two startup
sites above.

Note `2` meant "game / debug view" in the parent's commented-out mapping, so a `config.txt` carried
over from upstream silently changes meaning. Harmless here, since the parent meaning is dead, but it
belongs in a changelog.

### 2. Protocol — `VR/WinXrApi.cpp:371-382` and `:509-524`

`MODE_3D` for Stereo is `1`, in the startup send and in both branches of `SendHapticVibration`. The
local variable was renamed `aerMode` → `mode3D`, because with three states the old name is actively
misleading — it was never AER-specific, it was always the `MODE_3D` field.

These extra UDP fields have been sent since **XrAPI 0.2** (see the comment at `VR/WinXrApi.cpp:519`),
which is what the fork targets. No newer API version is required, none is advertised, and the
advertised version is deliberately left alone: it does not gate `MODE_3D`, and nothing this feature
does depends on it. An earlier draft of this document proposed bumping it. That was dropped as
out of scope.

**SBS is tested before AER** in both sends. When this was written that was load-bearing rather than
stylistic: the A-button handler at `VR/WinXrApi.cpp:1490` toggled `bEnableAltEyeRendering` at runtime
and was guarded only on `!NonVRMode`, so in an SBS config one press in the pause menu set *both*
flags. Rather than edit that handler, every SBS test was ordered first, so the press became a
complete visual no-op instead of a mode conflict. Three sites depend on that ordering: these two
sends, the `H_DrawFrame` branch, and `RenderEyeValue` in `PostDrawEye`.

The handler has since been changed twice: first into a three-way Mono → AER → SBS cycle (which
broke Stereo — see *The runtime toggle that shipped anyway*), then, in the current working tree,
back to a Mono ⇄ AER toggle guarded on `!bEnableSBSRendering`, which never touches the flag at all.
Either way the ordering stays at all three sites. Removing it now would only reintroduce the hazard
if the handler changes again, and it costs nothing.

**The inbound SBS bit is still ignored, and that is correct.** The runtime sends an SBS indicator
alongside the immersive-mode bool at `VR/WinXrApi.cpp:598`, and the game reads only the immersive
bit — the comment there says as much. Reading the SBS bit as a request would invert the ownership
above, since the game is the authority and merely reports. Leaving it ignored is the intended end
state, not a gap.

### 3. Eye sizing — `Game.h:85-86`, `Game.cpp:1283-1296`, `VR/WinXrApi.cpp:1629-1634`

```cpp
UINT Game::GetEyeViewWidth() const   { return bEnableSBSRendering ? vr->GetViewWidth() / 2 : vr->GetViewWidth(); }
UINT Game::GetEyeViewHeight() const  { return vr->GetViewHeight(); }
```

`GetViewWidth()` is used for both the backbuffer and the eye surface, so it cannot simply be halved.
This deliberately stays out of `IVR.h` rather than adding a pure virtual: `OpenVR` and `VREmulator`
both implement that interface, so a `Game` helper is the least invasive placement.

| Call site | SBS value | Why |
| --- | --- | --- |
| `Game.cpp:95-96` `backBufferWidth/Height` | full | feeds `BackBufferWidth/Height` in the D3D9Ex wrapper — the window |
| `Game.cpp:248-249` `window` rect | full | the window rect |
| `Game.cpp:384-385` `primaryRenderTarget[0]` | half | the eye surface |
| `VR/WinXrApi.cpp:1629-1634` eye surfaces | half | the eye surfaces |

**No new source of truth for the container resolution is needed.** An earlier draft added a step to
read the container's published virtual screen resolution and prefer it over `GetSystemMetrics`, on
the assumption the window's resolution might differ from the container's. The window is fullscreen, so
the two are the same number; that step was deleted. The practical gain was not just fewer lines — it
was the only other change that would have touched a shared path, so removing it is what lets the
feature claim a single shared-path change.

`WinXrApi::CreateSharedTarget` sizes the eye surfaces off `GetEyeViewWidth/Height()`. The
`bEnableSBSRendering` test lives inside the getter, not at this call site, so there is nothing here
to guard.

### 4. Projection for a half-width image — `Game.cpp:355-377`

`UpdateCameraFrustum` sets the IPD offset, `fov`, and orientation, but never touches
`frustum->WindowViewport`. That rect keeps carrying whatever the game set (full screen), and the
projection is built for a `W x H` aspect while the target is `W/2 x H` — the image comes out
horizontally squashed.

**The fix is the two `WindowViewport` rects**, overridden per eye **after — never instead of —**
the two `UpdateCameraFrustum` calls. The game derives the projection aspect from that rect itself
(`SetCameraMatrices` reads `left/right/top/bottom` off the frustum — `SigScanner.h:82`), which is
also why the scope path gets away with touching only the rect:

* `frustum.WindowViewport` and `frustum2.WindowViewport` set to the eye rect

**`CameraFrustum::fov` is an angle in radians, and must not be touched here.** `OpenVR.cpp:158`
assigns `2 * atan(tanHalfFov)` to it, the standing default is `1.0472f` = 60°, and every mode takes
it from `FOVTotal` (the `fov.txt` A–D transform). An earlier revision of this branch also overwrote
`frustum.fov`/`frustum2.fov` with `eyeWidth / eyeHeight` — justified in this document by the wrong
claim that `fov` was an aspect ratio. That overwrote the tuned angle with a window-aspect number
every frame, which made `fov.txt` dead in Stereo and showed up on the first headset test as "FOV is
about half of Non-VR". The override was removed; only the rects remain.

**Both frustums are required**, and that requirement is recorded in a source comment rather than a
flag, so it is easy to miss. `Helpers/Renderer.h:49-52`:

```cpp
// For reasons I've yet to decipher there are 2 nearly identical structs that both need setting
// Maybe one does culling and one does rendering? Setting one of them doesn't seem to work
CameraFrustum frustum;
CameraFrustum frustum2;
```

`Game::PreDrawScope` sets both for the scope rect, and the Stereo branch in `PreDrawEye` does the
same for the eye rect.

`fov` is left alone (it is a `float` angle) while the rect is cast through `short`, and the rect is
assigned by name rather than aggregate-initialised, because `sRect` is declared `top, left, bottom,
right` (`Helpers/Renderer.h:16-22`).

### 5. Both passes per frame — `Hooking/Hooks.cpp:369-388`

```cpp
if (Game::instance.bEnableSBSRendering) {
    PreDrawEye(..., 0);  DrawFrame.Original(...);  PostDrawEye(..., 0);
    //Suppress the scene Begin/End of the second pass, exactly as the scope pass does
    bIgnoreNextStart = true;  bIgnoreNextEnd = true;
    PreDrawEye(..., 1);  DrawFrame.Original(...);  PostDrawEye(..., 1);
}
else if (!Game::instance.bAltEyeRender) { /* existing AER/Mono */ }
```

The multi-pass D3D9 scene bookkeeping is handled by the `bIgnoreNextStart` / `bIgnoreNextEnd` flags on
the device wrapper (`IDirect3DDevice9ExWrapper.cpp:238-255`). Without setting them between the two
passes the game opens a second scene per frame and D3D9Ex rejects it. The scope pass shows the
established pattern for the pass that follows it.

`bAltEyeRender`, the per-frame parity cursor, does **not** flip in Stereo; both eyes render every
frame. The flip in `PostDrawFrame` is AER logic and is untouched — the Stereo branch simply never
consults it.

`Game::PostDrawEye` (`Game.cpp:405`) pins `RenderEyeValue = 0` under `bEnableSBSRendering`, ahead of
the AER test, so the blue channel cannot alternate between the two halves of one frame. The red
channel stays the frame ID; the blue channel is what AER uses, and for SBS it is inert.

### 6. The blit — `Game.cpp:645-705`

The single-pass blit computes one `destRect` and issues one `StretchRect`. In Stereo it becomes two,
and the existing aspect maths **must be bypassed**: with a half-width source `sourceAspect ==
destAspect` still holds, the existing code takes the `else` branch, `scaledSize` computes to 0, and
the half-width eye image gets stretched across the *whole* backbuffer instead of into its half.

```cpp
leftRect  = { 0,     0, dWidth/2, dHeight };
rightRect = { dWidth/2, 0, dWidth, dHeight };
```

Each eye surface is exactly half the backbuffer wide and the full height, so the two dest rects tile
the backbuffer exactly. **No aspect letterboxing, and none is wanted** — the halves are the right
size whatever container ratio was picked. A user who wants SBS is assumed to set roughly 2:1;
anything else is their choice and is not corrected for.

The dest rects come from `GetRenderTargets()[0]`, the backbuffer, rather than from the eye size, so
the two can never disagree.

## Scope and zoom

The hardest part of this feature, and the part with a real correctness cost.

**The problem.** The scope pass runs *before* the eye passes in `H_DrawFrame` (`Hooks.cpp:356`).
`PostDrawScope` calls `RestoreRenderTargets()` and then `scopeRenderer.Render()`, and
`RestoreRenderTargets()` only restores the bookkeeping array — it does not rebind the D3D render
target. So the scope mask lands on whatever surface is currently bound, not necessarily
`scopeSurfaces[0]`. Then `PostDrawFrame` blits the eye image straight over the top of it. The
original plan's answer to this was to **hard-block zoom whenever Stereo is active**, on the grounds
that the mask is overwritten and the zoomed content is lost deterministically, every frame. Shipping
a visibly broken scope is worse than shipping no scope, so that was the right call at the time.

**What was actually done.** Stereo now supports zoom, by rendering the scope **once** and blitting
the same monoscopic image into both halves. That turns a per-eye cost into a single render, and the
acceptance criterion is fill rate: two 1:1 blits of an already-rendered surface cost no geometry and
no new fill.

The trade-off, stated plainly: **the scope has no binocular depth.** Both eyes see the same
viewpoint. This is a real convergence error and it is the first thing to judge in a headset.

Specific changes:

* `Game.cpp:433` — `PreDrawScope` no longer returns early under `bEnableSBSRendering`. It clears
  `bScopeRenderedThisFrame` and proceeds.
* `Game.cpp:469-508` — all three scope render-target slots, `windowMain`, and both frustum window
  viewports size to `GetEyeViewWidth()` / `GetEyeViewHeight()` instead of the full 800x600. A
  full-size viewport against a half-width surface squashes the zoom.
* `Game.cpp:510` — `bScopeRenderedThisFrame = true` on the success path.
* `VR/WinXrApi.cpp:1667-1677` — `scopeTexture` / `scopeSurface` are created at eye dimensions
  under SBS, mirroring how the eye surfaces are allocated. Non-SBS is unchanged at 800x600.
* `Game.cpp:523-547` — `PostDrawScope` derives the mask `size` and `radius` from the same eye
  dimensions. A full-size circle cut against a half-width surface overflows it.
* `Game.cpp:673-700` — `PostDrawFrame` blits `scopeSurfaces[0]` into both halves after the eye
  blits, gated on `bScopeRenderedThisFrame`, then re-copies the two red-pixel corners.

Three details in that last step that are not obvious:

**The gate is required, not defensive.** `scopeSurfaces[0]` is bound and cleared to opaque black
every frame (`Game.cpp:259-260`). Blitting it unconditionally would black out the screen whenever the
player is not zoomed. The flag is set on the `PreDrawScope` success path and cleared at the top of
the same function, so it is true exactly when a scope pass actually ran.

**The blits destroy the red pixel, and it has to be put back.** The two scope blits cover the 10x10
frame-sync marker at each eye's top-left, and the runtime reads the frame ID out of that corner. The
corners are re-copied from the eye surfaces afterwards with `D3DTEXF_NONE`. The filter must stay
`NONE` — a filtered blit interpolates the encoded frame-ID bytes and the corner sample comes back as
noise, stalling the compositor. This only needs doing while zoomed, since that is the only case the
scope blit destroys them.

**The composite surface is still not established by reading the code.** There is a temporary
diagnostic in `PostDrawScope` (`Game.cpp:554`) that logs the bound render target's dimensions and
whether it is `scopeSurfaces[0]`, on the first zoom under SBS. **Read that line before trusting the
scope composite**, then remove it. If it reports that the bound RT is not `scopeSurfaces[0]`, the
blit is reading a surface that never received the mask, and the fix is to bind `scopeSurfaces[0]`
explicitly before the scope render.

**Known limitation, shipped as-is:** on device the scope takes up the entire screen instead of a
floating scope reticle. This is in the README's *Known Bugs* ("Weapon scope in SBS mode takes up
the entire screen rather than a floating scope reticle"), so the composite does not behave the way
the code above describes. The `[ScopeSBS]` diagnostic line reports which surface actually receives
the mask — that is the first thing to read when someone picks this up.

### The red pixel, generally

The single most fragile part of the feature, because it is the only frame-sync channel back to the
runtime and it is not covered by any build-time check.

1. **It is drawn per-render-target, not per-frame.** `InGameRenderer::DrawRenderTargets`
   (`InGameRenderer.cpp:486-559`) places it at absolute `(0,0)-(10,10)` of whatever target is bound,
   in `D3DFVF_XYZRHW`, coloured `D3DCOLOR_ARGB(255, OpenXRFrameID, 0, RenderEyeValue)`. It
   therefore inherits each eye pass's target automatically.
2. **Both halves carry a marker.** Each eye surface gets one at its own `(0,0)`, so the presented
   frame has a marker at screen `(0,0)` *and* at `(W/2, 0)`. Both come from the same
   `Game::instance.OpenXRFrameID` — one read per frame — so the frame ID agrees across the two blits,
   and the left half's `(0,0)` *is* the presented `(0,0)`.
3. **No letterboxing, ever, in Stereo.** If the runtime's expected sample position is screen `(0,0)`,
   any pillarbox margin on the left blit shifts it. The explicit half-rects guarantee `left == 0` and
   `top == 0`.
4. **Both blits must use the same `OpenXRFrameID`.** They are drawn in one game frame, so this holds
   naturally — but it becomes a real constraint if frame pacing ever changes to interleave eyes
   across frames.
5. **Do not repurpose the red channel.** It is the frame ID. `RenderEyeValue` (blue) is free; red is
   not.
6. **An earlier draft of this document said only the left eye may emit the marker, in Stereo, and
   specified a `DrawFrameMarker()` predicate to enforce it. That was dropped**, and the requirement
   it described is not in force. Both halves legitimately carry a marker — a predicate would only
   have risked the compositor desync this section is most worried about. A red patch at top-centre is
   expected here, not a bug. (`InGameRenderer.cpp` has since gained one additive, non-red-pixel
   change: a green SBS test marker drawn below the red pixel at `InGameRenderer.cpp:536-549`,
   gated on `bEnableSBSRendering` — test code, not part of the sync channel.)

## The runtime toggle that shipped anyway

The original design said Stereo could not be runtime-toggled, for two reasons:

* **The eye surfaces are allocated once.** `CreateSharedTarget` (`VR/WinXrApi.cpp:452`), called from
  `OnGameFinishInit`, sizes them from `GetEyeViewWidth()` at that moment and never resizes them.
  Cycling into Stereo at runtime would pair full-width surfaces with half-width viewports and dest
  rects. The scope surface has the same constraint (`VR/WinXrApi.cpp:1667-1668`).
* **The game owns the mode state** and cannot delegate the switching of it either.

Two ways out were identified, one worth shipping: Stereo as `config.txt`-only needing a restart, with
the A button still cycling Mono ↔ AER; or re-creating the surfaces on mode change, which adds a
resize path to the one code path the red pixel depends on, to deliver something a restart delivers
anyway.

**That decision was overturned — and it is what broke Stereo.** The build that produced the bug
report had the A-button handler (`VR/WinXrApi.cpp:1487-1513`, active during a cutscene or with the
mouse visible, outside Non-VR) turned into a three-way cycle:

```cpp
if (Game::instance.bEnableSBSRendering) {          // SBS -> Mono
    Game::instance.bEnableSBSRendering = false;
    Game::instance.bEnableAltEyeRendering = false;
}
else if (Game::instance.bEnableAltEyeRendering) {  // AER -> SBS
    Game::instance.bEnableSBSRendering = true;
    Game::instance.bEnableAltEyeRendering = false;
}
else {                                             // Mono -> AER
    Game::instance.bEnableAltEyeRendering = true;
    Game::instance.bEnableSBSRendering = false;
}
```

The first constraint was never lifted. Starting in Mono or AER and pressing `A` twice enters SBS
with **full-width eye surfaces**, while `PreDrawEye` (`Game.cpp:358-378`) and the window rect
(`Game.cpp:620-624`) have already switched to half width — so each eye pass writes only the left
half of its surface, the right halves keep pre-toggle content, and the present blit
(`Game.cpp:664-665`) squeezes the whole W-wide surface into a W/2 dest. Every invariant in this
document that assumes `surface width == eye width` is false in that state. This is the suspected
cause of the quadruple-render bug below.

**Fix (working tree, uncommitted, confirmed on device):** the cycle's SBS edges were removed — the handler is
now guarded with `toggleRenderMode && !Game::instance.bEnableSBSRendering`
(`VR/WinXrApi.cpp:1500-1507`), so `A` toggles Mono ⇄ AER only and is a complete no-op while Stereo
is active, and the handler never writes `bEnableSBSRendering` at all. The flag's only writers are
again the two startup sites (`Game.cpp:1463-1477` and the `nonvr.txt` suppression at
`VR/WinXrApi.cpp:188`), which restores the surface-size invariant by construction rather than by
check.

**Optional guard, not implemented:** compare `GetRenderSurface(0)`'s `D3DSURFACE_DESC::Width`
against `GetEyeViewWidth()` when the flag is true, log an error and force it off on mismatch. It
would convert any future regression (or an unexpected `SetupConfigs` re-entry) from a silent
four-slice frame into a logged fallback to Mono. Cheap and compatible with the ownership rule, but
no longer load-bearing now that nothing flips the flag after startup.

## Fixed bug: quadruple rendering

First runtime test of Stereo produced the frame below (the original bug report lived under
`Docs/Bugs/SBS/` and has been removed; the description is retained here):

* The presented frame is **four equal vertical slices, A|B|A|B**, not two eyes. Slices 1 and 3 are
  pixel-identical (View A), slices 2 and 4 are pixel-identical (View B), so each eye half shows the
  same double image.
* Hard seams at 25%, 50% and 75%; terrain does not line up across the inner seams; each slice is
  horizontally squashed; HUD elements sit at the left edge of each *eye* (x≈2% and x≈52%); the
  reticle sits centred on the 25%/75% seams and is cut in half.
* View A reads as a forward camera with the full HUD and viewmodel; View B as the same scene panned
  ~15-20° right with the *other* half of the viewmodel/HUD (a split at the eye's centre, not two
  cameras).

**Suspected mechanism** (matches every symptom above, unconfirmed): SBS was entered at runtime from
the A-button cycle, so each half-width viewport wrote only the left half of a full-width eye surface;
the stale right halves carried the pre-toggle full-width frames, and the W → W/2 present squeeze
placed fresh content in slices 1/3 and stale content in slices 2/4, with the surface centre — and
therefore the composited reticle — landing exactly on the inner seam. The bug report's own "likely
code cause" (both eye cameras rendered into each RT, or a double composite blit) does not match the
code: each pass has its own RT (`Game.cpp:380-385`) and the composite issues exactly two blits.

**Open question for the reporter:** was `MirrorEye = 2` set in `config.txt` *before launch*, or was
SBS reached with the `A` button? If it was set before launch, the surfaces were half-width from the
start and this mechanism is wrong — instrument the pass (log bound-RT desc, viewport, and blit
source/dest rects per eye) before theorising further. (The suspected mechanism requires the
three-way cycle, which is present in the build that produced the report but already removed in the
working tree.)

**Status:** the fix is confirmed on device — SBS renders a correct two-slice frame with a usable
FOV (the second on-device bug, FOV about half of Non-VR, was the `fov` override and is fixed in
*§4*). Standing advice for builds without the fix: set `MirrorEye = 2` in `config.txt` before
launch and restart to change modes; do not rely on the `A` button.

## Invariants: the other three modes are untouched

Mono, AER, and Non-VR must behave **exactly** as they do today when Stereo is not active. Stereo is
allowed to bypass or replace existing code paths, but only by branching away from one — never by
editing a path those modes still depend on.

The failure mode this rule prevents is subtle and easy to ship: threading `if (bEnableSBSRendering)`
into a shared function and getting the condition subtly wrong, or changing shared behaviour
unconditionally and relying on the new branch to mask it. Either way AER regresses in a way that
looks unrelated to this feature.

| Shared path | Used by | How Stereo stays out of the way |
| --- | --- | --- |
| `WinXrApi::UpdateCameraFrustum` | Mono, AER | Run in Stereo **in addition to**, never instead of. Its `fov` assignment (`FOVTotal`) is left intact in Stereo — the only override is the `WindowViewport` eye rect, gated on `bEnableSBSRendering`; with Stereo off the function behaves identically. |
| Single-pass blit (`Game.cpp:706-752`) | Mono, AER | Existing pass stays in the `else` branch, unchanged, with a Stereo branch running two blits beside it. Not parameterised. |
| A-button mode cycle (`WinXrApi.cpp:1487-1507`) | Mono, AER, SBS | **Was modified twice after this feature shipped.** An intermediate version cycled Mono → AER → SBS → Mono and set `bEnableSBSRendering` at runtime — that broke the surface-size invariant and produced the known bug. The working tree restores it: the handler is guarded on `!bEnableSBSRendering`, never writes the flag, and `A` no-ops while Stereo is active. See *The runtime toggle that shipped anyway*. |
| AER eye flip in `PostDrawFrame` | AER | Left alone. Making it "mode-aware" would edit a working path. |
| Red pixel write (`InGameRenderer.cpp:486-559`) | all | The red pixel itself and its colour channels are unchanged. One additive test change exists: a green SBS marker at `InGameRenderer.cpp:536-549`, gated on `bEnableSBSRendering`, drawn below the red pixel. See *The red pixel, generally*. |
| `overlayWidth` and overlay blit | Mono, AER | Not touched — see *Deferred*. |
| `VR/WinXrApi.cpp:188` (`nonvr.txt` suppression) | Non-VR | Existing line unchanged; one additive line beside it. The only shared-path change **of the original feature**, and it is a line being *disabled*. (The later A-button cycle is a separate change, above.) |
| Eye surface creation | all | Sizes off `GetEyeViewWidth()`, which is identity unless Stereo is active **at startup** — and the surfaces are never resized afterwards, which is why nothing may flip the flag later (the working-tree A-button guard is what keeps that true). |
| `MirrorEye` semantics | Mono, AER, Non-VR | Values 0 and 1 keep their exact meaning. Only the collapse at `Game.cpp:1463-1477` changes, and provably not for 0 or 1. |

A Stereo branch a few lines longer is always cheaper than a conditional threaded through code the
other three modes depend on. Where both are unavoidable, the shared function keeps its original body
and the new behaviour lives behind one clearly-labelled early branch.

## Risks

* **The runtime toggle invalidated the surface-size invariant** — already realised as a bug, not a
  hypothetical. See *The runtime toggle that shipped anyway* and *Fixed bug: quadruple rendering*.
  The working-tree fix (SBS edges removed from the A-button cycle) restores the invariant by
  construction; the optional desc-width guard was not implemented. Any future work that flips
  `bEnableSBSRendering` after `OnGameFinishInit` must recreate the eye/scope surfaces or reintroduce
  that guard.
* **Flat image that looks correct.** The most likely silent failure. If both passes in a frame end up
  using the same `eye` value, the image is split perfectly, the halves land in the right places, the
  red pixel is correct, the projection is right — and there is **no depth at all**. Nothing errors and
  nothing looks broken. Check the `eye` argument before investigating anything else if SBS "works" but
  reads as flat.
* **The projection, not the blit, is the likely first visible failure.** The projection aspect comes
  from `WindowViewport`, which both frustums need (`Renderer.h:49-51`). If the image is squashed,
  suspect the eye-rect override first — but do **not** reach for `fov`: it is an angle and must stay
  at `FOVTotal` (overwriting it with an aspect number already happened once and collapsed Stereo's
  FOV; that override is removed). A too-wide result at a 1:1 container is the documented consequence
  of halving, not a regression.
* **Red pixel.** Any letterbox margin, a re-ordered blit, or a missing corner restore desyncs the
  compositor, and the top-left corner is mandatory. This is only verifiable on device with a pixel
  probe.
* **Scope composite did not survive to release.** See *Scope and zoom* — the shipped scope is
  full-screen instead of a floating reticle (README *Known Bugs*), and the `[ScopeSBS]` diagnostic
  is still in the build; it is the starting point for that fix.
* **Two eye surfaces at half width is a reduction in VRAM, not an increase.** No memory concern.
  Container RAM is still wiped every start, so this is the cheap direction.
* **HUD and world-space 2D overlays** are drawn as world-space quads through the frustum projection,
  so they follow the half-width projection automatically. The crosshair re-centers per eye, which is
  correct.
* **Frame pacing.** `WinXrApiUDP.cpp:88-94` drops a packet whose frame ID equals the last rendered one
  and sets `OpenXRFrameWait`; `InputHandler` early-returns on it. Stereo does not change packet rate,
  so this should carry over — but it is the one place where "two eyes per frame" could interact with
  frame accounting, so measure it.
* **Performance.** Stereo doubles vertex and draw-call work. Fill rate is unchanged, since two
  `W/2 x H` eyes are `W x H` total. If a device cannot hold frame rate, Mono and AER remain available,
  which is the point of keeping three states.

## Verification

**Runtime status:** the first test failed — four slices instead of two eyes (see *Fixed bug:
quadruple rendering*) — and both causes were fixed and re-tested on device before release: correct
two-slice frame, usable FOV. The checklist below is the full acceptance list; anything not
explicitly confirmed during those tests is still open, and the known scope limitation (*Scope and
zoom*) is expected behaviour as shipped, not a checklist failure.

Checkable without a headset — `Tools/XrAPI/XrAPITestUDP` on the desktop, `Send UDP` ticked at
localhost:

* **The frame is exactly two slices, not four.** This is now the first gate, ahead of everything
  else: seams only at 50%, no interior seams at 25% or 75%, no stale content beside a fresh view.
* **The A button cannot reach Stereo.** With `MirrorEye = 0` or `1`, press `A` repeatedly: only
  Mono ⇄ AER, never SBS. With `MirrorEye = 2`, press `A`: a complete visual no-op (both
  `bEnableSBSRendering` and `bEnableAltEyeRendering` unchanged). This is the working-tree fix's own
  acceptance test, and it replaces the old "cycle into SBS at runtime" reproduction — that path
  should now be impossible.
* If the four-slice frame ever reappears, instrument the pass before theorising (bound-RT desc,
  viewport, blit source/dest rects per eye) — the desc-width guard that would have caught it was
  not implemented.
* **Mono, AER, and Non-VR are unchanged. This is the primary gate, and it is checked first.** Not
  "looks the same" — the same: same `MODE_VR` / `MODE_3D` on the wire, same eye counts, same red
  pixel, same projection, same A-button behaviour, same 6DOF in Non-VR, with Stereo off. Full
  regression surface: pause menu, cutscenes, UI, haptics, Non-VR floating window. If any of it
  moved, the change is wrong regardless of how good Stereo looks.
* The listener shows `MODE_3D` `0` / `2` / `1` matching the selected state.
* The logged `GetViewWidth()` equals the container resolution the user set. It is expected to, since
  the window is fullscreen; divergence would be a fullscreen-window problem, not a Stereo one.
* `nonvr.txt` still tricks the runtime into a mono VR stream: `MODE_VR = 2`, `MODE_3D = 0`, 6DOF
  still arriving, and neither the A toggle nor `MirrorEye` able to reach Stereo.
* The Stereo state produces a split image — two eyes, not one eye stretched twice. Test at 2:1.
* **The two halves have different viewpoints, verified separately from the split.** Everything else in
  this list can pass while this fails. Put something with unambiguous near/far structure on screen
  and confirm it shifts horizontally between the halves.
* **Read the `[ScopeSBS]` diagnostic** on first zoom and confirm the bound RT is `scopeSurfaces[0]`
  at eye dimensions. If it is not, the scope composite is broken regardless of how it looks.

Requires a headset:

* Frame rate and thermal behaviour versus Mono; confirm the fill-rate argument holds and geometry
  cost does not sink it.
* **Depth judgement while zoomed.** The scope is monoscopic by construction. This is the known cost of
  the approach, not a bug to be chased — decide whether it is acceptable.
* Perceived stereo depth and convergence, and whether `IPDVal` produces comfortable separation.
  Discomfort here is a cue to re-check the `eye` argument, not a reason to model optics.
* Compositor sync over several minutes — the red pixel must not drift or stall. Check both
  un-zoomed and zoomed, since the zoom path re-copies the corners.
* Cross-eyed vs parallel, if the runtime prefers the other convention.

## Deferred, with reasons

* **ConfTool offers Stereo.** Contrary to an earlier revision of this document, the ConfTool build in
  this tree has a `chkSBS3D` checkbox that writes `MirrorEye = 2`, so there is no clobbering problem
  for a hand-set config. Its Non-VR handler unchecks both AER and SBS when seated mode is enabled
  (the SBS half of that is in the working tree, uncommitted).
* **Overlay clipping** (loading screen, HUD, pause menu) does not bite under the stated assumptions.
  `overlayWidth = max(viewH, viewW) * UIOverlayRenderScale`, default `0.5`. At 2:1 that is
  `max(H, 2H) * 0.5 = H`, and the eye width is `W/2 = H` — exactly equal. It also holds for 1:1 and
  16:9. It overflows only if a user raises `UIOverlayRenderScale` above `0.5`, or uses a portrait
  container where `max` picks the wrong term; the overlay paths would need clamping to the eye width
  then. Neither is a regression against a working mode.
* **Per-eye scope rendering** — a second scope pass with a per-eye mask, for real binocular zoom depth.
  Roughly double the scope fill cost. The current design exists specifically to avoid it.
* **Cross-eyed flip**, if the runtime turns out to prefer the other convention.
