//---------------------------------------------------------------------------
//!	@file	PerfProbe.cpp
//! @brief	dev tool: shows FPS, frame time and the map collision rebuild cost(開発ツール: FPS・フレーム時間・マップ当たり判定の作り直しコストを表示)
//---------------------------------------------------------------------------

#include "PerfProbe.h"
#include "ObjectNames.h"
#include <Game/Component/ComponentStaticCollision.h>
#include <Game/Component/ComponentZombieLOD.h>

namespace SniperVsZombie {

namespace {
constexpr float SMOOTH = 0.05f;    //0..1, small = calmer numbers(0〜1。小さいほど数字が落ち着く)
}

//! @brief 初期化
//! @return 初期化終了
bool PerfProbe::Init()
{
    Super::Init();

    SetName(Names::PERF_PROBE);

    //start every stage in the new (fast) mode, even if old mode was left on(旧モードが残っていても、ステージは毎回新しい(速い)モードで始める)
    ComponentStaticCollision::SetRefreshEveryFrame(false);

    return true;
}

void PerfProbe::Update()
{
    Super::Update();

    if(IsKeyDown(TOGGLE_KEY))
        visible_ = !visible_;

    if(visible_ && IsKeyDown(OLD_MODE_KEY))
        ComponentStaticCollision::SetRefreshEveryFrame(!ComponentStaticCollision::IsRefreshEveryFrame());

    //always read it, so the number doesn't pile up while hidden(非表示中も読む。数字が溜まらないように)
    const float rebuild = ComponentStaticCollision::TakeRebuildMs();
    const float frame   = GetDeltaTime() * 1000.0f;

    frame_ms_   += (frame - frame_ms_) * SMOOTH;
    rebuild_ms_ += (rebuild - rebuild_ms_) * SMOOTH;

    //peak = worst frame of the last second. spikes feel worse than a low average(ピーク=直近1秒の最悪フレーム。平均より引っかかりの方が気になる)
    peak_now_    = std::max(peak_now_, frame);
    peak_timer_ += GetDeltaTime();
    if(peak_timer_ >= 1.0f) {
        peak_ms_    = peak_now_;
        peak_now_   = 0.0f;
        peak_timer_ = 0.0f;
    }
}

void PerfProbe::PostDraw()
{
    Super::PostDraw();

    if(!visible_)
        return;

    //top right, so it doesn't cover CameraProbe (bottom left)(右上。CameraProbe(左下)と重ならないように)
    const int w = 360;
    const int x = WINDOW_W - w - 10;
    const int y = 10;
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 170);
    DrawBox(x - 5, y - 5, x + w, y + 115, GetColor(0, 0, 0), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    const unsigned int white  = GetColor(255, 255, 255);
    const unsigned int yellow = GetColor(255, 220, 80);
    const unsigned int red    = GetColor(255, 90, 90);
    const bool         old    = ComponentStaticCollision::IsRefreshEveryFrame();

    const int old_font_size = GetFontSize();    //put it back after, other text uses the global size too(後で戻す。他の文字もグローバルサイズを使う)
    SetFontSize(16);
    DrawFormatString(x, y, yellow, "PERF PROBE  [F3] hide  [F11] old mode");
    DrawFormatString(x, y + 20, white, "FPS %.1f   frame %.2f ms   peak %.2f ms", GetFPS(), frame_ms_, peak_ms_);
    DrawFormatString(x, y + 40, white, "map collision rebuild: %.3f ms/frame", rebuild_ms_);
    DrawFormatString(x, y + 60, old ? red : white, old ? "OLD mode: rebuild EVERY frame" : "NEW mode: built once");

    //ZOMBIES: how many, how many use the low mesh, triangles drawn by all of them(ゾンビ: 何体、何体が低ポリ、全員で描いている三角形の数)
    int zombies = 0, low = 0, tris = 0;
    for(auto& obj : Scene::GetObjectsPtr<Object>()) {
        if(!obj)
            continue;
        if(auto lod = obj->GetComponent<ComponentZombieLOD>()) {
            zombies++;
            low  += lod->IsLow() ? 1 : 0;
            tris += lod->GetDrawnTriangles();
        }
    }
    DrawFormatString(x, y + 80, white, "zombies %d (low %d)   tris %d", zombies, low, tris);
    SetFontSize(old_font_size);
}

void CreatePerfProbe()
{
    Scene::Object::Create<PerfProbe>();
}

}    // namespace SniperVsZombie
