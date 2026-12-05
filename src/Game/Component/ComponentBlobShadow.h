#pragma once
#include <System/Scene.h>
#include <System/Component/Component.h>

USING_PTR(ComponentBlobShadow);

//a soft dark circle on the ground under the owner = a cheap fake shadow ("blob shadow")(持ち主の足元の地面に柔らかい暗い円=安い偽の影「ブロブシャドウ」)
//why not a real shadow? 20 animated zombies redrawn into a shadow map every frame is heavy. this is 2 triangles each(なぜ本物の影じゃない? 動くゾンビ20体を毎フレーム影用に描き直すのは重い。これは1体につき三角形2枚)
class ComponentBlobShadow : public Component
{
public:
    BP_COMPONENT_DECL(ComponentBlobShadow, u8"ブロブシャドウ(足元の丸い影)");

    void Init() override;

    //LateDraw = after the city is drawn, so the ground can't paint over the circle(LateDraw=街の描画の後。地面が円を上書きしない)
    void LateDraw() override;

    void GUI() override;

    //circle radius in world units(円の半径・ワールド単位)
    ComponentBlobShadowPtr SetRadius(float radius);

    //0 = invisible, 1 = solid black center(0=見えない、1=中心が真っ黒)
    ComponentBlobShadowPtr SetOpacity(float opacity);

private:
    //one circle texture shared by every blob, made the first time it's needed(全ブロブで共有する円のテクスチャ。最初に必要な時に作る)
    static int GetCircleTexture();

    float radius_  = 6.0f;
    float opacity_ = 0.55f;
    float fade_    = 1.0f;    //0..1, goes down while the owner is in the air (Stalker jump)(0〜1。持ち主が空中の間は下がる(ストーカーのジャンプ))

    //--------------------------------------------------------------------
    //! @name Cereal処理
    //--------------------------------------------------------------------
    //@{

    CEREAL_SAVELOAD(arc, ver)
    {
        arc(CEREAL_NVP(radius_), CEREAL_NVP(opacity_));

        arc(cereal::make_nvp("Component", cereal::base_class<Component>(this)));
    }

    //@}
};

CEREAL_CLASS_VERSION(ComponentBlobShadow, 1);
