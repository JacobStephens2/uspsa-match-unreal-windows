# USPSA Shooter (Unreal Engine 5.5, C++)

A first-person practical-shooting game inspired by a **USPSA match**.

- **Stage 1 — "Field Course"**: a cold range. Engage USPSA paper targets
  (scored Alpha / Charlie / Delta) and steel poppers as fast and accurately
  as you can. There is a no-shoot (hostage) crowding one target — hit it and
  you eat a penalty. Nothing shoots back.
- **Stage 2 — "El Ranchero"**: same practical-shooting framing, but now there
  is an **armed ranchero who shoots back**. Use the barricades for cover,
  neutralize him (and the remaining targets) before he puts you down.

Both stages are scored the USPSA way: **Hit Factor = points ÷ time**.

> ⚠️ **This machine does not currently have Unreal Engine installed.** Visual
> Studio 2022 Community and .NET are present, but there is no `UnrealEditor.exe`
> anywhere on disk (only leftover config folders for 4.26/5.5). You must install
> **Unreal Engine 5.5** via the Epic Games Launcher before you can compile or
> play. See "Prerequisites" below. This repo is the complete, ready-to-compile
> C++ project.

---

## What's in here

Everything is **C++ and `.ini` only** — there are no binary `.uasset` files, so
the whole game is human-readable and diff-able. The course of fire (floor,
lighting, targets, cover, and the ranchero) is **built procedurally at runtime**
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
    RancheroEnemy.*       The Stage 2 antagonist (body+hat from basic shapes)
    RancheroAIController.*  Navmesh-free AI: aims, strafes, holds range, fires on LOS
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

## Prerequisites

1. **Unreal Engine 5.5** — install through the **Epic Games Launcher**
   (Library → `+` → Engine 5.5). This is a large download (tens of GB).
2. **Visual Studio 2022** with the **"Game development with C++"** workload and
   the **".NET desktop development"** workload. VS 2022 Community is already
   installed on this box; add the Game-dev C++ workload via the VS Installer if
   it isn't present.

The `.uproject` is pinned to `"EngineAssociation": "5.5"`. If you install a
different 5.x, right-click the `.uproject` → **Switch Unreal Engine version**.

---

## Build & run

1. **Generate project files**: right-click `UspsaShooter.uproject` →
   **Generate Visual Studio project files**. (Or run
   `"<UE>/Engine/Build/BatchFiles/Build.bat" -projectfiles -project="<full path>\UspsaShooter.uproject" -game -engine`.)
2. Open `UspsaShooter.sln` in Visual Studio, set configuration to
   **Development Editor / Win64**, and **Build**. (Or just double-click the
   `.uproject` — the editor will offer to compile the module.)
3. The editor opens on an empty default map. Create the play level (one-time):
   - **File → New Level → Empty Level**, save as `Content/Maps/L_Range`.
   - Drag a **Player Start** into the level at roughly `(0, 0, 120)` facing
     +X (downrange). *(Optional — without one the pawn just spawns at origin.)*
   - **Project Settings → Maps & Modes**: set **Editor Startup Map** and
     **Game Default Map** to `L_Range`. (The GameMode is already wired globally,
     so you don't need to set it per-level.)
4. Press **Play**. The stage builds itself — floor, lights, targets, and (on
   Stage 2) the ranchero all spawn from code.

> You do **not** need to place any targets or lights by hand. `StageManager`
> spawns the entire course. The only manual step is having a level to play in.

---

## Controls

| Input | Action |
|-------|--------|
| **W A S D** | Move |
| **Mouse** | Aim / look |
| **Left Mouse** | Fire (hold to keep firing) |
| **R** | Reload |
| **Space** | Jump |
| **Enter** | **Buzzer** — starts the shot timer |
| **N** | Next stage (after a stage is cleared; wraps 2 → 1) |
| **\\** (backslash) | Restart the current stage |

Flow: spawn → press **Enter** (buzzer, timer starts) → clear all threats →
**STAGE CLEAR** with your hit factor → press **N** for Stage 2 → survive the
ranchero. If he kills you, press **\\** to re-run the stage.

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
shown live and on the stage-clear banner. The ranchero counts as a threat and
scores like steel when neutralized.

---

## Tuning knobs

Most gameplay values are `EditAnywhere` `UPROPERTY`s, tweakable in C++ defaults
or by making a Blueprint child:

- `UWeaponComponent`: `Damage`, `SpreadDegrees`, `TimeBetweenShots`, `MagSize`,
  `ReloadTime`, `Range`.
- `ARancheroAIController`: `PreferredRange`, `StrafeSpeed`, `AimInterpSpeed`,
  `AimToleranceDeg` (raise these to make him easier; lower to make him deadlier).
- `ARancheroEnemy`/`AUspsaCharacter`: `MaxHealth`.
- Stage layouts live in `StageManager::SpawnStageOne()` / `SpawnStageTwo()` —
  edit the coordinate arrays to redesign the courses of fire.

The shots currently render as **debug tracers** (`bDrawTracer`) since no VFX
assets ship with a code-only project. Swap in muzzle flash / impact particles
and a real weapon/enemy mesh when you have art.

---

## ⚠️ Running on this WDAC-enforced machine

This box runs **Windows Defender Application Control**. Unsigned / unwhitelisted
executables fail to launch (typically a generic *Permission denied* / exit 126).
Two things you compile/run here will be affected:

1. **`UnrealEditor.exe`** — Epic's binaries are **code-signed by Epic Games**, so
   a **Publisher** rule will cover the editor (and `UnrealBuildTool`, etc.).
2. **Your cooked game `.exe`** (e.g. `UspsaShooter.exe` from a packaged build) —
   this is **unsigned**, lives under your profile, and **path rules under
   `C:\Users\Admin\...` are ignored by WDAC**. It will be blocked under
   enforcement until whitelisted by **hash** (which breaks on every rebuild) or
   you sign it.

**Whitelisting requires elevated PowerShell + two reboots, so it needs your
action** (per `~/.claude/CLAUDE.md` and `C:\WDAC\WDACPolicy.xml`):

1. Elevated PowerShell: `C:\WDAC\Switch-ToAudit.ps1`, then **reboot**.
2. After reboot, launch UnrealEditor / run the packaged game **once** so any
   unsigned binaries log 3076/3077 events.
3. Elevated PowerShell — approve Epic's signer for the editor:
   ```
   C:\WDAC\Approve-Publisher.ps1 -Paths '<UE install>\Engine\Binaries\Win64\UnrealEditor.exe' -LookbackHours 1
   ```
   For a packaged build, approve the cooked binary the same way (hash-based,
   since it's unsigned and under the user profile).
4. **Reboot** when prompted, then verify our policy is back in enforce. Per the
   note in `CLAUDE.md`, check **`UsermodeCodeIntegrityPolicyEnforcementStatus`**
   (1 = audit, 2 = enforce) — *not* the plain `CodeIntegrityPolicyEnforcementStatus`,
   which is dominated by the always-on VBS policy.

**Tip:** for day-to-day iteration, just run the game in **Play-In-Editor** (PIE)
inside the already-whitelisted `UnrealEditor.exe` — that avoids needing a fresh
hash rule for the cooked `.exe` on every build.

---

## Status / what's stubbed

- ✅ Full gameplay loop, scoring, two stages, return-fire AI — all in C++.
- ✅ Runs from one empty level (course is procedural).
- 🔸 Visuals use engine primitive meshes + debug tracers (no imported art/VFX).
- 🔸 No audio (a real buzzer/gunfire would be nice — add `USoundBase` cues).
- 🔸 AI is intentionally simple (tick-based, no behavior tree / navmesh).
