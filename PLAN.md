# SniperVsZombie — Plan v2

Dec 18, 2026 · @saijen · replaces the Phase 2 plan of Dec 2

## Overview

Phase 2 started with "speed first". That part is done, and the play test showed the zombies are not what slows the game down. Plan v2 changes direction: the game is called *Sniper* vs Zombie, so the new work stays a sniper game. The grenade stays, the other guns move to "later", and a second mission on a new map becomes the big goal.

| Step | What | Status |
| --- | --- | --- |
| 1 | Grenade | Next. Decisions below |
| 2 | Mission 2 (new map) | Planning only for now. The user continues it later (3 decisions open) |
| 3 | Behavior tree for the Stalker | Optional, only if there is time |
| — | Assault rifle and other guns | Later (after the deadline, if ever) |

Deadline: **2027-01-31** (about 6 weeks from now).

Rule for every step, same as before: measure FPS and CPU load (F3 PerfProbe) before and after.

## Done in Phase 2

| What | PR | Notes |
| --- | --- | --- |
| Building shadows drawn once + zombie blob shadows | #9 | 60 FPS kept |
| Map collision built once (`ComponentStaticCollision`) + F3 PerfProbe | #10 | `AttachToModel()` rebuilt the city collision every frame. 144 FPS after |
| Win ending: the heli picks up the sniper beside the tower | #11 | Cut-away (fade) instead of a boarding animation. Debug buttons for all 3 endings |
| Perf experiment checkboxes (ImGui Debug panel) | open | A zombie LOD was built and then removed (zombies are not the bottleneck). It is saved in commit `8dcbf33` |

### What the perf experiments showed

With about 20 zombies the game drops from 144 to about 100 FPS. Turning off zombie drawing, zombie animation, or zombie map collision did **not** change the FPS. So the zombies are not the bottleneck. The next guess is the shaders (full-screen pixel work: night lighting, shadow PCF, fog), or something else that grows during play.

- [ ] Test the same scene in a Release build
- [ ] Turn the custom shaders off (or lower the window size) and compare. If FPS jumps, the pixel shader is the cost
- [ ] Only then decide if anything needs fixing. 100 FPS is still above 60

Dropped from the old plan, because the numbers don't need them now: the zombie grid (20 zombies), the Blender collision model for the city (static collision is already fast). They can come back if mission 2 has many more zombies.

## Step 1: Grenade

A thrown object with gravity that explodes on landing or after a timer. Zombies inside the blast circle take damage. With max 20 zombies, the blast just checks the distance to every living zombie (`ZombieSpawner::ForEachAlive`). No grid needed.

### Questions to decide

- Throw key: G? Or the right mouse button while not zoomed?
- Limited grenades per stage (like 3), or a cooldown (like 1 every 20 s)?
- Score: 1 point per kill, or a bonus for a multi-kill?
- Can the blast hurt the gate or the sniper (if thrown too close to the tower)?

### Tasks

- [ ] Throw: arc with gravity from the gun position, aim with the camera
- [ ] Explosion: on landing (ground or building) or after the timer, Effekseer effect + sound
- [ ] Blast damage: distance check to every living zombie, less damage farther from the center
- [ ] HUD: grenades left or the cooldown bar
- [ ] Score and result stats (grenade kills)
- [ ] Missing assets: explosion sound, grenade model (add to `docs/RequiredAssets.md`)

## Step 2: Mission 2 (new map)

The story goes on after the heli rescue. The idea is an L4D2-style mood (a dark city, survivors, crowds of zombies), but the player stays a sniper.

### Options

| Idea | How it plays | New tech | Risk |
| --- | --- | --- | --- |
| **A. Overwatch escort** (recommended) | A group of survivors walks through a ruined street. The sniper moves between 2-3 fixed rooftop spots to cover them | Survivors on a waypoint path, switching spots with a fade | Low-medium |
| **B. Crash site** | The heli is hit after takeoff and crash-lands. Defend the wreck on a small rooftop you can walk around until a second heli comes | Simple walking inside limits, a new win timer | Medium |
| **C. Free move** | Walk freely, enter buildings, clear rooms | Full movement, indoor collision, doors, indoor lighting | High for 6 weeks |

### Questions to decide

- [ ] Which idea: A, B, C, or a mix (for example the crash from B as the intro to A)?
- [ ] The map model: an asset pack, Blender, or reuse parts of the current city first?
- [ ] The win condition: survivors reach the extraction point, or survive X minutes?

### Keeping a bigger map fast

