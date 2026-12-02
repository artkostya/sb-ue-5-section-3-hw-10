# Section 3. Practical Assignments 10.5 and 11.5

This project contains two finished assignments. Both run in the same map. The project is Unreal Engine 5.4. The `GameplayAbilities` plugin is enabled, and the `HW_10` module depends on it.

Assignment 10.5 is guard shooting through the Gameplay Ability System. The player keeps a health attribute and a bar above the head. `GA_Shoot` fires the shot. `GE_Damage` changes health, `GCN_Shoot` plays the muzzle flash and the shot sound, and `GE_ShootCooldown` spaces the shots. The behavior tree draws the rifle, aims, and holsters it.

Assignment 11.5 puts the player and the guards on one character parent and one rifle. The player draws that rifle, spends a magazine, and reloads from spare rounds. At health `0` the character ragdolls. A guard is destroyed after `3` seconds. The player is destroyed by the game mode and spawned again at `PlayerStart`. Two spawners on the startup map keep a normal guard and a faster red guard.

| Assignment | What it adds |
|---|---|
| 10.5 | Health attribute and bar, `GA_Shoot`, `GE_Damage`, `GCN_Shoot`, `GE_ShootCooldown`, guard behavior tree |
| 11.5 | Shared character parent, player rifle and magazine, death and respawn, red guard, bot spawners |

## Setup

`Ability.Shoot`, `Cooldown.Shoot`, and `GameplayCue.Weapon.Shoot` are in `Config/DefaultGameplayTags.ini`.

`Config/DefaultEngine.ini` registers the cue folder:

```ini
[/Script/GameplayAbilities.AbilitySystemGlobals]
+GameplayCueNotifyPaths=/Game/HW_10/GAS/Cues
```

The startup map is `Content/ThirdPerson/Maps/ThirdPersonMap`. `BP_ThirdPersonGameMode` in `Content/ThirdPerson/Blueprints/` uses `BP_ThirdPersonCharacter` as the default pawn.

`Character` is the engine parent. `BP_BaseCharacter` sits under it in `Content/HW_10/Characters/`. `BP_BaseNpcCharacter` and `BP_BasePlayerCharacter` inherit the base. `BP_ThirdPersonCharacter` inherits the player. `BP_Guard` in `Content/HW_10/AI/Guard/` inherits the NPC. `BP_GuardRed` inherits the guard.

GAS assets live under `Content/HW_10/GAS/`:

- `Abilities/GA_Shoot`
- `Effects/GE_Damage`
- `Effects/GE_ShootCooldown`
- `Cues/GCN_Shoot`
- `Attributes/DT_PlayerAttributes`

`BPC_HealthComponent` is in `Content/HW_10/Characters/Components/`. `WBP_HealthBar` is in `Content/HW_10/UI/`. The rifle is `Content/HW_10/Weapons/SKM_Rifle`. Its skeleton `SKM_Rifle_Skeleton` has the socket `Muzzle`. `SK_Mannequin` has `HandGrip_R`. The flash is `Content/HW_10/Effects/NS_MuzzleFlash`. The shot sound is `Content/HW_10/Audio/MS_Shoot`.

`E_WeaponPose` is in `Content/HW_10/Characters/`. Its values are `Holstered`, `Equipping`, `Ready`, and `Reloading`.

Input actions live in `Content/ThirdPerson/Input/Actions/`. `Content/ThirdPerson/Input/IMC_Default` maps them:

| Action | Key |
|---|---|
| `IA_Move`, `IA_Look`, `IA_Jump` | existing move, look, and jump |
| `IA_Equip` | `1` |
| `IA_Fire` | left mouse button |
| `IA_Reload` | `R` |

## Characters

`BP_BaseCharacter` holds the shared setup.

Components:

- `AbilitySystem` lists `PlayerAttributeSet` and `DT_PlayerAttributes` in Default Starting Data. The component initializes owner and avatar itself.
- `BPC_HealthComponent` reads health and does not change it.
- `WC_HealthBar` uses `WBP_HealthBar`. It is attached above the capsule, relative location Z `110`.
- `AIPerceptionStimuliSource` registers the character for sight.
- `WeaponMesh` is a skeletal mesh, `SKM_Rifle`, attached to `CharacterMesh0` on `clavicle_r`. Collision profile is `NoCollision`. In the hand, `AttachWeapon` moves it to `HandGrip_R` with location and rotation `0, 0, 0`.

