# Multiplayer Update Plan (selective port of upstream PR #153)

Status: planned, not yet implemented.

Source: https://github.com/LivingFray/HaloCEVR/pull/153 (open, unmerged).
PR base SHA `66b511c0eb7ced20882de76aeab3e514df05bb1d` matches this fork's `upstream/master` head, so
the multiplayer code can be transplanted hunk by hunk instead of merged wholesale.

## Scope

Ported:

1. Multiplayer local-player resolution (`Helpers/Objects.cpp/.h`).
2. Projectile ownership isolation (`WeaponHandler::PreFireWeapon`).
3. Multiplayer movement basis and diagonal input (`InputHandler.cpp`).
4. Halo Coop Evolved duplicate-projectile compatibility (`WeaponHandler.cpp`).

Explicitly not ported:

- Joined-client multiplayer roomscale / body-following servo.
- Motion-controlled and first-person vehicle aiming or camera work.
- `ManagedTexture9Compat` and other rendering changes.
- HUD / radar indicators, hand-directed melee, scope magnification.
- Any new config or settings-menu entry.

No new files, so `HaloCEVR.vcxproj` needs no change. `Hooks::H_FireWeapon` already matches the
shape the PR expects, so `Hooking/Hooks.cpp` needs no change either.

## Resolved questions

- Coop Evolved compatibility does **not** depend on `ManagedTexture9Compat`. It only needs
  `SigScanner::UpdateOffset`, `Helpers::GetTypedAsset<Asset_Generic>`, tag-path reads, and temporary
  writes to weapon trigger fields.
- `BaseTable` already exposes `maxElements`, `elementSize`, and `count`, so the stride-aware
  `GetPlayerDatum` needs no table-layout changes.
- The fork has no `Game::GetWorldWeaponAim` forwarder (only direct `weaponHandler` calls), so one
  must be added.

## Decisions

- **No `SendInput`.** Drop `SetScanCodeHeld`, `ApplyMPDigitalMoveKeys`, and
  `ReleaseMPDigitalMoveKeys` entirely. The multiplayer path becomes basis rotation, snap to
  -1/0/1, then write `Controls.Left` / `Controls.Forwards` and `unit->run` / `unit->strafe`.
  This fork deliberately keeps `SendInput` commented out (`InputHandler.cpp:233`, `:247`).
- **Vehicle ownership in, vehicle aiming out.** Port `ResolveExactVehicleFireOwner` and
  `ReadVehicleTagPath`. Exclude `BeginVehicleMotionShotOverride`,
  `ShouldUseNativeVehicleProjectileVisuals` (Banshee/Scorpion), and the armed-vehicle camera gate
  in `UpdateCamera`.
- **No new config.** `ShouldUseHitboxAccurateProjectileMode` collapses to
  `mapScope == CoopMapScope::OfficialRelease`. `MultiplayerHitboxAccurateProjectiles` is not
  ported, and `UI/SettingsMenu.cpp` is untouched.
- **Roomscale fully out.** No `ShouldUseMPRoomScaleNetworkServo`, no
  `SetMPRoomScaleManualWorldInput`, no `Begin` / `EndTemporaryFireRelocation`, no MP roomscale
  configs. `InputHandler::UpdateCamera` keeps its existing two-argument signature.
- **Also out:** `bStabilizeMPFireOrigin` (HMD playspace-XY fire-origin stripping, so normal
  multiplayer keeps today's behaviour and there is no regression), the single-player analog
  diagonal path, melee aim, and `weaponHapticsConfig.WeaponFired`.

## Implementation order

1. `HaloCEVR/Helpers/Objects.h`
   - `PlayerDatum::pad_0038` from `[216]` to `[456]`, plus
     `static_assert(sizeof(PlayerDatum) == 0x200)`.
   - `const`-qualify the `HaloID` `operator==` / `operator!=` overloads.
   - Declare `Helpers::GetPlayerDatum(uint16_t index)`.
2. `HaloCEVR/Helpers/Objects.cpp`
   - Include `Helpers/Camera.h` and `<cstddef>`.
   - Anonymous-namespace `LooksValid`, `DistanceSquaredXY`, `ResolvePlayerBiped`.
   - Harden `GetDynamicObject`: `>=` bounds against `currentSize` and `maxElements`, and verify
     `datum.id` matches the requested id.
   - Add engine-stride `GetPlayerDatum` using `table.elementSize`.
   - Rewrite `GetLocalPlayerID`: scan for `localID != 0xFFFF` and resolve the biped, then fall back
     to the nearest valid biped to the camera during spawn / map transitions.
   - Remove the multiplayer TODO from `GetLocalPlayer`.
   - Checkpoint build.
3. `HaloCEVR/Game.h`, `HaloCEVR/Game.cpp`
   - Anonymous-namespace `IsMPPlayerTable()` and `GetNetworkServerType()` using SigScanner offset
     `RoomScaleServerType`
     (`0f bf 2d ?? ?? ?? ?? e8 ?? ?? ?? ?? 39 1d ?? ?? ?? ?? 75 05`).
   - Add `IsMultiplayerSession()`, `IsJoinedMultiplayerClient()`, and the `GetWorldWeaponAim()`
     forwarder.
4. `HaloCEVR/InputHandler.cpp`
   - `GetConfiguredMovementForward()` and `ApplyMultiplayerMovementBasis()` with no roomscale side
     effects.
   - `ResolveMovementBiped()` and `ApplyMPDirectBipedMovement()`.
   - Multiplayer versus solo branch in `UpdateInputs` gated on `IsMultiplayerSession()`.
   - Multiplayer weapon-aim yaw/pitch block in `UpdateCamera`, with `NormalizeRadians`.
   - Checkpoint build.
5. `HaloCEVR/WeaponHandler.cpp`, `HaloCEVR/WeaponHandler.h`
   - Rewrite ownership resolution in `PreFireWeapon`: biped versus vehicle parent, exact biped and
     player-ID match against the local biped, `ResolveMPFireGuardLocalVRBiped` fallback, and
     `Begin` / `RestoreRemoteShotVisualAimOverride` with an early-out for remote shots.
   - `RelocatePlayer` gains the official-Coop hitbox-accurate override.
   - Checkpoint build.
6. `HaloCEVR/WeaponHandler.cpp`, `HaloCEVR/WeaponHandler.h`
   - Coop Evolved compatibility: `RuntimeTagReflexive`, trigger constants (`0x4FC`, `0x114`,
      `0x6E`, `0xA0`, flag `0x2000`), the 27 official `*_coop_evolved` name-plus-CRC pairs,
     `CurrentMapHeader` SigScanner lookup, `IsReadableMemory` / `IsWritableMemory`,
     `HandleCoopProjectileCompatibility` behind the joined-client gate, and
     `RestoreCoopClientProjectile` in `PostFireWeapon`.
   - Final build.

## Verification

- `msbuild HaloCEVR.sln /p:Configuration=Release /p:Platform=x86` after each checkpoint.
- Runtime checks: host a two-player LAN game (local biped at index 0) and join as a client
  (index 1+). Confirm the correct local player is resolved, movement direction is right for
  `HandRelativeMovement` values 0, 1, and 2, remote players' shots are not relocated onto the local
  hands, and no duplicate projectiles appear on an official Coop Evolved map.
