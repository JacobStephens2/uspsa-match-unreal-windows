# Practical Range in Unreal Engine

**[Play it in your browser](https://range.stephens.page/unreal/)**, with a mouse and keyboard.

It is one of four versions of the same range, each in a different engine:
**[range.stephens.page](https://range.stephens.page)**.

A first-person practical-shooting game inspired by a **USPSA match**.

- **Stage 1 — "Field Course"**: a cold range. Engage USPSA paper targets
  (scored Alpha / Charlie / Delta) and steel poppers as fast and accurately
  as you can. There is a no-shoot (hostage) crowding one target — hit it and
  you eat a penalty. Nothing shoots back.
- **Stage 2**: the same, but an **armed gunman shoots back**. Use the barricades for cover and
  put him down, along with the remaining targets, before he does the same to you.

Both stages are scored the USPSA way: **Hit Factor = points ÷ time**.

---

## What's in here

Almost everything is **C++ and `.ini`**: the only binary assets are an empty level and one
plain material. The course of fire (floor,
lighting, targets, cover, and the gunman) is **built procedurally at runtime**
from Unreal's built-in `BasicShapes` meshes, which means you can play it from a
single empty level with no level design required.

```
Source/UspsaShooter/
  UspsaTypes.h            Scoring zones, stage state, FStageScore (hit-factor math)
  Player/
    UspsaCharacter.*      First-person pawn (move/look/fire/reload, health, death)
    UspsaPlayerController.*  Buzzer / next-stage / restart inputs
  Weapons/
    WeaponComponent.*     Hitscan pistol (ammo, reload, spread) used by player & enemy
  Targets/
    ShootableTarget.*     Base class + neutralization delegate
    PaperTarget.*         A/C/D zone scoring, requires two hits, no-shoot support
    SteelPopper.*         One-hit knockdown steel
  Enemy/
    GunmanEnemy.*         The Stage 2 antagonist (built from basic shapes)
    GunmanAIController.*  Navmesh-free AI: aims, strafes, holds range, fires on LOS
  Game/
    StageManager.*        Builds each stage, runs the shot timer, tallies score
    UspsaGameMode.*       Spawns the stage manager, owns restart/advance flow
    UspsaGameInstance.h   Persists the current stage across level reloads
  UI/
    UspsaHUD.*            Canvas HUD: crosshair, timer, score, hit factor, ammo, HP
Config/
  DefaultEngine.ini       Sets the global GameMode + GameInstance
  DefaultInput.ini        Classic input mappings (no InputAction assets needed)
  DefaultGame.ini         Cooks /Engine/BasicShapes for packaged builds
```

---

## Building

Needs **Unreal Engine 5.9** and its C++ tools (Visual Studio 2022 on Windows, Xcode on a Mac).
Open `UspsaShooter.uproject`, let the editor compile the module, and press **Play**. The stage
builds itself: floor, lights, targets and the gunman all spawn from code.

For the browser version, also install the engine's web module and Emscripten 6.0.10, then:

```sh
WASM_EMSDK_ROOT=<emsdk folder> ./build_web.sh     # writes Archive/Wasm
```

The web server has to send the headers listed in `Archive/Wasm/_headers`.

---

## Controls

| Input | Action |
|-------|--------|
| **W A S D** | Move |
| **Mouse** | Look |
| **Left Mouse** | Start, then fire (one shot a click); after a stage, go to the next one |
| **Right Mouse** | Aim down the sights: hold it, or click it to switch aiming on and off |
| **R** | Reload; after a stage, shoot it again |
| **Space** | Jump |
| **C** | Crouch |
| **Enter** | Start; after a stage, go to the next one |
| **N** | Go to the other stage |

Click to start and wait for the buzzer, which goes after a random delay. Clear every target to
get your hit factor.

---

## Scoring (USPSA, Major power factor)

| Hit | Points |
|-----|--------|
| Alpha (A) | +5 |
| Charlie (C) | +4 |
| Delta (D) | +2 |
| Steel / threat neutralized | +5 |
| Miss (mike) | −10 |
| No-shoot hit | −10 |

Paper targets need **two scoring hits** to go down. **Hit Factor = max(0, points) ÷ time**,
shown live and on the stage-clear banner. The gunman counts as a threat and
scores like steel when neutralized.

---

## Tuning knobs

Most gameplay values are `EditAnywhere` `UPROPERTY`s, tweakable in C++ defaults
or by making a Blueprint child:

- `UWeaponComponent`: `Damage`, `SpreadDegrees`, `TimeBetweenShots`, `MagSize`,
  `ReloadTime`, `Range`.
- `AGunmanAIController`: `PreferredRange`, `StrafeSpeed`, `AimInterpSpeed`,
  `AimToleranceDeg` (raise these to make him easier; lower to make him deadlier).
- `AGunmanEnemy`/`AUspsaCharacter`: `MaxHealth`.
- Stage layouts live in `StageManager::SpawnStageOne()` / `SpawnStageTwo()` —
  edit the coordinate arrays to redesign the courses of fire.