Ammo lives on the base. `MaxAmmo` of `-1` means a shot does not spend a round.

| Variable | Base, NPC, and guard | Player | Role |
|---|---|---|---|
| `Ammo` | `0` | `10` | Rounds in the magazine. |
| `MaxAmmo` | `-1` | `10` | Magazine size. `-1` skips spending and reloading. |
| `SpareAmmo` | `0` | `30` | Rounds outside the magazine. Reload spends them. |

`BP_BasePlayerCharacter` adds `WeaponPose` (`E_WeaponPose`, default `Holstered`) and `bIdleHandoff` (bool, default `false`). `CameraBoom` has arm length `400` and Use Pawn Control Rotation. `FollowCamera` uses the `SpringEndpoint` socket and pawn control rotation. `BeginPlay` calls the parent, then adds `IMC_Default`. The controller cast's failure pin stays unconnected.

`BP_ThirdPersonCharacter` keeps `SKM_Manny_Simple` and `ABP_Manny`. `ABP_Manny` plays `DefaultSlot` through a layered blend from `spine_01`, so a weapon montage leaves the legs on locomotion.

`BeginPlay` on the base runs in this order:

1. Parent `BeginPlay`.
2. `Get Player Attribute Set`, then `Bind Event to On Health Depleted` for `HandleHealthDepleted`.
3. Cast the health-bar widget to `WBP_HealthBar` and set its `OwnerActor` from the widget owner. `CastFailed` stays unconnected.
4. `Give Ability` for `GA_Shoot`. Level is `0`. Input ID is `-1`.

`Tick` calls the parent, then aims `WC_HealthBar` at the player camera.

`AttachWeapon` attaches `WeaponMesh` to a socket on the body mesh with `Snap to Target`, then writes the relative location and rotation. It returns `bResult` from the attach.

## Health

`UPlayerAttributeSet` is in `Source/HW_10/`. It holds `Health` and `MaxHealth`, both `FGameplayAttributeData`. The name stays `PlayerAttributeSet`. Every character that inherits the base uses this set. `GE_Damage` is the effect that changes `Health`.

`PreAttributeBaseChange` and `PreAttributeChange` clamp `Health` to `0..MaxHealth` before the value is written. Both run only when that value is about to change.

`PostGameplayEffectExecute` runs after an effect. When the changed attribute is `Health` and the new value is `0`, the set broadcasts `OnHealthDepleted` once. `bOutOfHealth` then blocks a second broadcast while health stays at `0`.

`GetPlayerAttributeSet` returns the set from an actor's Ability System.

`DT_PlayerAttributes` is an `AttributeMetaData` table. The row names are `PlayerAttributeSet.Health` and `PlayerAttributeSet.MaxHealth`. Both rows use Base Value `100`.

`GetHealth` and `GetMaxHealth` on `BPC_HealthComponent` read the two attributes with `Get Float Attribute`.

`Get_HealthBar_Percent` on `WBP_HealthBar` reads `OwnerActor`. `Is Valid` is false, or the health component is missing: the function returns `0`. Otherwise `Map Range Clamped` maps health and max health onto `0..1`. The progress bar binds its percent to that function.

`HandleHealthDepleted` is a sequence:

1. `then_0` unregisters the character from `AISense_Sight`. That pin does not continue.
2. `then_1` calls `HandleDeathPresentation`, stores `Get Controller` in `CachedController`, and calls `OnDied`. `DeadCharaster` is self. `OwningController` is `CachedController`.
3. `then_2` waits `0.2` seconds, then hides `WC_HealthBar`.

`HandleDeathPresentation` on the base runs in this order:

1. `Stop Movement Immediately`, then `Disable Movement`.
2. `Set Ignore Move Input` with `bNewMoveInput` true. The controller pin is `Get Controller`.
3. `Set Collision Enabled` on the capsule, `New Type` `NoCollision`.
4. `Set Collision Profile Name` on the mesh, profile `Ragdoll`, then `Set All Bodies Simulate Physics` with simulate on.

`BP_ThirdPersonCharacter` overrides `HandleDeathPresentation`. It calls the parent, then sets `bDoCollisionTest` on `CameraBoom` to false.

## Guard

`BP_Guard` uses controller `AIC_Guard`, anim blueprint `ABP_Guard`, and body mesh `SKM_Manny`. `MaxWalkSpeed` is `150`. The rifle and `GA_Shoot` come from the base. `BeginPlay` calls the parent.

