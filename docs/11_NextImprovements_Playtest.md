# 11. Next improvements: what changed + how to play-test it (2026-11-20)

Branch: `feature/develop/next_improvements` (built on top of your `stalker indicator` commit).
One commit per step. Nothing is pushed.

| Step | Commit message starts with | What you should notice in game |
|---|---|---|
| 1 | `stalker indicator` (yours) | red arrow on / toward every Stalker |
| 2 | `Step 2: buildings stop bullets` | wall hit effect, amber reload bar under the crosshair |
| 3 | `Step 3: shot feel` | view kick + gun slides back, "+1" / "ヘッドショット +2" popups |
| 4 | `Step 4: pause menu` | P or Tab opens a pause panel with 3 sliders + RESUME / RESTART / MENU |
| 5 | `Step 5: result stats` | a stats table under the result title |
| 6 | `Step 6: 3-phase difficulty` | calm start, stalkers at 1/3, big push at 2/3 with a radio line |

---

## Play-test checklist

Tick each line. If something is wrong, write what you did and what you saw.

### Step 2: walls + reload bar
- [ ] Fire once: the amber bar under the crosshair shrinks and is gone after 1 s.
- [ ] Shoot a building: the hit effect appears ON the wall.
- [ ] A zombie half behind a building: shooting the wall does NOT kill it.
- [ ] Zombies in the open, also right in front of a wall, still die normally.
- Knobs: `SHOT_INTERVAL`, `SHOT_WALL_TOLERANCE` in `StageConfig.h`.

### Step 3: shot feel
- [ ] Every shot kicks the view up a little and it comes back by itself.
- [ ] After the kick, your aim is where it was before (the kick is view-only).
- [ ] The gun model slides back and returns.
- [ ] Kill: "+1" floats up from the zombie. Headshot: red "ヘッドショット +2".
- [ ] (Later) after adding `sfx_kill_confirm.mp3` / `sfx_headshot.mp3`: you hear them.
- Knobs: `RECOIL_PITCH`, `RECOIL_RETURN_SPEED`, `GUN_KICK_DISTANCE`, `POPUP_TIME`, `POPUP_RISE`.

### Step 4: pause menu
- [ ] P (or Tab) during play opens the panel. Zombies, timers and the radio all stop.
- [ ] P / Tab again, or RESUME, closes it. The camera does NOT jump, and the RESUME click does NOT fire a shot.
- [ ] With Q mouse lock ON: the cursor shows in the menu and hides again after resume.
- [ ] Sensitivity slider changes the camera speed right away.
- [ ] BGM slider changes the music volume while you drag.
- [ ] SFX slider changes the shot / gate / radio sounds.
- [ ] RESTART: fade, then the stage starts again from the opening with full HP and 0 civilians.
- [ ] MENU: fade, then the main menu.
- [ ] Main menu SETTINGS shows the same 3 sliders, and the values match the pause menu.
- [ ] Close and restart the game: the slider values are remembered (`data/_save/settings.txt`).
- [ ] P during the opening or the ending does nothing.
- ⚠️ **Esc still quits the whole game.** That is in `src/WinMain.cpp` (outside `src/Game`, so I did not touch it). If you want Esc to pause instead, the loop condition `CheckHitKey(KEY_INPUT_ESCAPE) == 0` must go.

### Step 5: result stats
- [ ] The table shows: score, civilians x / 36, kills, headshot %, accuracy, gate %, play time.
- [ ] Accuracy = kills / shots (shoot a wall a few times and check the number drops).
- [ ] Play time does not count the opening or the pause.
- [ ] The table does not overlap the RETRY / MENU buttons.

### Step 6: 3 phases
- [ ] 0 - 12 civilians: slow zombies, no stalkers.
- [ ] at 12 civilians: about 4 s with no new zombies, then the first stalker (+ its radio line).
- [ ] at 24 civilians: short break, radio "大群が来るぞ！", faster spawns, up to 2 stalkers.
- [ ] A normal (not perfect) player can still win. ChatGPT's rule: tension, not frustration.
- Knobs: the `SPAWN_PHASES` table and `PHASE_BREATHER` in `StageConfig.h`.

---

## Two lessons from this work

### A. Check walls once, when you fire
**My first idea:** add `GROUND` to the bullet's hit group.
**Why it fails:** the bullet's collision line reaches about 250 units AHEAD of the bullet (`speed_ + 200`). It can touch a wall and a zombie behind it in the same frame, and the zombie still dies.
**Fix:** when you fire, one `MV1CollCheck_Line` from the eye finds the nearest wall. The bullet remembers that distance and ignores anything farther.
**Rule:** if the moving thing is fast and its collider is long, test the path once instead of every frame.

### B. Restarting the scene you are in
**Trap:** `Scene::Change(Scene::GetScene<SniperVsZombie_MainStage>())` from INSIDE MainStage.
**Why it fails:** `GetScene` returns the stage that is running now. It is already "Initialized", so after the change `Init()` does not run again and the stage is empty.
(RETRY in GameOver works because when you left MainStage, the engine forgot it, so `GetScene` made a new one.)
**Fix:**
```cpp
Scene::ReleaseScene(Scene::GetScene<SniperVsZombie_MainStage>());    //forget the running one
Scene::Change(Scene::GetScene<SniperVsZombie_MainStage>());          //this makes a brand-new one
```
**Rule:** to restart the current scene, release it first.
