//----------------------------------------------------------------------------
//!	@file	ps_zombie.fx
//!	@brief	zombie pixel shader = ps_model.fx + a see-through red outline(ゾンビ用 = ps_model.fx + 半透明の赤い輪郭)
//!	@note	set on the zombie model in src/Game/ZombieBody.cpp(ZombieBody.cppでゾンビのモデルに設定)
//!	@note	costs almost nothing: no extra draw, just a few more math lines per pixel(ほぼ無料: 追加の描画なし。ピクセルごとに計算が少し増えるだけ)
//!	@note	hot reload: save THIS file to see changes. saving ps_model.fx alone may not reload the zombies(この保存で再読み込み。ps_model.fxだけ保存してもゾンビは更新されないことがある)
//----------------------------------------------------------------------------

//============================================================================
// TUNING(調整値)
//============================================================================
static const float3 ZOMBIE_OUTLINE_COLOR   = float3(1.0, 0.08, 0.05);  //red(赤)
static const float  ZOMBIE_OUTLINE_OPACITY = 0.45;  //low = see-through, 1 = solid red(低い=透ける、1=真っ赤)
static const float  ZOMBIE_OUTLINE_START   = 0.35;  //edge-ness where the red begins. higher = thinner line(赤が始まる縁の度合い。高いほど細い線)
static const float  ZOMBIE_OUTLINE_FULL    = 0.75;  //edge-ness where it is full(最大になる縁の度合い)

// turns on the ZOMBIE OUTLINE block at the end of ps_model.fx(ps_model.fxの最後のZOMBIE OUTLINEを有効にする)
#define ZOMBIE_OUTLINE

// everything else (moon, toon bands, shadows, fog) is the normal model shader(それ以外(月・トゥーン・影・フォグ)は通常のモデル用シェーダー)
#include "ps_model.fx"
