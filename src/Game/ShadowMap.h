//---------------------------------------------------------------------------
//!	@file	ShadowMap.h
//! @brief	moon shadows from the buildings, drawn ONCE and reused every frame(建物の月の影。1回だけ描いて毎フレーム使い回す)
//---------------------------------------------------------------------------
#pragma once
#include <System/Scene.h>

namespace SniperVsZombie {
USING_PTR(ShadowMap);

//put ONE of these in a scene that draws the city, after ShaderCamera(街を描くシーンに1つだけ置く。ShaderCameraの後)
//how it works(仕組み):
// 1. look at the city from the moon and save how far each pixel is = the shadow map (a depth texture)(月から街を見て、各ピクセルの距離を保存=シャドウマップ)
// 2. ps_model.fx: "is something closer to the moon than me?" yes = I'm in shadow(ps_model.fx:「自分より月に近い物がある?」ある=影の中)
//why it's cheap: the player and the city never move, so step 1 runs only once, not every frame(軽い理由: プレイヤーも街も動かないので、手順1は毎フレームではなく1回だけ)
class ShadowMap : public Object
{
public:
    BP_OBJECT_DECL(ShadowMap, "SniperVsZombie::ShadowMap");

    bool Init() override;

    void Exit() override;

    //draw the shadow map again next frame, e.g. after a caster changed shape(次のフレームでシャドウマップを描き直す。影を落とす物の形が変わった時など)
    void RequestRedraw() { need_redraw_ = true; }

private:
    //Shadow timing = the first step of Scene::Draw(ShadowタイミングはScene::Drawの最初)
    void OnShadowTiming();

    //draws the casters from the moon into depth_. returns false if a model is still loading(影を落とす物を月から見てdepth_に描く。モデルが読み込み中ならfalse)
    bool DrawShadowMap();

    //puts the texture and the light matrix where ps_model.fx reads them(ps_model.fxが読む場所にテクスチャとライト行列を置く)
    void BindToShader();

    //models that cast a shadow: city, gate, wood tower(影を落とすモデル: 街、ゲート、木の塔)
    std::vector<ComponentModelPtr> FindCasters() const;

    //what ps_model.fx reads at b13. order and sizes must match the cbuffer in the shader(ps_model.fxがb13で読む内容。並びとサイズをシェーダーのcbufferと一致させる)
    struct ShaderInfo
    {
        float light_view_proj_[16];    //world -> shadow map, DxLib row-vector order(ワールド→シャドウマップ。DxLibの行ベクトル順)
        float enabled_;                //1 = shadow map is ready. an empty slot reads as 0 = no shadow(1=準備完了。空のスロットは0=影なし)
        float map_size_;               //texture size in pixels(テクスチャのピクセルサイズ)
        float pad_[2];                 //cbuffer size must be a multiple of 16 bytes(cbufferのサイズは16バイトの倍数)
    };

    std::shared_ptr<Texture>  depth_;    //the shadow map: distance from the moon(シャドウマップ: 月からの距離)
    std::shared_ptr<Texture>  color_;    //unused color target, the engine needs one to set the size(未使用のカラー。エンジンはサイズ設定にカラーが必要)
    std::shared_ptr<ShaderVs> vs_;       //vs_model.fx, same as normal drawing(通常描画と同じvs_model.fx)
    std::shared_ptr<ShaderPs> ps_;       //ps_shadow_depth.fx, writes nothing but depth(深度だけ書く)

    matrix light_view_      = matrix::identity();    //the moon's camera(月のカメラ)
    matrix light_proj_      = matrix::identity();    //ortho box around the play area(プレイエリアを囲む平行投影の箱)
    matrix light_view_proj_ = matrix::identity();    //both together, sent to the shader(2つを合わせたもの。シェーダーへ送る)
    int    cb_info_         = -1;                    //[DxLib] constant buffer handle(定数バッファハンドル)
    bool   need_redraw_     = true;                  //true = draw the shadow map at the next Shadow timing(true=次のShadowタイミングで描く)
    bool   ready_           = false;                 //true = depth_ has a finished shadow map(true=depth_に完成したシャドウマップがある)
};
}    // namespace SniperVsZombie
