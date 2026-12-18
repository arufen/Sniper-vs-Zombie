# Required Assets (story work, 2026-11-18)

Every file below is **optional for the game to run**: if a file is missing, sounds are silent and models are skipped (no crash).
Drop the file at the exact path and it works next time you start the game. No code change needed.

All paths live in one place: `src/Game/AssetPaths.h`. Volumes are in `src/Game/StageConfig.h` (`BGM_VOLUME`, `SFX_*_VOLUME`).

## Sounds (.mp3)

| File (exact path) | Used in (file → function) | When it plays | What it should sound like | Status |
|---|---|---|---|---|
| `data/Game/Audio/sfx_radio_beep.mp3` | `Component/ComponentRadio.cpp` → `StartNext()` | every radio message | short radio "kshh-beep" / walkie-talkie click, < 0.5s | ✅ exists |
| `data/Game/Audio/sfx_gate_hit.mp3` | `SniperVsZombie_MainStage.cpp` → `OnGateDamaged()` | every zombie hit on the gate | heavy thud on a metal/wood gate, < 1s | ✅ exists |
| `data/Game/Audio/sfx_gate_break.mp3` | `SniperVsZombie_MainStage.cpp` → `OnGameOver()`, `SniperVsZombie_GameOver.cpp` → `SetupGateBreached()` | gate destroyed | loud crash / metal breaking, 1-2s | ✅ exists |
| `data/Game/Audio/sfx_stalker_screech.mp3` | `SniperVsZombie_MainStage.cpp` → `OnZombieSpawned()` | stalker spawns | sharp scream / screech, different from the groan, 1-2s | ✅ exists |
| `data/Game/Audio/sfx_player_hurt.mp3` | `SniperVsZombie_MainStage.cpp` → `UpdatePlayerRadio()` | player loses HP | grunt / hit impact, < 1s | ✅ exists |
| `data/Game/Audio/sfx_heli_rotor_loop.mp3` | `SniperVsZombie_GameOver.cpp` → `SetupWin()` | win cutscene (loops) | helicopter rotor, must loop cleanly | ✅ exists |
| `data/Game/Audio/bgm_menu.mp3` | `SniperVsZombie_MainMenu.cpp` → `Init()` | main menu (loops) | calm / tense menu music | ✅ exists |
| `data/Game/Audio/bgm_stage.mp3` | `SniperVsZombie_MainStage.cpp` → `Init()` | whole stage incl. opening (loops) | tense action music | ✅ exists |
| `data/Game/Audio/bgm_win.mp3` | `SniperVsZombie_GameOver.cpp` → `Init()` | win ending (loops) | relief / victory | ❌ missing |
| `data/Game/Audio/bgm_lose.mp3` | `SniperVsZombie_GameOver.cpp` → `Init()` | both lose endings (loops) | sad / dark | ✅ exists |
| `data/Game/Audio/sfx_kill_confirm.mp3` | `SniperVsZombie_MainStage.cpp` → `OnZombieKilled()` | body-shot kill (added 2026-11-20, step 3) | short dry "tick" / hit confirm, < 0.3s | ❌ missing |
| `data/Game/Audio/sfx_headshot.mp3` | `SniperVsZombie_MainStage.cpp` → `OnZombieKilled()` | headshot kill (added 2026-11-20, step 3) | stronger "ding" or crunchy impact, clearly different from the kill tick, < 0.5s | ❌ missing |
| `data/Game/Audio/sfx_sniper_shot.mp3` | `SniperVsZombie_Camera.cpp` → `Shoot()` | shooting | (already in the project) | ✅ exists |

## Models / animations (.mv1)

| File (exact path) | Used in | What | Status |
|---|---|---|---|
| `data/Game/Models/Player/Player.mv1` | `SniperVsZombie_GameOver.cpp` → `SetupSniperDown()` | the new sniper body for the "sniper down" ending. Without it: no body, only the stalker attacking | ✅ exists |
| `data/Game/Models/Player/Anims/Death.mv1` | same | Mixamo death anim, played once. Without it (but with the model): the body is rotated -90° by code to lie down | ✅ exists |
| `data/Game/Models/Enemy/Enemy.mv1` + `Anims/Attack.mv1` | same | stalker attacking the body | ✅ exists |

**Mixamo rules for the player (same as the zombies):**
- Keep the `mixamorig:*` bone names. The engine attaches anims by bone name (`MV1AttachAnim(..., NameCheck=true)`), a mismatch = T-pose.
- Pipeline: Mixamo FBX → `tools/DxLibModelViewer_64bit.exe` → save as mesh (Player.mv1) / save as animation (Death.mv1), keep the `.fbm` texture folder next to it.
- Model scale: the code uses scale 1 (like the zombies). If the body is huge/tiny, tell Claude.

## Optional nice-to-have (not used by code yet)
- Helicopter take-off / landing animation (now the heli only has `Helicopter_engine_on.mv1`, movement is done by code).
- A short radio static loop to play under each message.

## Tuning notes after you add files
- Heli flies sideways or backwards in the win scene → change `HELI_MODEL_YAW_OFFSET` in StageConfig.h (try 90, -90, 180).
- Body/stalker floating or sinking on the tower → they stand at the stalker's last landing point Y (`STALKER_LANES` last jump). Tell Claude the floor height (CameraProbe F8 on the floor).
