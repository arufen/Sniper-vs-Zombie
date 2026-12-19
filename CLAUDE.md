# CLAUDE.md: Sniper vs Zombie (BP engine)

Claude Code loads this file automatically. It replaces the old `F:\AI Context` files
(`BP_GameEngine_Context_General.md`, `SniperVsZombie_AI_Context.md`). Keep it updated in git:
the school PCs use Deep Freeze, so local Claude memory is wiped on every reboot.

## How to work with the user
- Student at OCA Osaka. English is about IELTS 5.0: explain in **simple English**, Gen Z tone is fine. If something is unclear, ask.
- **Every code comment is bilingual**: `//english(japanese)`, e.g. `//spawn a zombie at a random lane(ランダムなレーンにゾンビを出す)`.
- Work only inside `src/Game/`. **Never edit `src/System/`** (the school base project).
- After adding or removing a `.h/.cpp`, run `@make.cmd vs2022` (premake) to regenerate the VS project, then build.
- Branches: `feature/develop/<name>`, `fix/develop/<name>`, merged into `main` with a PR on GitHub (`arufen/Sniper-vs-Zombie`).
- Git commits and PRs: **no `Co-Authored-By: Claude` line and no "Generated with Claude Code" line.** The user asked for this (2026-12-05).
- Read the code before giving advice. Old plans and AI advice have been wrong about what already exists.

## Tech stack
C++ · **BP (BaseProject2026)**, a custom school engine (not Unity/Unreal) · DxLib (graphics/input) · Effekseer (particles) · Cereal (save/load) · ImGui (debug GUI) · hlslpp math · Visual Studio 2022 · Git + GitHub + SourceTree.

## How BP works
Object → Component → Scene, like Unity's GameObject/Component but hand-built.
- **Scene**: holds and updates all Objects. One Scene class per game state.
- **Object**: an entity. create with `Scene::Object::Create<T>()`, find with `Scene::GetObjectsPtr<T>()`.
- **Component**: behavior/data on an Object: `AddComponent<T>()`, `GetComponent<T>()`, `RemoveComponent<T>()`.
- **Signals (sigslot)** for decoupled messages. **StatusBit** flags to enable/disable: `SetStatus(Component::StatusBit::Enable, false)`.
- Hold other objects/components as `weak_ptr` and `lock()` them. Never keep a raw pointer you assume is alive.
- Fades and transitions go through `ComponentBlackScreen` (has a callback when the fade ends).
- Scenes are switched by the scene manager, never by an Object directly.
- Restarting the current scene needs `Scene::ReleaseScene` first, otherwise `GetScene` returns the running one and `Init()` never runs again.

### Component pattern
Header: `#pragma once`, `#include <System/Scene.h>`, `#include <System/Component/Component.h>`, `USING_PTR(ComponentXxx);`,
`class ComponentXxx : public Component { public: BP_COMPONENT_DECL(ComponentXxx, u8"説明"); ... };`
Overrides: `Init()`, `Update()`, `PostDraw()`, `GUI()`. Call `Super::Init()` / `Super::Update()`.
Cereal: `CEREAL_SAVELOAD(arc, ver) { arc(CEREAL_NVP(member_)); arc(cereal::make_nvp("Component", cereal::base_class<Component>(this))); }`,
then `CEREAL_CLASS_VERSION(ComponentXxx, 4);` after the class.
Cpp end: `CEREAL_REGISTER_TYPE(ComponentXxx)` and `CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentXxx)`.
Includes: from a Component cpp `"Game/Component/ComponentXxx.h"`, from a `Game/*.cpp` `"Component/ComponentXxx.h"`.
Setters return the component pointer so calls chain: `AddComponent<ComponentCollisionCapsule>()->SetRadius(3.0f)->SetHeight(13.0f)`.
`GUI()` uses ImGui (`ImGui::Begin(GetOwner()->GetName().data())`, TreeNode, enable checkbox, 削除 button). Time: `GetDeltaTime()`.

### Object pattern
`BP_OBJECT_DECL(Class, "SniperVsZombie::Class");` inside namespace `SniperVsZombie`.
`bool Init() override` (return true), `Update()`, `PostDraw()`, `OnHit(const ComponentCollision::HitInfo&)`.
**In `OnHit`, call `Super::OnHit(hit_info)` LAST** (it does the push-out). `hit_info.hit_collision_->GetOwner()` = other Object, `GetNameDefault()` = name without the unique suffix.

