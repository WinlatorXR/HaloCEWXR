# Multiplayer port progress

Tracking the selective port described in `MULTIPLAYER_UPDATE_PLAN.md`.
Source reference: https://github.com/LivingFray/HaloCEVR/pull/153

Build command used for every checkpoint:
`msbuild HaloCEVR.sln /p:Configuration=Release /p:Platform=x86`
(the solution platform is `x86`; `Win32` is only the project-level platform name)

## Step status

| Step | File(s) | Status |
| --- | --- | --- |
| 1 | `HaloCEVR/Helpers/Objects.h` | done |
| 2 | `HaloCEVR/Helpers/Objects.cpp` | done |
| 3 | `HaloCEVR/Game.h`, `HaloCEVR/Game.cpp` | done |
| 4 | `HaloCEVR/InputHandler.cpp` | done |
| 5 | `HaloCEVR/WeaponHandler.cpp`, `HaloCEVR/WeaponHandler.h` | done |
| 6 | `HaloCEVR/WeaponHandler.cpp`, `HaloCEVR/WeaponHandler.h` | done |
| build | `HaloCEVR.sln` | passing after each completed step |

## Completed work

### Step 1 — `Helpers/Objects.h`

- `PlayerDatum::pad_0038` grown from `[216]` to `[456]` so the struct matches Halo's real
  `0x200`-byte player-table stride, with `static_assert(sizeof(PlayerDatum) == 0x200)`.
  This is what previously made `table.elements[1]` address memory `0xF0` bytes before the
  second player datum in multiplayer.
- `operator==` / `operator!=` for `HaloID` now take `const` references.
- Declared `Helpers::GetPlayerDatum(uint16_t index)`.

### Step 2 — `Helpers/Objects.cpp`

