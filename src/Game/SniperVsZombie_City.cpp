//---------------------------------------------------------------------------
//!	@file	SniperVsZombie_City.cpp
//! @brief	SniperVsZombie_City
//---------------------------------------------------------------------------

#include "SniperVsZombie_City.h"
#include "Component/ComponentStaticCollision.h"
#include "ObjectNames.h"
#include "SniperVsZombie_MainStage.h"

namespace SniperVsZombie {

//! @brief 初期化
//! @return 初期化終了
bool City::Init()
{
    Super::Init();

    SetName(Names::CITY);

    // lambda helper to spawn a City piece fast
    auto makeCity = [this](float3 position, float3 scale) {
        auto g = AddComponent<ComponentModel>("data/Game/Models/Stage/city_normal_fix.mv1");
        SetScaleAxisXYZ(scale);
        SetTranslate(position);
        return g;
    };

    float3 position{0.0f, 0.0f, 0.0f};
    float3 scale{1.0f, 1.0f, 1.0f};

    auto City = makeCity(position, scale);

    auto col = AddComponent<ComponentCollisionModel>();
    //false = build the collision once, not every frame. ComponentStaticCollision builds it at the real position(false=当たりを毎フレームではなく1回だけ作る。ComponentStaticCollisionが本当の位置で作る)
    col->AttachToModel(false);
    col->SetCollisionGroup(ComponentCollision::CollisionGroup::GROUND);
    AddComponent<ComponentStaticCollision>();

    return true;
}
}    // namespace SniperVsZombie
