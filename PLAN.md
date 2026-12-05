# SniperVsZombie — Phase 2 Plan

Dec 2, 2026 · @saijen

## Overview

Fix speed first, then add the new features on top. The map collision fix frees up frame time, and the shadows and new weapons spend it.

| Step | What | Why this order |
| --- | --- | --- |
| 1 | Map collision optimization | Biggest speed win. Do it first so you have room for the rest |
| 2 | Shadows | Costs frame time, so it comes after step 1 frees some |
| 3 | Zombie grid check | Needed before more zombies and area weapons |
| 4 | Grenade and assault rifle | The grenade uses the grid from step 3 |
| 5 | Behavior tree (Stalker) | Not tied to the others. Can start any time, even in parallel |

Rule for every step: measure FPS before and after. If a change doesn't make it faster, you know right away.

Where to keep it: this doc is the plan. If you want it in your repo too, export it as Markdown and save it as `PLAN.md`.

## Step 1: Map collision optimization

Your "clamp" idea is a real technique that games use a lot. It has a few names, depending on which part you mean:

| Name | What it means | Your idea |
| --- | --- | --- |
| Collision mesh / collision proxy | A simple low-poly model used only for collision. The detailed model is only drawn, never checked | "Fewer, bigger polygons" |
| BVH (Bounding Volume Hierarchy) | Boxes inside bigger boxes. Check the big box first, and only look inside if you hit it | "Make a root and add it to a parent, like a BST" |
| Broad phase / narrow phase | Quick rough check first (boxes), exact check only for what passed | The two steps together |

Unreal and Unity both do this. In Unreal, artists make a separate collision mesh for each model. In Unity, a building usually gets a few Box Colliders instead of a Mesh Collider.

### Options, from easiest to best

1. **Check `MV1SetupCollInfo`.** DxLib can split a model into a grid inside, so a line check only tests polygons near the line. Make sure you call it once after loading the map, and try different X/Y/Z split numbers. Small fix, maybe a big win.
2. **Collision model made in Blender (recommended).** Make a second, low-poly copy of the city: one or a few boxes per building, ground as one big plane. Load it as a separate model, call `MV1SetupCollInfo` on it, and never draw it. Bullets and zombies check this one. The detailed city is only drawn.
3. **Box per building by hand.** Put position and size for each building in code. Works, but slow to set up and easy to break when the map changes. Option 2 does the same thing with a tool you already use.

### Tasks

- [ ] Show FPS and the time of one bullet raycast on screen (baseline)
- [ ] Check if `MV1SetupCollInfo` is called on the map, test split numbers
- [ ] Make the low-poly collision model in Blender, export as FBX/MV1
- [ ] Load it as a hidden model, switch bullet and zombie checks to it
- [ ] Optional: a debug key that draws the collision model in wireframe
- [ ] Measure FPS again and compare

## Step 2: Shadows

The big trick for this game: the player never moves, and the city never moves. So the city's shadows only need to be drawn once, not every frame.

DxLib does shadows with shadow maps (`MakeShadowMap`, `SetShadowMapLightDirection`, `SetShadowMapDrawArea`, `ShadowMap_DrawSetup` / `ShadowMap_DrawEnd`, `SetUseShadowMap`). It can use more than one shadow map at the same time, which lets you split static and moving things.

### Plan

| Shadow map | What goes in it | When to redraw | Size |
| --- | --- | --- | --- |
| Static | City buildings, gate | Once, after loading the stage | Bigger (sharper) |
| Dynamic | Zombies, Stalker, helicopter | Every frame | Smaller, only the play area near the gate |

### Ways to keep it fast

- Make `SetShadowMapDrawArea` cover only the area the player can see. A smaller area means sharper shadows for the same size.
- Try smaller shadow map sizes (like 1024 or 2048) and compare how it looks vs FPS.
- Zombies far from the camera can keep the old blob shadow (`DrawOval`), and only near ones cast real shadows.
- Add a setting to turn real shadows off, so weak PCs can still play.

Not sure yet: whether a DxLib shadow map stays valid if you don't redraw it every frame. Test this first with a tiny scene before building the whole system.

### Tasks

- [ ] Test: draw a static shadow map once, check it still works in later frames
- [ ] Static shadow map for the city, drawn after load
- [ ] Dynamic shadow map for zombies, small area near the gate
- [ ] Blob shadow fallback for far zombies
- [ ] Shadow on/off option
- [ ] Measure FPS with shadows on and off

## Step 3: Zombie grid check

Split the ground (X/Z) into squares. Each square keeps a list of the zombies inside it, so a check only looks at a few squares instead of every zombie.

With 20 zombies this won't change FPS much. It's the base for more zombies and for the grenade in step 4.

### Which squares to check