- Added `Helpers/Camera.h` and `<cstddef>` includes.
- Anonymous-namespace helpers: `InvalidID`, `LooksValid`, `DistanceSquaredXY`,
  `ResolvePlayerBiped` (validates the datum object id, the `BIPED` object type, and that
  `Unit.playerID` matches the datum's `playerID` while tolerating a not-yet-initialised value).
- `GetDynamicObject` hardened: null `elements` guard, `LooksValid` check, `>=` bounds against
  both `currentSize` and `maxElements`, and an `ObjectDatum::id` match before returning.
- New `GetPlayerDatum` walks the table with the engine-reported `elementSize` stride instead of
  C++ array indexing, and requires the stride to at least cover `objectID`.
- `GetLocalPlayerID` rewritten: scans the table for a datum whose `localID != 0xFFFF` (works for
  both a VR host at index 0 and a joined VR client at index 1+), then falls back to the nearest
  valid player biped to the engine camera during spawn / map transitions.
- Removed the "TODO: Test this in MP" comment from `GetLocalPlayer`.

### Step 3 — `Game.h` / `Game.cpp`

- Anonymous-namespace `IsMPPlayerTable()` (`currentSize > 1 || count > 1`).
- Anonymous-namespace `GetNetworkServerType()` resolving Halo's network role from the retail
  executable via SigScanner offset `RoomScaleServerType`
  (`0f bf 2d ?? ?? ?? ?? e8 ?? ?? ?? ?? 39 1d ?? ?? ?? ?? 75 05`), reading the `uint16_t` at
  `Address + 3`. Returns `0xFFFF` when the signature cannot be resolved.
- `Game::IsMultiplayerSession()` — true for joined client or local host, player table as fallback.
- `Game::IsJoinedMultiplayerClient()` — `GetNetworkServerType() == 1`, used by the Coop Evolved gate.
- `Game::GetWorldWeaponAim()` forwarder, needed because the fork previously only called
  `weaponHandler.GetWorldWeaponAim` from inside `Game.cpp`.

Deliberately not added: `ShouldUseMPRoomScaleNetworkServo` and every MP roomscale config.

### Step 4 — `InputHandler.cpp`

- Added `Helpers/Objects.h` and `<cmath>` includes.
- Anonymous-namespace helpers: `MP_MOVE_DEADZONE` (0.25), `IsValidHaloID`, `PI_F` / `TWO_PI_F`,
  `NormalizeRadians`, `ResolveMovementBiped`, `ApplyMPDigitalMoveInput`,
  `ApplyMPDirectBipedMovement`.
- `GetConfiguredMovementForward()` and `ApplyMultiplayerMovementBasis()` rotate the configured
  HMD/hand-relative stick into Halo's multiplayer command basis. The roomscale
  `SetMPRoomScaleManualWorldInput` side effect from upstream is not ported.
- `GetConfiguredMovementForward` understands this fork's negative `HandRelativeMovement` values
  (`-1` / `-2`), which upstream treats as HMD-relative. They mean the same hand-relative modes
  with Use/Reload combined.
- `UpdateInputs` now branches on `!bInVehicle && Game::instance.IsMultiplayerSession()`; the
  multiplayer branch applies basis rotation, digital quantization, and the direct
  `unit->run` / `unit->strafe` write. The existing single-player hand-relative block is unchanged.
- No `SendInput` was added. `ApplyMPDigitalMoveInput` only snaps the values that get written to
  `Controls` and to the biped, so nothing contradicts the commented-out `SendInput` calls at
  `InputHandler.cpp:233` and `:247` in this fork.
- `UpdateCamera` keeps its two-argument signature. Added the multiplayer network-aim block that
  drives Halo's hidden desktop aim from the tracked VR weapon, and normalized both the
  multiplayer and HMD yaw/pitch deltas through `NormalizeRadians`.
- Not ported: the armed-vehicle camera gate, `UpdateCameraForVehicles` changes, melee aim, and
  the single-player analog diagonal path.

### Step 5 — `WeaponHandler.cpp` / `WeaponHandler.h`

- Anonymous-namespace fire-guard helpers: `FireGuardDist2XY`, `FireGuardSameHaloID`,
  `FireGuardLooksValidHaloID`, `IsFiniteVisualAim`, `ReadTagPath`, `ReadVehicleTagPath`,
  `ResolveMPFireGuardLocalVRBiped`, `ResolveExactVehicleFireOwner`, and the
  `Begin` / `RestoreRemoteShotVisualAimOverride` pair.
- Ownership is resolved from live Halo object relationships only, never camera proximity:
  handheld `weapon -> BIPED`; vehicle `weapon -> VEHICLE` -> scan the object table for bipeds
  attached to that vehicle with `health > 0`, then require a *unique* match on one of three
  keys, in priority order — the exact equipped `unit->weapon` id, a `parentSeatIndex` shared
  with the weapon object, or, for Warthog-family vehicles (via `ReadVehicleTagPath`), the
  occupant in gunner seat 1 (`parentSeatIndex & 0xFF == 1`). A tie returns null, so a shot is
  never attributed to the wrong occupant. An exact match by biped id or by `Unit.playerID` is
  what accepts a shot as the local VR fire.
- Shots that cannot be resolved to the local biped are left completely vanilla, so remote players,
  including a Warthog gunner or passenger, keep their own aim.
- `RelocatePlayer` keeps the tracked-muzzle fire origin and gains the official-Coop-Evolved
  hitbox-accurate override (`position` / `aim` restored to the real values).
- `weaponHandler.h` gained only the temporary Coop trigger state and the two Coop method
  declarations.
- Excluded: `BeginVehicleMotionShotOverride`, `ShouldUseNativeVehicleProjectileVisuals`,
  `bStabilizeMPFireOrigin`, `Game::instance.weaponHapticsConfig.WeaponFired`, and
  `Begin` / `EndTemporaryFireRelocation`.

### Step 6 — Halo Coop Evolved compatibility

- `RuntimeTagReflexive` (`static_assert` on `0x0C`, requires the Win32 build) and the weapon trigger
  constants (`0x4FC` reflexive, `0x114` trigger size, `0x6E` projectiles per shot, `0xA0` projectile
  tag id, flag `0x2000`).
- The 27 official `*_coop_evolved` map name + CRC pairs (1.9.0, 1.10.0, 1.10.1) verified
  entry-for-entry against the upstream PR, plus the `CurrentMapHeader` SigScanner lookup
  (`81 3D ?? ?? ?? ?? ?? ?? ?? ?? 8B 3D`, operand read at `Address + 2`), `IsReadableMemory` /
  `IsWritableMemory`, `ReadFixedMapString`, `GetCoopMapScope`, and `ReadTagPath`.
- `GetCoopMapScope` validates the `head` magic, the map name and the CRC, so a rebuilt cache that
  keeps the same `_coop_evolved` filename reports `OtherMap`. Only `OfficialRelease` enables the
  compatibility path; `Unavailable` and `OtherMap` are both no-ops.
- `HandleCoopProjectileCompatibility` runs behind the joined-client gate, releases the trigger
  cache, then requires a local biped, an owned weapon tag, and an exact
  weapon/path + projectile/path pair (assault rifle, pistol, plasma pistol normal + charged bolt,
  needler, `mp_needler`).
- `RestoreCoopClientProjectile` in `PostFireWeapon` puts back the original trigger flags and
  projectiles-per-shot, and clears the saved pointers so stale state cannot be rewritten.
- Per decision, the hitbox-accurate fire origin applies to official Coop Evolved maps only. No
  `MultiplayerHitboxAccurateProjectiles` config is registered, and `UI/SettingsMenu.cpp` stays
  untouched. Coop Evolved compatibility is independent of `ManagedTexture9Compat`.

## Remaining

Nothing in the plan is left to implement. All six steps build clean in Release x86.

## Runtime verification still required

Cannot be checked in this environment; needs a real multiplayer session.

- Host a two-player LAN game (local biped at index 0) and join as a client (index 1+).
- Confirm the correct local player is resolved on both sides.
- Confirm movement direction for `HandRelativeMovement` values 0, 1, 2 and the negative
  combined-Use/Reload variants.
- Confirm remote players' shots are not relocated onto the local hands, including a Warthog
  gunner or passenger.
- Confirm no duplicate projectiles on an official Coop Evolved map, and that normal multiplayer
  fire origin is unchanged.
