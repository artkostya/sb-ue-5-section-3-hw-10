# Section 3. Practical Assignment 10.5

Guard shooting runs through the Gameplay Ability System. The player keeps a health attribute and a bar above the head. `GA_Shoot` fires the shot. `GE_Damage` changes health, `GCN_Shoot` plays the muzzle flash and the shot sound, and `GE_ShootCooldown` spaces the shots. The behavior tree still draws the rifle, aims, and holsters it. The project is Unreal Engine 5.4. The `GameplayAbilities` plugin is enabled, and the `HW_10` module depends on it.

## Setup

`Ability.Shoot`, `Cooldown.Shoot`, and `GameplayCue.Weapon.Shoot` are in `Config/DefaultGameplayTags.ini`.

`Config/DefaultEngine.ini` registers the cue folder:

```ini
[/Script/GameplayAbilities.AbilitySystemGlobals]
+GameplayCueNotifyPaths=/Game/HW_10/GAS/Cues
```

The startup map is `Content/ThirdPerson/Maps/ThirdPersonMap`. `BP_ThirdPersonGameMode` in `Content/ThirdPerson/Blueprints/` uses `BP_ThirdPersonCharacter` as the default pawn.

GAS assets live under `Content/HW_10/GAS/`:

- `Abilities/GA_Shoot`
- `Effects/GE_Damage`
- `Effects/GE_ShootCooldown`
- `Cues/GCN_Shoot`
- `Attributes/DT_PlayerAttributes`

`BPC_HealthComponent` is in `Content/HW_10/Characters/Components/`. `WBP_HealthBar` is in `Content/HW_10/UI/`. The flash is `Content/HW_10/Effects/NS_MuzzleFlash`. The shot sound is `Content/HW_10/Audio/MS_Shoot`.

## Player health

`UPlayerAttributeSet` is in `Source/HW_10/`. It holds `Health` and `MaxHealth`, both `FGameplayAttributeData`. `GE_Damage` is the effect that changes `Health`. The health bar reads that value.

`PreAttributeBaseChange` and `PreAttributeChange` clamp `Health` to `0..MaxHealth` before the value is written. Both run only when that value is about to change.

`PostGameplayEffectExecute` runs after an effect. When the changed attribute is `Health` and the new value is `0`, the set broadcasts `OnHealthDepleted` once. `bOutOfHealth` then blocks a second broadcast while health stays at `0`.

`GetPlayerAttributeSet` returns the set from an actor's Ability System. `BP_ThirdPersonCharacter` uses it to subscribe to `OnHealthDepleted`.

`DT_PlayerAttributes` is an `AttributeMetaData` table. The row names are `PlayerAttributeSet.Health` and `PlayerAttributeSet.MaxHealth`. Both rows use Base Value `100`.

On `BP_ThirdPersonCharacter`, the `AbilitySystem` component lists `PlayerAttributeSet` and `DT_PlayerAttributes` in Default Starting Data. The component sits on the character, so it initializes owner and avatar itself. `BeginPlay` binds `HandleHealthDepleted` to `OnHealthDepleted`.

`BPC_HealthComponent` is the read facade on the same character. `GetHealth` and `GetMaxHealth` take the owner's Ability System and read the two attributes with `Get Float Attribute`. The widget reads health through this facade.

`WC_HealthBar` is the widget component above the head. Its widget class is `WBP_HealthBar`. `Get_HealthBar_Percent` gets `BPC_HealthComponent` from the owning pawn, reads health and max health, and maps that range onto `0..1` with `Map Range Clamped`. The progress bar binds its percent to that function. A missing facade returns `0`.

`HandleHealthDepleted` runs when health reaches `0`. It hides `WC_HealthBar`, unregisters the character from sight, stops movement, and enables ragdoll on the mesh.

## Guard

`BP_Guard` is in `Content/HW_10/AI/Guard/`. Its controller is `AIC_Guard`, the anim blueprint is `ABP_Guard`, and the body mesh is `SKM_Manny`. `WeaponMesh` uses `SM_M4_Rifle_01`.

The guard has its own `AbilitySystem`. That component holds `GA_Shoot` and the shoot cooldown. Health attributes stay on the player. `BeginPlay` calls `Give Ability` for `GA_Shoot`.