- Build static collision once (`ComponentStaticCollision`), and use a low-poly collision model if the map is detailed
- Fog and a limited view distance, so far parts can be low detail
- Low-poly asset packs fit the toon night look and are light
- Keep the zombie cap. If the count goes up a lot, bring back the zombie LOD from commit `8dcbf33`

### Tasks (after the decisions)

- [ ] New scene class + `StageConfig` section for mission 2
- [ ] Map: load, static collision, shadow map
- [ ] Story bridge: radio lines and an intro cutscene after the heli rescue
- [ ] Mission 2 gameplay (depends on the idea)
- [ ] Mission select or "next mission" after the mission 1 win

## Step 3 (optional): Behavior tree for the Stalker

Build a small homemade behavior tree in BP instead of a library. It's about 100 lines and fits the plan of splitting enemy actions into components.

```
Selector
├─ Sequence: attack
│   ├─ Condition: close to player?
│   └─ Action: jump attack
├─ Sequence: climb
│   ├─ Condition: near a building?
│   ├─ Action: jump to roof
│   └─ Action: jump to tower
└─ Action: walk along AI nodes
```
(The diagram in the Doc didn't export. This tree is rebuilt from the text below it, so check it against the Doc.)

Every frame the tree runs from the top. If the Stalker isn't close enough to attack and isn't near a building, it falls through to walking.

### Node types

| Node | Returns Success when | Like |
| --- | --- | --- |
| Selector | Any child succeeds (stops at the first one) | OR |
| Sequence | All children succeed (stops at the first fail) | AND |
| Condition | The check is true | `if` |
| Action | The action finished. Returns Running while still going (mid-jump) | A function call |

### Code sketch

```cpp
enum class BTStatus { Success, Failure, Running };

class BTNode {
public:
    virtual ~BTNode() {}
    virtual BTStatus Tick(Stalker& s) = 0; // run once per frame(毎フレーム1回)
};

class BTSelector : public BTNode {
public:
    std::vector<std::unique_ptr<BTNode>> children;
    BTStatus Tick(Stalker& s) override {
        for (auto& c : children) {
            BTStatus r = c->Tick(s);
            if (r != BTStatus::Failure) return r; // this one worked(成功or実行中)
        }
        return BTStatus::Failure; // all failed(全部失敗)
    }
};

class BTSequence : public BTNode {
public:
    std::vector<std::unique_ptr<BTNode>> children;
    BTStatus Tick(Stalker& s) override {
        for (auto& c : children) {
            BTStatus r = c->Tick(s);
            if (r != BTStatus::Success) return r; // stop here(ここで止める)
        }
        return BTStatus::Success; // all done(全部成功)
    }
};

class BTCondition : public BTNode {
public:
    std::function<bool(Stalker&)> check;
    BTStatus Tick(Stalker& s) override {
        return check(s) ? BTStatus::Success : BTStatus::Failure;
    }
};

class BTAction : public BTNode {
public:
    std::function<BTStatus(Stalker&)> run;
    BTStatus Tick(Stalker& s) override { return run(s); }
};
```

Simple version first: the tree starts from the top every frame. If a jump is half done, the jump action should keep returning Running until it lands, so the Stalker doesn't switch mid-air.

### Tasks

- [ ] `BTNode`, `BTSelector`, `BTSequence`, `BTCondition`, `BTAction`
- [ ] Stalker conditions: close to player, near a building, on a roof
- [ ] Stalker actions: walk along AI nodes, jump to roof, jump to tower, jump attack
- [ ] Build the tree in the Stalker object file, tick it in `Update`
- [ ] Debug text above the Stalker showing which node is running

## Later

- Assault rifle and other guns (`WeaponBase`). The game is a sniper game first
- Zombie LOD: code in commit `8dcbf33` (`ComponentZombieLOD`) + a `Zombie_LOD1` mesh in Blender (Decimate about 0.3). Only if mission 2 has many more zombies
- Zombie grid, Blender collision model for the city
- Old refactor backlog: StageHUD out of `MainStage::PostDraw`, `snake_case_` naming pass, drop the `SniperVsZombie_` file prefix, merge `ComponentGateAttack` + `ComponentPlayerAttack`

## Numbers

Write FPS and CPU load (F3 PerfProbe, engine graph) before and after each step. Test on both the school PC and the home PC.

| Step | FPS before | FPS after | CPU ms | Notes |
| --- | --- | --- | --- | --- |
| Static collision (#10) |  | 144 |  | Play test OK |
| Zombie experiments | ~100 | ~100 | 12.2 (Debug) | No change from any checkbox |
| 1. Grenade |  |  |  |  |
| 2. Mission 2 |  |  |  |  |
