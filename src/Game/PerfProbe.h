//---------------------------------------------------------------------------
//!	@file	PerfProbe.h
//! @brief	dev tool: shows FPS, frame time and the map collision rebuild cost(開発ツール: FPS・フレーム時間・マップ当たり判定の作り直しコストを表示)
//---------------------------------------------------------------------------
#pragma once
#include <System/Scene.h>

namespace SniperVsZombie {
USING_PTR(PerfProbe);

//how to use: F3 = show/hide, F11 = old mode (rebuild map collision every frame) on/off(使い方: F3=表示/非表示、F11=旧モード(毎フレーム当たりを作り直す)のオン/オフ)
//compare the numbers with old mode ON and OFF, then write them in PLAN.md(旧モードON/OFFで数値を比べて、PLAN.mdに書く)
//why the "rebuild" line: with VSync, FPS stays at 60 (16.7 ms) until a frame is too slow, so FPS hides small wins(なぜ「rebuild」の行? VSyncだと遅くなりすぎるまでFPSは60(16.7ms)のまま。小さな改善が見えない)
//the rebuild line is timed directly, so it shows the cost even when FPS doesn't move. peak shows spikes(rebuildの行は直接計っているので、FPSが動かなくてもコストが見える。peakは引っかかりを見せる)
class PerfProbe : public Object
{
public:
    BP_OBJECT_DECL(PerfProbe, "SniperVsZombie::PerfProbe");

    bool Init() override;

    void Update() override;

    void PostDraw() override;

    static constexpr int TOGGLE_KEY   = KEY_INPUT_F3;     //F1/F2/F4/F5/F6 are taken by the engine(F1/F2/F4/F5/F6はエンジンが使用中)
    static constexpr int OLD_MODE_KEY = KEY_INPUT_F11;    //not F12: it breaks into the debugger in Visual Studio(F12はダメ: VSでデバッガが止まる)

private:
    bool  visible_    = false;    //hidden at start, F3 shows it(最初は非表示。F3で表示)
    float frame_ms_   = 0.0f;     //smoothed time of one frame(なめらかにした1フレームの時間)
    float rebuild_ms_ = 0.0f;     //smoothed map collision rebuild time per frame(なめらかにした1フレームの当たり作り直し時間)
    float peak_ms_    = 0.0f;     //slowest frame in the last second(直近1秒で一番遅いフレーム)
    float peak_timer_ = 0.0f;
    float peak_now_   = 0.0f;
};

//call in a scene's Init(シーンのInitで呼ぶ)
void CreatePerfProbe();

}    // namespace SniperVsZombie