The rifle rests on `clavicle_r` during patrol. `BTTask_DrawWeapon` plays `AM_EquipRifle`. The notify `AN_EquipRifle` calls `AttachWeapon` and moves the mesh to `weapon_r`. If the player is lost while the draw montage is still playing, the task stops that montage. `BTTask_HolsterWeapon` stops `AM_RifleCombat` and attaches the rifle back to `clavicle_r`, using `HolsterLocation` and `HolsterRotation`.

`BB_Guard` stores `PlayerDetected`. `AIC_Guard` sets that key from sight and focuses the player while the key is set.

`BT_Guard` is a selector with two branches:

| Branch | Condition | Tasks |
|---|---|---|
| Combat | `PlayerDetected is Set` | `BTTask_DrawWeapon`, then a loop of `BTTask_Shoot` |
| Patrol | `PlayerDetected is Not Set` | `BTTask_HolsterWeapon`, `BTTask_FindRandomLocation`, `Move To`, `Wait` |

The sight decorators use Abort Mode `Both`, so a change of `PlayerDetected` leaves the current branch.

`BTTask_Shoot` takes the controlled pawn's Ability System and calls `Try Activate Ability By Class` for `GA_Shoot`. One successful activation finishes the task. If `Cooldown.Shoot` is already on the guard, the task waits with `Wait Gameplay Tag Remove` and tries again. `Receive Abort` cancels that wait when combat ends early. The `0.75` second gap is the duration of `GE_ShootCooldown`.

## GA_Shoot

`GA_Shoot` is a `Gameplay Ability` in `Content/HW_10/GAS/Abilities/`.

Class defaults:

- Instancing Policy is `Instanced Per Actor`.
- Net Execution Policy is `Local Only`.
- Ability Tags contain `Ability.Shoot`.
- `MuzzleSocket` is `Muzzle`.
- Cooldown Gameplay Effect Class is `GE_ShootCooldown`.

`ActivateAbility` runs in this order:

1. `Commit Ability` checks the cooldown and, on success, applies `GE_ShootCooldown`. A failed commit calls `End Ability`, so the shot stays idle while `Cooldown.Shoot` is on the guard.
2. The avatar is cast to `BP_Guard`. If `WeaponMesh` has the `Muzzle` socket, the trace starts there. Otherwise it starts at the eyes and uses the actor forward vector. `TraceStart` and `TraceDirection` store that pair.
3. `Line Trace By Channel` runs `5000` units on the Visibility channel.
4. `AM_RifleCombat` plays on the guard. If that montage is already playing, the graph jumps to the `ContinueShot` section instead of restarting it.
5. `Execute Gameplay Cue With Params` sends `GameplayCue.Weapon.Shoot`. The flash and the sound play on a miss as well.
6. When the hit actor has an Ability System, the graph builds target data from the hit and applies `GE_Damage`. A miss or a wall skips the effect.
7. `End Ability` closes the shot.

## Damage, cooldown, and cue

`GE_Damage` is an instant `Gameplay Effect`. It has one modifier: attribute `PlayerAttributeSet.Health`, operation `Add`, magnitude a Scalable Float of `-25`. The muzzle flash stays on the shot cue.

`GE_ShootCooldown` has a duration of `0.75` seconds and grants `Cooldown.Shoot`. `Commit Ability` on `GA_Shoot` applies it to the guard. While the tag is present, `Try Activate Ability By Class` fails.

`GCN_Shoot` is a `GameplayCueNotify_Static` with the tag `GameplayCue.Weapon.Shoot`. `On Execute` spawns `NS_MuzzleFlash` and plays `MS_Shoot` at the location and rotation passed in by `GA_Shoot`. Health changes only through `GE_Damage`.

## Verification

1. Open `HW_10.uproject` in Unreal Engine 5.4 and press Play on `ThirdPersonMap`.
2. The bar above the player starts full. `showdebug abilitysystem` shows `Health` `100` and `MaxHealth` `100`.
3. Walk into the guard's sight. The guard draws the rifle, aims, and fires. Each hit lowers the bar by `25`. The muzzle flash and the shot sound play. A miss still plays them and leaves the bar where it is.
4. Between shots the same debug view shows `Cooldown.Shoot` on the guard for about `0.75` seconds.
5. Leave the guard's sight. The rifle returns to the back and the guard patrols.
6. Stay in sight until health reaches `0`. The bar hides, movement stops, and the mesh becomes a ragdoll. Health stays at `0`.
