//----------------------------------------------------------------------------
//!	@file	ps_shadow_depth.fx
//!	@brief	shadow map pass: only the depth matters, the color is thrown away(シャドウマップ用: 深度だけが大事。色は捨てる)
//!	@note	used by src/Game/ShadowMap.cpp, runs ONCE when the stage loads(ShadowMap.cppが使う。ステージ読み込み時に1回だけ)
//----------------------------------------------------------------------------
#include "dxlib_ps.h"

// same input as ps_model.fx: vs_model.fx + the engine's geometry shader(ps_model.fxと同じ入力: vs_model.fx + エンジンのジオメトリシェーダー)
struct PS_INPUT_MODEL
{
	float4	position_       : SV_Position;
    float4  curr_position_  : CURR_POSITION;
	float3	world_position_ : WORLD_POSITION;
	float3	normal_         : NORMAL0;
	float4	diffuse_        : COLOR0;
	float2	uv0_            : TEXCOORD0;
    float4  prev_position_  : PREV_POSITION;
};

PS_OUTPUT main(PS_INPUT_MODEL input)
{
    PS_OUTPUT output;

    // see-through pixels (leaves, fences) must not block the moon(透明なピクセル(葉っぱ・フェンス)は月をさえぎらない)
    float alpha = DiffuseTexture.Sample(DiffuseSampler, input.uv0_).a * input.diffuse_.a;
    if (alpha < 0.5)
        discard;

    // the GPU writes the depth by itself. this color goes into an unused texture(深度はGPUが自動で書く。この色は使わないテクスチャへ)
    output.color0_ = float4(0.0, 0.0, 0.0, 0.0);
    return output;
}
