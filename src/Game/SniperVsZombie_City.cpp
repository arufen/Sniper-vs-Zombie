//---------------------------------------------------------------------------
//!	@file	SniperVsZombie_City.cpp
//! @brief	SniperVsZombie_City
//---------------------------------------------------------------------------

#include "SniperVsZombie_City.h"
#include "Component/ComponentStaticCollision.h"
#include "ObjectNames.h"
#include "SniperVsZombie_MainStage.h"
#include "StageConfig.h"

namespace SniperVsZombie {

namespace {
constexpr const char* CITY_EXTENSION_MODEL =
    "data/Game/Models/Stage/city_extension.mv1";    //a ring of new blocks + roads around the old city, all 4 sides(元の街の4辺を囲む新しい区画と道路のリング)
}    // namespace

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

    //EXTENSION: more roads + buildings around the city, made by tools/blender/city_expand.py(拡張: 街の周りの道路と建物。tools/blender/city_expand.pyで作成)
    //added AFTER the collision, so it has no collision: zombies never walk there and it stays cheap(当たり判定の後に追加するので当たりなし。ゾンビは行かないので軽いまま)
    if(Config::CITY_EXTENSION_ENABLED)
        AddComponent<ComponentModel>(CITY_EXTENSION_MODEL);

    return true;
}
}    // namespace SniperVsZombie