The rifle rests on `clavicle_r` during patrol. `BTTask_DrawWeapon` plays `AM_EquipRifle`. The notify `AN_EquipRifle` calls `AttachWeapon` and moves the mesh to `HandGrip_R` with a zero offset. If the player is lost while the draw montage is still playing, the task stops that montage. `BTTask_HolsterWeapon` stops `AM_RifleCombat` and attaches the rifle back to `clavicle_r`, using `HolsterLocation` and `HolsterRotation`.

`BB_Guard` stores `PlayerDetected`. `AIC_Guard` sets that key from sight and focuses the player while the key is set.

`BT_Guard` is a selector with two branches:

| Branch | Condition | Tasks |
|---|---|---|
| Combat | `PlayerDetected is Set` | `BTTask_DrawWeapon`, then a loop of `BTTask_Shoot` |
| Patrol | `PlayerDetected is Not Set` | `BTTask_HolsterWeapon`, `BTTask_FindRandomLocation`, `Move To`, `Wait` |

The sight decorators use Abort Mode `Both`, so a change of `PlayerDetected` leaves the current branch.

`BTTask_Shoot` takes the controlled pawn's Ability System and calls `Try Activate Ability By Class` for `GA_Shoot`. One successful activation finishes the task. If `Cooldown.Shoot` is already on the guard, the task waits with `Wait Gameplay Tag Remove` and tries again. `Receive Abort` cancels that wait when combat ends early. The `0.75` second gap is the duration of `GE_ShootCooldown`.

## Player rifle

`IA_Equip`, `IA_Fire`, and `IA_Reload` are on `BP_BasePlayerCharacter`. The rifle starts on the back, pose `Holstered`.

`1` (`IA_Equip`, `Triggered`):

1. The branch condition is true when `WeaponPose` is not `Holstered`.
2. That pin calls `HolsterRifle`.
3. The else pin sets `WeaponPose` to `Equipping` and plays `AM_EquipRifle`.
4. `On Blend Out` sets `bIdleHandoff`, sets `WeaponPose` to `Ready`, and plays the looping `AM_RifleIdle`. Playing the idle stops the equip montage, so this handoff arrives as `On Interrupted` and `On Completed` does not fire.
5. `On Interrupted` while the pose is already `Holstered` only clears `bIdleHandoff`.
6. `On Interrupted` during the handoff clears `bIdleHandoff` and does not holster. The else pin sets `Holstered` and attaches the rifle to the back.

`HolsterRifle` sets `WeaponPose` to `Holstered`, clears `bIdleHandoff`, and blends out the reload, fire, idle, and equip montages. Blend out time is `0.45` seconds. The caller then waits `0.45` seconds and calls `AttachWeapon` on `clavicle_r`. `AM_EquipRifle` and `AM_RifleIdle` use a blend of `0.35` seconds. `AM_RifleIdle` loops.

Left mouse (`IA_Fire`, `Triggered`) calls `CanFire`. `CanFire` is true when `WeaponPose` is `Ready` and `HasAmmo` is true. The true pin calls `Try Activate Ability By Class` for `GA_Shoot`. The false pin stays unconnected.

`R` (`IA_Reload`, `Triggered`) calls `CanReload`, then a branch. The condition is `WeaponPose` `Ready` and `CanReload`. The true pin sets `Reloading`, stops `AM_RifleCombat`, and plays `AM_ReloadRifle`. `On Completed` calls `ReloadAmmo` and sets `Ready`. `On Interrupted` sets `Ready` only while the pose is still `Reloading`. The else pin stays unconnected.

`Tick` calls the parent, then `ApplyAimFacing`, then `EnsureRifleIdle`.

`ApplyAimFacing` treats `Ready` and `Reloading` as aiming. Aiming turns `bOrientRotationToMovement` off and `bUseControllerRotationYaw` on. Any other pose does the opposite.

`EnsureRifleIdle` plays `AM_RifleIdle` when the pose is `Ready` and the combat, reload, and idle montages are all stopped. The false pin stays unconnected.

Ammo functions on the base:

1. `HasAmmo` is true when `MaxAmmo` is `-1` or `Ammo` is above `0`.
2. `SpendAmmo` returns immediately when `MaxAmmo` is `-1`. The true pin stays unconnected. Otherwise it subtracts `1` and clamps at `0`.
3. `CanReload` is true when `Ammo` is below `MaxAmmo` and `SpareAmmo` is above `0`. `MaxAmmo` of `-1` makes this false.
4. `ReloadAmmo` returns immediately when `MaxAmmo` is `-1`, the magazine has no free space, or `SpareAmmo` is `0`. Those true pins stay unconnected. Otherwise it moves the smaller of the free space and `SpareAmmo` into `Ammo` and subtracts that count from `SpareAmmo`.

## GA_Shoot

`GA_Shoot` is a `Gameplay Ability` in `Content/HW_10/GAS/Abilities/`.

Class defaults:

- Instancing Policy is `Instanced Per Actor`.
- Net Execution Policy is `Local Only`.
- Ability Tags contain `Ability.Shoot`.
- `MuzzleSocket` is `Muzzle`.
- Cooldown Gameplay Effect Class is `GE_ShootCooldown`.

`ActivateAbility` runs in this order:

1. The avatar is cast to `BP_BaseCharacter`. `CastFailed` calls `End Ability`.
2. `HasAmmo` is read from that character. A false result calls `End Ability`, so an empty magazine does not commit `GE_ShootCooldown`.
3. `Commit Ability` applies `GE_ShootCooldown` on success. A failed commit calls `End Ability`.
4. `SpendAmmo` runs on the same character. `MaxAmmo` of `-1` leaves `Ammo` unchanged.
5. The avatar is cast to `BP_BaseCharacter` again and stored in `GuardAvatar`. `CastFailed` calls `End Ability`.
6. If `WeaponMesh` has the `Muzzle` socket, `TraceStart` is that socket and `TraceDirection` is the actor forward vector with Z cleared, then normalized. Otherwise `TraceStart` is the eye location and `TraceDirection` is the forward vector of the eye rotation.
7. `Line Trace By Channel` runs `5000` units on the Visibility channel. The avatar is in `Actors to Ignore`.
8. `AM_RifleCombat` plays on the mesh. The section is `Fire`. If that montage is already playing, the graph jumps to `Fire` instead of restarting it.
9. `Execute Gameplay Cue With Params` sends `GameplayCue.Weapon.Shoot`. The flash and the sound play on a miss as well.
10. When the hit actor has an Ability System, the graph builds target data from the hit and applies `GE_Damage`. `Is Not Valid` skips the effect and still continues the shot.
11. `End Ability` closes the shot.

## Damage, cooldown, and cue

`GE_Damage` is an instant `Gameplay Effect`. It has one modifier: attribute `PlayerAttributeSet.Health`, operation `Add`, magnitude a Scalable Float of `-25`. The muzzle flash stays on the shot cue.

`GE_ShootCooldown` has a duration of `0.75` seconds and grants `Cooldown.Shoot`. `Commit Ability` on `GA_Shoot` applies it to the character who fired. While the tag is present, `Try Activate Ability By Class` fails.

`GCN_Shoot` is a `GameplayCueNotify_Static` with the tag `GameplayCue.Weapon.Shoot`. `On Execute` spawns `NS_MuzzleFlash` and plays `MS_Shoot` at the location and rotation passed in by `GA_Shoot`. Health changes only through `GE_Damage`.

## Death and respawn

`OnDied` on `BP_BaseCharacter` carries `DeadCharaster` and `OwningController`. `HandleHealthDepleted` is what calls it.

`BP_BaseNpcCharacter` binds `OnDied` to `DestroyAfterDeath` after the parent `BeginPlay`. That event unbinds `OnDied`, waits `3` seconds, and destroys the NPC.

`BP_ThirdPersonGameMode` overrides `OnRestartPlayer`:

1. Parent `OnRestartPlayer`.
2. `Set Ignore Move Input` on `NewPlayer`, with `bNewMoveInput` false.
3. `Get Controlled Pawn`, then cast to `BP_BaseCharacter`. `CastFailed` stays unconnected.
4. Bind that character's `OnDied` to `HandlePlayerDied`.

`HandlePlayerDied` runs in this order:

1. Unbind `OnDied` on `DeadCharaster`.
2. `Is Valid` on `OwningController`. `Is Not Valid` stays unconnected.
3. `UnPossess` that controller.
4. Cast it to `PlayerController`. `CastFailed` stays unconnected.
5. `Set View Target with Blend`. `New View Target` is `DeadCharaster`. `Blend Time` is `0`.
6. `Delay` of `3` seconds.
7. `Destroy Actor` on `DeadCharaster`.
8. `Restart Player` with `OwningController`.

