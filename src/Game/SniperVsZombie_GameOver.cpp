//---------------------------------------------------------------------------
//!	@file	SniperVsZombie_GameOver.cpp
//! @brief	SniperVsZombie_GameOver
//---------------------------------------------------------------------------
#include "SniperVsZombie_GameOver.h"
#include "ObjectNames.h"
#include "ShaderCamera.h"
#include "ShadowMap.h"
#include "CameraProbe.h"
#include "StageConfig.h"
#include "StoryText.h"
#include "AssetPaths.h"
#include "SoundUtil.h"
#include "HudText.h"
#include "SniperVsZombie_City.h"
#include "SniperVsZombie_Sky.h"
#include "SniperVsZombie_WoodTower.h"
#include "SniperVsZombie_Helicopter.h"
#include "SniperVsZombie_NormalZombie.h"
#include "SniperVsZombie_MainStage.h"
#include "SniperVsZombie_MainMenu.h"
#include "SniperVsZombie_Gate.h"
#include <Game/Component/ComponentBlackScreen.h>
#include <Game/Component/ComponentButton.h>
#include <Game/Component/ComponentFlightPath.h>
#include <algorithm>

namespace SniperVsZombie {

namespace {
constexpr int SNIPER_DOWN_TINT_ALPHA = 60;    //light red over the whole sniper-down scene(狙撃手ダウンの場面全体に薄い赤)
}

//! @brief 初期化
//! @return 初期化済み
bool SniperVsZombie_GameOver::Init()
{
    //the scene object is reused between plays, so reset everything(シーンは使い回されるので全部リセット)
    resultDelay_      = -1.0f;
    showResult_       = false;
    winRadioStep_     = 0;
    wasLeftMouseDown_ = true;
    retryButton_.reset();
    menuButton_.reset();

    //MAP - same positions as MainStage, from StageConfig.h(マップ。MainStageと同じ位置をStageConfig.hから)
    Scene::Object::Create<City>();
    auto woodTower = Scene::Object::Create<WoodTower>();
    woodTower->SetTranslate(Config::WOOD_TOWER_POSITION);
    woodTower->SetRotationAxisXYZ(Config::WOOD_TOWER_ROTATION);

    //Sky
    Scene::Object::Create<Sky>();
    Scene::Object::Create<ShaderCamera>();    //sends the real camera position to ps_model.fx(本当のカメラ位置をps_model.fxへ送る)
    Scene::Object::Create<ShadowMap>();       //building shadows, drawn once after the city loads(建物の影。街の読み込み後に1回だけ描く)
    CreateCameraProbe();                      //dev tool: F7 show, F8 copy camera position. Debug only(開発ツール: F7表示、F8でカメラ位置をコピー。Debugのみ)

    //Load helicopter - parked on the roof unless the win cutscene flies it(ヘリ。勝利カットシーン以外は屋上に停まったまま)
    auto heli = Scene::Object::Create<Helicopter>();
    heli->SetTranslate(Config::HELI_POSITION);
    heli->SetScaleAxisXYZ(Config::HELI_SCALE);
    heli->SetRotationAxisXYZ(Config::HELI_ROTATION_STAGE);
    helicopter_ = heli;

    //GATE - a different name, so the cutscene zombie walks to the fake "Gate" point instead(別名にする。カットシーンのゾンビは偽"Gate"地点へ歩く)
    auto gate = Scene::Object::Create<Gate>();
    gate->SetName(Names::GATE_CUTSCENE);
    gate->RemoveComponent<ComponentCollisionModel>();    // don't need collision for the cutscene
    gate->SetTranslate(Config::GATE_POSITION);
    gate->SetScaleAxisXYZ(Config::GATE_SCALE);
    gate->SetRotationAxisXYZ(Config::GATE_ROTATION);

    //RADIO(無線)
    radio_ = CreateRadio();

    //CUTSCENE CAMERA - fades in by itself, so the 2s black screen fade does not hide the start(自分でフェードインする。2秒の暗転で冒頭が隠れないように)
    auto camera = Scene::Object::Create<Object>();
    camera->SetName(Names::CAMERA);
    cutscene_ = camera->AddComponent<ComponentCameraPath>();
    cutscene_->SetFadeInAtStart(true)->SetOnFinished([this]() { OnCutsceneFinished(); });

    //BGM - win or lose music(勝ち/負けの音楽)
    bgm_ = Sound::Load(isWin_ ? Assets::BGM_WIN : Assets::BGM_LOSE);
    Sound::PlayBgm(bgm_, Config::BGM_VOLUME);

    //the result (set by MainStage) picks the ending(MainStageが設定した結果でエンディングを選ぶ)
    switch(result_) {
    case GameResult::Win:
        SetupWin();
        break;
    case GameResult::GateBreached:
        SetupGateBreached();
        break;
    case GameResult::SniperDown:
        SetupSniperDown();
        break;
    }
    cutscene_->Play();

    //BLACK SCREEN TRANSITION - only for leaving(退出用のみ)
    auto blackScreenObj = Scene::Object::Create<Object>();
    blackScreenObj->SetName(Names::BLACK_SCREEN);
    blackScreen_ = blackScreenObj->AddComponent<ComponentBlackScreen>();

    return true;
}

void SniperVsZombie_GameOver::SetupWin()
{
    //HELICOPTER: roof (W2) -> beside the tower, hover (the sniper hops in), hover a bit more after the cut, then leave (W3)(ヘリ: 屋上(W2)→塔の横、ホバリング(狙撃手が飛び乗る)、カット後に少しホバリング、離脱(W3))
    //AddPoint time = seconds to fly from the point before(AddPointの時間=前の点から飛ぶ秒数)
    if(auto heli = helicopter_.lock()) {
        heli->AddComponent<ComponentFlightPath>()
            ->AddPoint(Config::HELI_WIN_HOVER, 0.0f)
            ->AddPoint(Config::HELI_TOWER_HOVER, Config::HELI_APPROACH_TIME)
            ->AddPoint(Config::HELI_TOWER_HOVER, Config::HELI_PICKUP_TIME + Config::HELI_HOVER_TIME)
            ->AddPoint(Config::HELI_WIN_LEAVE, Config::HELI_FLY_OUT_TIME)
            ->SetFaceTravel(true, Config::HELI_MODEL_YAW_OFFSET)
            ->SetBob(Config::HELI_HOVER_BOB)
            ->Play();
    }

    //CAMERA: 2 shots. ComponentCameraPath fades to black between them = the cut-away(カメラ: 2ショット。間でComponentCameraPathが暗転する=カットアウェイ)
    //both shots look at the helicopter (follow target), so the targets here are only used if it is gone(両ショットともヘリを見る(追従)。ここの注視点はヘリが無い時だけ使う)
    const float shot1 = Config::HELI_APPROACH_TIME + Config::HELI_PICKUP_TIME;
    const float shot2 = Config::HELI_HOVER_TIME + Config::HELI_FLY_OUT_TIME;
    cutscene_->SetShots({
        //shot 1: the sniper's eyes, the heli comes to YOU(ショット1: 狙撃手の目。ヘリが「自分」の所へ来る)
        {         Config::WIN_POV_EYE,   Config::HELI_WIN_HOVER,        Config::WIN_POV_EYE, Config::HELI_TOWER_HOVER, shot1},
        //shot 2: outside, the tower is empty now, the heli flies away(ショット2: 外から。塔はもう空、ヘリが飛び去る)
        {Config::WIN_CAMERA_EYE_START, Config::HELI_TOWER_HOVER, Config::WIN_CAMERA_EYE_END,   Config::HELI_WIN_LEAVE, shot2},
    });
    cutscene_->SetFollowTarget(helicopter_);

    sfxHeli_ = Sound::Load(Assets::SFX_HELI_ROTOR_LOOP);
    Sound::PlayLoop(sfxHeli_, Config::SFX_HELI_VOLUME);

    winRadioStep_ = 1;
}

void SniperVsZombie_GameOver::SetupGateBreached()
{
    //CAMERA: L10 -> L11, down to the broken gate(カメラ: L10→L11、壊れたゲートへ)
    cutscene_->SetShots({Config::GATE_BREACH_SHOT});

    //fake "Gate" point behind the gate, the zombie walks through toward it(ゲートの奥の偽"Gate"地点。ゾンビはそこへ向かって通り抜ける)
    auto path = Scene::Object::Create<Object>();
    path->SetTranslate({70.222f, 4.138f, 900.0f});
    path->SetName(Names::GATE);

    //the zombie that broke in(侵入したゾンビ)
    auto enemy = Scene::Object::Create<NormalZombie>();
    enemy->SetTranslate({70.260f, 3.801f, 740.620f});
    enemy->SetScaleAxisXYZ({0.7f, 0.7f, 0.7f});
    enemy->SetRotationAxisXYZ({0.0f, 180.0f, 0.0f});
    enemy->SetMoveSpeed(0.1f);    // now reliably applied on the enemy's first Update() tick

    if(auto gate = Scene::Object::Get<Gate>(Names::GATE_CUTSCENE))
        gate->DestroyGate();

    sfxGateBreak_ = Sound::Load(Assets::SFX_GATE_BREAK);
    Sound::Play(sfxGateBreak_, Config::SFX_GATE_VOLUME);

    radio_->Say(Story::RADIO_GATE_LOST);
}

void SniperVsZombie_GameOver::SetupSniperDown()
{
    //CAMERA: S10 -> S11 on the tower(カメラ: 塔の上でS10→S11)
    cutscene_->SetShots({Config::SNIPER_DOWN_SHOT});

    //D2 = where the stalker's jump ends (both lanes end on the tower). D1 = the player spot, same floor height(D2=ストーカーのジャンプの終点。D1=プレイヤーの位置、同じ床の高さ)
    const float3 stalker_pos = Config::STALKER_LANES.front().jumps.back();
    const float3 body_pos    = {Config::PLAYER_SPAWN_POSITION.x, stalker_pos.y, Config::PLAYER_SPAWN_POSITION.z};

    //DEAD SNIPER - only if the new player model exists (see RequiredAssets.md)(倒れた狙撃手。新しいプレイヤーモデルがある時だけ)
    if(Sound::FileExists(Assets::PLAYER_MODEL)) {
        auto body = Scene::Object::Create<Object>();
        body->SetName(Names::CUTSCENE_PLAYER);
        body->SetTranslate(body_pos);
        body->SetRotationToPosition(stalker_pos);    //fall facing the stalker(ストーカーの方を向いて倒れる)

        auto model = body->AddComponent<ComponentModel>(Assets::PLAYER_MODEL);
        if(Sound::FileExists(Assets::PLAYER_ANIM_DEATH)) {
            model->SetAnimation({
                {"death", Assets::PLAYER_ANIM_DEATH, 1, 1.0f}
            });
            model->PlayAnimation("death", false);
        }
        else {
            //no death anim yet: lie the model down by code(死亡アニメがまだ無い: コードでモデルを寝かせる)
            float3 rot = body->GetRotationAxisXYZ();
            body->SetRotationAxisXYZ({-90.0f, rot.y, rot.z});
        }
    }

    //STALKER - model only (no AI, no collision), attacking the body forever(ストーカー。モデルだけ(AI・当たり判定なし)、体を攻撃し続ける)
    auto stalker = Scene::Object::Create<Object>();
    stalker->SetName(Names::CUTSCENE_STALKER);
    stalker->SetTranslate(stalker_pos);
    stalker->SetRotationToPosition(body_pos);
    auto model = stalker->AddComponent<ComponentModel>(Assets::ZOMBIE_MODEL);
    model->SetAnimation({
        {"attack", Assets::ZOMBIE_ANIM_ATTACK, 0, 1.0f}
    });
    model->PlayAnimation("attack", true);

    radio_->Say(Story::RADIO_SNIPER_LOST);
}

void SniperVsZombie_GameOver::UpdateWinRadio()
{
    const float t = cutscene_ ? cutscene_->GetTime() : 0.0f;

    const float pickup_start = Config::HELI_APPROACH_TIME;    //heli arrived over the tower(ヘリが塔の上に着いた)
    const float cut_time =
        Config::HELI_APPROACH_TIME + Config::HELI_PICKUP_TIME;      //middle of the black fade = the sniper is inside now(暗転の真ん中=狙撃手はもう中)
    const float leave_time = cut_time + Config::HELI_HOVER_TIME;    //heli starts to leave(ヘリが離脱を始める)

    //1: arrived beside the tower -> "get in!"(塔の横に到着→「乗れ！」)
    if(winRadioStep_ == 1 && t >= pickup_start) {
        radio_->Say(Story::RADIO_HELI_PICKUP);
        winRadioStep_ = 2;
    }
    //2: heli leaves -> "extraction complete". the sniper got in during the black fade(ヘリ離脱→「脱出成功」。狙撃手は暗転中に乗った)
    else if(winRadioStep_ == 2 && t >= leave_time) {
        radio_->Say(Story::RADIO_HELI_ESCAPE);
        winRadioStep_ = 3;
    }
}

void SniperVsZombie_GameOver::OnCutsceneFinished()
{
    resultDelay_ = Config::RESULT_DELAY;
}

void SniperVsZombie_GameOver::ShowResult()
{
    showResult_ = true;

    //BUTTONS - made only now, so they can not be clicked during the cutscene(ボタン。今作るのでカットシーン中は押せない)
    auto retryButtonObj = Scene::Object::Create<Object>();
    retryButtonObj->SetName("RetryButton");
    retryButton_ = retryButtonObj->AddComponent<ComponentButton>();
    retryButton_->Setup({66.0f, 400.0f}, {200.0f, 60.0f}, "RETRY", GetColor(0, 200, 0), [this]() {
        blackScreen_->StartFadeOut([]() { Scene::Change(Scene::GetScene<SniperVsZombie_MainStage>()); });
    });

    auto menuButtonObj = Scene::Object::Create<Object>();
    menuButtonObj->SetName("MenuButton");
    menuButton_ = menuButtonObj->AddComponent<ComponentButton>();
    menuButton_->Setup({66.0f, 480.0f}, {200.0f, 60.0f}, "MENU", GetColor(200, 0, 0), [this]() {
        blackScreen_->StartFadeOut([]() { Scene::Change(Scene::GetScene<SniperVsZombie_MainMenu>()); });
    });
}

void SniperVsZombie_GameOver::Update()
{
    __super::Update();

    //SKIP - click during the cutscene jumps to the result(スキップ。カットシーン中のクリックで結果へ)
    const bool left_down   = (GetMouseInput() & MOUSE_INPUT_LEFT) != 0;
    const bool click_start = left_down && !wasLeftMouseDown_;
    wasLeftMouseDown_      = left_down;

    if(cutscene_ && cutscene_->IsPlaying()) {
        if(isWin_)
            UpdateWinRadio();
        if(click_start) {
            cutscene_->Skip();
            radio_->Clear();
            resultDelay_ = 0.0f;    //no extra wait after a skip(スキップ後は待たない)
        }
    }

    //RESULT - after the short delay(結果。短い待ちの後)
    if(resultDelay_ >= 0.0f && !showResult_) {
        resultDelay_ -= GetDeltaTime();
        if(resultDelay_ <= 0.0f)
            ShowResult();
    }
}

void SniperVsZombie_GameOver::PostDraw()
{
    __super::PostDraw();

    //SNIPER DOWN - light red tint over the whole scene(狙撃手ダウン。場面全体に薄い赤)
    if(result_ == GameResult::SniperDown) {
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, SNIPER_DOWN_TINT_ALPHA);
        DrawBox(0, 0, WINDOW_W, WINDOW_H, GetColor(120, 0, 0), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    }

    if(cutscene_)
        cutscene_->DrawFade();
    radio_->DrawRadio();

    //RESULT TEXT + BUTTONS - only after the cutscene(結果の文字とボタン。カットシーンの後だけ)
    if(showResult_) {
        SetFontSize(64);
        if(isWin_) {
            DrawTextWithAlign(Story::RESULT_WIN_EN, GetColor(0, 255, 0), 0, WINDOW_H / 2 - 32, 1);
            SetFontSize(50);
            DrawTextWithAlign(Story::RESULT_WIN_JP, GetColor(0, 255, 0), 0, WINDOW_H / 2 + 32, 1);
        }
        else {
            DrawTextWithAlign(Story::RESULT_LOSE_EN, GetColor(255, 0, 0), 0, WINDOW_H / 2 - 32, 1);
            SetFontSize(50);
            //was "救出作戦完了" (complete) for a loss too, a copy-paste bug(負けでも「完了」になっていた。コピペのバグ)
            DrawTextWithAlign(
                result_ == GameResult::SniperDown ? Story::RESULT_SNIPER_JP : Story::RESULT_GATE_JP, GetColor(255, 0, 0), 0, WINDOW_H / 2 + 32, 1);
        }

        SetFontSize(20);
        DrawStats();

        if(retryButton_)
            retryButton_->DrawButton();
        if(menuButton_)
            menuButton_->DrawButton();
    }

    //BLACK SCREEN TRANSITION - draw LAST so it covers everything above during fades
    blackScreen_->DrawBlackScreen();
}

void SniperVsZombie_GameOver::DrawStats()
{
    //2 columns around the screen center: gray label right-aligned, white number left-aligned(画面中央を挟んで2列: 灰色の名前は右寄せ、白い数値は左寄せ)
    const int          center_x = WINDOW_W / 2;
    const int          gap      = 16;
    const int          line     = Hud::GetLineHeight();
    const unsigned int gray     = GetColor(190, 190, 190);
    const unsigned int white    = GetColor(255, 255, 255);
    int                y        = WINDOW_H / 2 + 95;    //under the big result title(大きな結果タイトルの下)

    auto label = [&](const char* text) { Hud::DrawLabelRight(center_x - gap, y, gray, "%s", text); };

    label(Story::RESULT_STAT_SCORE);
    Hud::DrawLabel(center_x + gap, y, white, "%d", stats_.score);
    y += line;

    label(Story::RESULT_STAT_CIVILIANS);
    Hud::DrawLabel(center_x + gap, y, white, "%d / %d", stats_.civilians_saved, stats_.civilians_total);
    y += line;

    label(Story::RESULT_STAT_KILLS);
    Hud::DrawLabel(center_x + gap, y, white, "%d", stats_.kills);
    y += line;

    label(Story::RESULT_STAT_HEADSHOT);
    Hud::DrawLabel(center_x + gap, y, white, "%d%%  (%d / %d)", stats_.GetHeadshotPercent(), stats_.headshots, stats_.kills);
    y += line;

    label(Story::RESULT_STAT_ACCURACY);
    Hud::DrawLabel(center_x + gap, y, white, "%d%%  (%d / %d)", stats_.GetAccuracyPercent(), stats_.kills, stats_.shots);
    y += line;

    label(Story::RESULT_STAT_GATE);
    Hud::DrawLabel(center_x + gap, y, white, "%d%%", static_cast<int>(stats_.gate_hp_ratio * 100.0f + 0.5f));
    y += line;

    const int seconds = static_cast<int>(stats_.play_time);
    label(Story::RESULT_STAT_TIME);
    Hud::DrawLabel(center_x + gap, y, white, "%d:%02d", seconds / 60, seconds % 60);
}

void SniperVsZombie_GameOver::Exit()
{
    Sound::Release(bgm_);
    Sound::Release(sfxHeli_);
    Sound::Release(sfxGateBreak_);
    Hud::ReleaseFont();    //the radio used the HUD font(無線がHUDフォントを使った)
}

}    // namespace SniperVsZombie