### Gotchas
- `float3` is `hlslpp::float3`: `.x/.y/.z` are swizzles, not floats. Copy into `float[3]` before giving it to ImGui. Use `length()` (cast to float), `normalize()`, `dot()`.
- Use `ComponentCollisionCapsule`. `ComponentCollisionBox` is buggy. Don't move y by hand while collision uses `UseGravity()`.
- A collider in local space picks up the object's scale. Bullets use world space (`DisableTransform`) and check the path flown this frame.
- `ConvWorldPosToScreenPos` only works in front of the camera (check `0 < z < 1`). For "which way to turn" arrows use camera space (`GetCameraViewMatrix`).
- `ComponentAttachModel` finds bones by object NAME, so those objects need unique names (see `ObjectNames.h`).
- Some Game headers have no `#pragma once`: don't include them twice in one file.
- Scenes call `SetFontSize` globally: save and restore it in UI code. UI in `PostDraw()` goes into the HDR buffer. Use `WINDOW_W` / `WINDOW_H`.
- DxLib reads Shift-JIS: Japanese text on screen = plain `"..."`, not `u8"..."`.
- Esc quits the game (`WinMain.cpp`), so the pause key is P / Tab. The engine's `HideMouse()` moves the cursor every frame; use `SetMouseDispFlag`.
- Pretty shader features cost frames. Test speed before keeping them.

### Shaders and build (learned 2026-12-05)
- Shaders are compiled at runtime with `D3DCOMPILE_PACK_MATRIX_ROW_MAJOR`: multiply as `mul(float4(p, 1.0), M)` (vector first).
- Debug builds compile shaders without optimization, so an early `return` causes a warning X4000 popup. Use one `result` variable and a single `return`.
- Saving a `.fx` file while the game runs hot-reloads it.
- Custom shader for one model: `ComponentModel::SetShader(vs, ps)` (nullptr = keep the default). `ps_zombie.fx` = defines + `#include "ps_model.fx"`.
- Shadow data: cbuffer b13 + texture t12 (`ShadowMap.cpp`). `ShaderCamera` uses b12. `SHADOW_LIGHT_DIR` in `StageConfig.h` must match `MOON_DIR` in `ps_model.fx`.
- `@build.cmd` fails because of the Japanese folder path: run `.\@make.cmd vs2022`, then MSBuild directly. Close the game first or the link fails.
- A commit runs clang-format on staged C++ files (pre-commit hook). C++ files are UTF-8 with BOM, CRLF.
- Screenshots of the running game: use `PrintWindow` (flag 2). Never click blindly; check the game window is in front first.

## Project layout
```
src/System/            engine base (DO NOT TOUCH)
src/Game/              Objects, Scenes, helpers (old files have a SniperVsZombie_ prefix, new ones don't)
src/Game/Component/    all Component classes (+ State/ for AI states)
src/Game/StageConfig.h every tuning number (spawn phases, civilians, recoil, volumes...)
src/Game/ObjectNames.h every Object name
src/Game/AssetPaths.h  asset file paths
data/                  models, anims, sounds, shaders (Git LFS for binaries)
```
Scenes: Intro → MainMenu → MainStage → GameOver. MainStage sends a `StageStats` struct to GameOver (`GameResult.h`).
`ZombieSpawner` (plain class owned by MainStage) spawns by `ZombieType`; callbacks replace `dynamic_cast` to the stage.

## The game
First-person sniper on a wooden tower at night. Zombies walk 3 lanes to the city gate while a helicopter evacuates civilians.
- 1 civilian saved every `CIVILIAN_SAVE_INTERVAL` (5 s). Win at `CIVILIAN_TOTAL` (36 now, the design doc said 20).
- Lose: gate destroyed, or the sniper dies. 3 endings with cutscenes: helicopter escape, gate breached, sniper down.
- Max 20 zombies alive. 3-phase difficulty (`SPAWN_PHASES`): warm-up, escalation, final defense, with a 4 s breather between.
- **Stalker**: after half the civilians, jumps roof to roof onto the tower and attacks the sniper. Red edge arrow + screech warns you.
- Score: headshot 2, body kill 1. Bolt action: `SHOT_INTERVAL` 1 s with a reload bar. Buildings stop bullets.
- Radio subtitles (`ComponentRadio`) react to gate hits, Stalker, civilians, HP.

Dev keys: F7 CameraProbe (show camera pos), F8 copy it, F9 hitbox view. Q locks the mouse. P / Tab pause.