| Who checks | Squares to check |
| --- | --- |
| Bullet / assault rifle | Only the squares the bullet line passes through |
| Grenade blast | Squares inside the blast circle |
| Zombie pushing other zombies away | Its own square + the 8 around it |
| Gate | The squares touching the gate |

Square size: about the size of a zombie group, maybe 2 to 4 zombie widths. Tune it by testing.

### Code sketch

```cpp
class ZombieGrid {
public:
    // cellSize = size of one square(マスのサイズ)
    void Init(VECTOR mapMin, VECTOR mapMax, float cellSize);

    // call when a zombie spawns or dies(スポーン時/死亡時に呼ぶ)
    void Add(Enemy* e);
    void Remove(Enemy* e);

    // call every frame after the zombie moves(移動後に毎フレーム呼ぶ)
    // only moves it if it changed square(マスが変わった時だけ移動)
    void Update(Enemy* e);

    // get zombies near a point(点の近くのゾンビを取る)
    void QueryCircle(VECTOR center, float radius, std::vector<Enemy*>& out);

    // get zombies along a line, for bullets(弾用、線に沿ったゾンビを取る)
    void QueryLine(VECTOR start, VECTOR end, std::vector<Enemy*>& out);

private:
    int CellIndex(VECTOR pos) const; // world pos -> square number(座標→マス番号)

    std::vector<std::vector<Enemy*>> m_cells; // one list per square(マスごとのリスト)
    VECTOR m_min;
    float m_cellSize;
    int m_countX, m_countZ;
};
```

Each `Enemy` also remembers its current square number, so `Update` can compare and skip if nothing changed.

### Tasks

- [ ] `ZombieGrid` class with `Init`, `Add`, `Remove`, `Update`
- [ ] Debug draw: lines for the grid, number of zombies in each square
- [ ] `QueryLine` for bullets, compare result with the old check
- [ ] `QueryCircle` for the grenade
- [ ] Optional: zombies push each other apart using neighbor squares

## Step 4: New weapons

Make a weapon base first, then each weapon is a small class on top. That way the sniper, rifle and grenade share switching, ammo and reload code.

| Weapon | How it hits | Uses the grid | Notes |
| --- | --- | --- | --- |
| Sniper (now) | One raycast per shot | `QueryLine` | Keep the headshot = 2 points rule |
| Assault rifle | Many raycasts, small random spread | `QueryLine` every shot | Fast fire means many checks, so the grid helps here |
| Grenade | Thrown object with gravity, explodes on landing or timer | `QueryCircle` at the blast point | Damage gets lower farther from the center |

### Questions to decide

- How does the player switch weapons? Keys on the right side of the keyboard, like the number pad or `[ ]`, not F keys.
- Limited grenades per stage, or a cooldown?
- Does a grenade kill count as 1 point, or more for a multi-kill?

### Tasks

- [ ] `WeaponBase` component: ammo, fire rate, reload, switch
- [ ] Move the current sniper code into `WeaponSniper`
- [ ] `WeaponRifle` with spread and fast fire
- [ ] `WeaponGrenade`: throw arc, explosion, Effekseer effect, blast damage
- [ ] Weapon switch UI and sounds
- [ ] Balance: zombie count and gate HP with the new weapons

## Step 5: Behavior tree for the Stalker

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
- [ ] Later: player HP, so the jump attack does damage

## Measuring performance

BP already shows FPS with a graph, so use that for FPS. The new thing to add is a counter for how many collision checks run each frame. FPS tells you the game got slower; the counter tells you why.

```cpp
// simple global counter(シンプルなグローバルカウンター)
namespace DebugStats {
    inline int collisionChecks = 0;
}

// inside every check function, e.g. isHit(Line, Capsule)(各判定関数の中で)
DebugStats::collisionChecks++;

// at the start of each frame: reset(毎フレームの最初にリセット)
DebugStats::collisionChecks = 0;

// at the end of the frame: show it(フレームの最後に表示)
DrawFormatString(10, 10, GetColor(255, 255, 255), "Checks: %d", DebugStats::collisionChecks);
```

- Count map checks and zombie checks separately, so you can see which one is heavy
- Show the number only when a debug key is on
- Good test: fire one sniper shot and look how many checks it makes, before and after step 1 and step 3

Write the numbers down before and after each step:

| Step | FPS before | FPS after | Notes |
| --- | --- | --- | --- |
| 1. Map collision |  |  |  |
| 2. Shadows |  |  |  |
| 3. Zombie grid |  |  |  |
| 4. New weapons |  |  |  |
| 5. Behavior tree |  |  |  |

Test on both the school PC and your home PC. The school PC (i7-14700F, RTX 4070 SUPER) is strong, so a lag that only shows at home is still a real problem.
