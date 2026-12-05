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
- Deadline: **2027-01-31**.
- As of 2026-11-20 everything is merged into `main` (PR #7): Steps 2-6 of the next-improvements plan (wall hits + reload bar, shot feel, pause menu + volume, result stats, 3-phase difficulty) are waiting for a full play test.
- Missing assets: win BGM, kill-confirm and headshot sounds.
- Plans live in claude.ai artifacts: "SniperVsZombie — Phase 2 Plan" (a Claude Doc, https://claude.ai/artifact/NFPBSYSLBCoN4txT2Yzx9z)
  and the devlog page "Sniper vs Zombie Devlog" (https://claude.ai/artifact/V78E4uyLDjF3xSsjfQmBXn). Claude Code can read/update the devlog, but not the Doc.
- Old refactor backlog (from AdviceFromAI): StageHUD out of `MainStage::PostDraw`, `snake_case_` naming pass, drop the `SniperVsZombie_` file prefix,
  merge `ComponentGateAttack` + `ComponentPlayerAttack` into `ComponentMeleeAttack`. Also: `ComponentAIState::ChangeState()` has no return,
  `Bullet::time_to_destroy_` counts frames, not seconds.