## Status and plans
- Deadline: **2027-01-31**. No game code changed between 2026-11-20 and 2026-12-05.
- **2026-12-19: city extension on `feature/develop/city-expand`.** `tools/blender/city_expand.py` builds `city_extension.fbx` = a ring of new
  blocks + an outer ring road around the old city (no collision, `CITY_EXTENSION_ENABLED`). `OVERRIDES` in the script = hand-picked building swaps.
  Roads got a new `road_asphalt.png` (black + white dashed line, material `Road_Asphalt`); the pack never shipped its road texture.
  `city_normal_fix.fbx` was re-exported with it. **The game loads `city_normal_fix.mv1`**: the user converts FBX to .mv1 with DxLib's viewer
  (Claude can't). `city_extension.mv1` is done and loaded; TODO: convert `city_normal_fix.fbx` to .mv1 (old city roads). Cross streets between the 2 ring roads were not done
  (T tile = `Plane.007`; needs the old ring tiles swapped too). Blender MCP (`.mcp.json`, committed, runs `uvx blender-mcp`: needs uv on PATH) can drive a live Blender.
- **2026-12-05: shader work done on `feature/develop/shadow` (pushed, PR not opened yet).** We did shaders before PLAN.md step 1.
  - Building shadows: `ShadowMap` object draws city/gate/tower from the moon ONCE after load (2048 depth map), 4-tap PCF in `ps_model.fx` STEP 6. In MainStage, MainMenu, GameOver.
  - Moon moved so the gate and zombies are lit, `SHADOW_STRENGTH` 0.6 (not pitch black), fill light (STEP 7) + fake SSS at the light/dark edge (STEP 8).
  - Zombies: see-through red edge (`ps_zombie.fx`) + `ComponentBlobShadow` (soft circle, 2 triangles) instead of real dynamic shadows. 60 FPS.
  - Tried and removed (looked weird / cost FPS): god rays, screen-space outline (dropped to 40 FPS).
  - Next: open the PR, play test, then PLAN.md step 1 (map collision). The "small dynamic map" part of step 2 was replaced by blob shadows.
- Branch `docs/claude-md` was merged (PR #8).
- **Current plan: [PLAN.md](PLAN.md)** (Plan v2, 2026-12-18). Order: 1 grenade → 2 mission 2 on a new map (decided: C free move, see below) → 3 Stalker behavior tree (optional). Assault rifle / other guns moved to "later" (it's a sniper game).
  Done in Phase 2: static collision built once + F3 PerfProbe (PR #10), heli rescue win ending + ImGui debug ending buttons (PR #11),
  perf experiment checkboxes (`feature/develop/zombie-lod`; the LOD itself was removed, saved in commit 8dcbf33). Zombies are NOT the FPS bottleneck
  (hide/freeze/no-collision changed nothing).
- **2026-12-19: mission 2 decided = C, free move**, "Dead Signal": [docs/Mission2_Design.md](docs/Mission2_Design.md). Solo sniper (no NPCs), heli crash on a roof,
  radio + generator + fuel, L4D2-style level design (checkpoints, Director-lite, crescendo, one-way drops). Kenney kits (CC0, FBX only) in `data/Game/Models/Stage2/`.
  Next: greybox + player movement/parkour (the code has no free movement yet). No Python on the school PC.
  Measure FPS and CPU load (F3) before and after every step.
- As of 2026-11-20 everything is merged into `main` (PR #7): Steps 2-6 of the next-improvements plan (wall hits + reload bar, shot feel, pause menu + volume, result stats, 3-phase difficulty) are waiting for a full play test.
- Missing assets: win BGM, kill-confirm and headshot sounds.
- Plans also live in claude.ai artifacts: "SniperVsZombie — Phase 2 Plan" (a Claude Doc, https://claude.ai/artifact/NFPBSYSLBCoN4txT2Yzx9z, same as PLAN.md)
  and the devlog page "Sniper vs Zombie Devlog" (https://claude.ai/artifact/V78E4uyLDjF3xSsjfQmBXn). Claude Code can read/update the devlog, but not the Doc.
- Old refactor backlog (from AdviceFromAI): StageHUD out of `MainStage::PostDraw`, `snake_case_` naming pass, drop the `SniperVsZombie_` file prefix,
  merge `ComponentGateAttack` + `ComponentPlayerAttack` into `ComponentMeleeAttack`. Also: `ComponentAIState::ChangeState()` has no return,
  `Bullet::time_to_destroy_` counts frames, not seconds.
- Learning notes: the `AdviceFromAI` folder lives only on the home PC at `C:\Users\arven\Documents\temp project\AI Context\AdviceFromAI` (last file: `12_Phase2Plan.md`).
  Copies that the school PC also needs are in [docs/](docs/): `11_NextImprovements_Playtest.md` (play-test checklist) and `RequiredAssets.md` (missing sounds/models).