`RestartPlayer` spawns the default pawn at the current `PlayerStart` and runs `OnRestartPlayer` again. The new pawn starts from the class defaults: health `100`, `Ammo` `10`, `MaxAmmo` `10`, `SpareAmmo` `30`.

## Red guard

`BP_GuardRed` is in `Content/HW_10/AI/Guard/`. Its parent is `BP_Guard`. The construction script sets `MaxWalkSpeed` to `225` and assigns `MI_GuardRed_01` and `MI_GuardRed_02` on the body. Those instances set the `Tint` parameter to red. Walk, shooting, health, and `BT_Guard` stay on the parent.

## Bot spawner

`BP_BotSpawner` is in `Content/HW_10/AI/`. `SpawnBox` is a box, extent `300`, `300`, `40`, collision `NoCollision`. `SpawnArrow` and `SpawnIcon` are attached to the box. All three are hidden in game.

| Variable | Default | Role |
|---|---|---|
| `SpawnDelay` | `5` | Seconds between spawn attempts. Instance editable. |
| `MaxBots` | `3` | Live bots this spawner may hold. Instance editable. |
| `BotClasses` | empty | Classes passed to spawn. Instance editable. |
| `SpawnedBots` | empty | Bots still counted as alive. |

`BeginPlay` starts a looping timer. The function is `TrySpawnBot`. The time is `SpawnDelay`. The first attempt waits that long.

`TrySpawnBot`:

1. `BotClasses` empty: the true pin stays unconnected.
2. `SpawnedBots` length is greater than or equal to `MaxBots`: the true pin stays unconnected.
3. Otherwise the point is `Random Point in Bounding Box` on `SpawnBox`. Rotation comes from `SpawnArrow`. `Spawn Actor from Class` uses a random `BotClasses` entry and `Adjust If Possible, But Always Spawn`.
4. `Is Valid` on the spawned actor. `Is Not Valid` stays unconnected.
5. Cast to `BP_BaseCharacter`. `CastFailed` stays unconnected.
6. Add that character to `SpawnedBots` and bind `OnDied` to `HandleBotDied`.

`HandleBotDied` unbinds `OnDied` and removes `DeadCharaster` from `SpawnedBots`. `OwningController` stays unconnected. The slot is free at death. The corpse remains until `DestroyAfterDeath`.

`ThirdPersonMap` has two of these actors. `Spawner_Guard` lists `BP_Guard`. `Spawner_GuardRed` lists `BP_GuardRed`. Each keeps the class defaults `SpawnDelay` `5` and `MaxBots` `3`. No guard is placed by hand.

## Verification

1. Open `HW_10.uproject` in Unreal Engine 5.4 and press Play on `ThirdPersonMap`.
2. Walk, look, and jump. The rifle is on the player's back. The bar above the player starts full. `showdebug abilitysystem` shows `Health` `100` and `MaxHealth` `100`.
3. Press `1`. The rifle moves to the hand and the idle pose loops. Press `1` again. After `0.45` seconds the rifle is on the back.
4. Press `1`, then the left mouse button. Each shot spends one round from `Ammo` `10` and plays the muzzle flash and the shot sound. A miss still plays them. The 11th click does not fire and does not start `Cooldown.Shoot`.
5. Press `R` with spare rounds left. `AM_ReloadRifle` plays, fire does nothing until it finishes, and `ReloadAmmo` fills the magazine from `SpareAmmo` up to `10`. A reload with `SpareAmmo` at `0` does nothing.
6. Wait for the spawners. A guard and a red guard appear, up to `3` of each. The red guard's `MaxWalkSpeed` is `225`. The other guard's is `150`. Both show a full bar.
7. Walk into a guard's sight. The guard draws the rifle, aims, and fires. Each hit lowers the bar by `25`. The guard never spends `Ammo`. Between shots the debug view shows `Cooldown.Shoot` for about `0.75` seconds.
8. Leave the guard's sight. The rifle returns to the back and the guard patrols.
9. Stay in sight until health reaches `0`. The bar hides, movement stops, and the mesh becomes a ragdoll. After `3` seconds the pawn is destroyed and a new one appears at `PlayerStart` with health `100` and `Ammo` `10`.
10. Drop a guard to health `0`. The spawner frees the slot at death. The corpse disappears after `3` seconds, and another bot of the same class can spawn on the `5` second timer while that spawner is under `3` live bots.
