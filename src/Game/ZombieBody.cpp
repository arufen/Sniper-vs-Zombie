//---------------------------------------------------------------------------
//!	@file	ZombieBody.cpp
//! @brief	ZombieBody
//---------------------------------------------------------------------------
#include "ZombieBody.h"
#include "StageConfig.h"
#include "Component/ComponentBlobShadow.h"
#include "Component/ComponentZombieLOD.h"

namespace SniperVsZombie {

static const char* ZOMBIE_MODEL_PATH = "data/Game/Models/Enemy/Enemy.mv1";

//ps_model.fx + a red see-through outline. ONE shader for all zombies, made the first time it's needed(ps_model.fx+半透明の赤い輪郭。全ゾンビで1つ。最初に必要になった時に作る)
//static like the engine's own shader cache, so it lives until the game closes(エンジン自身のシェーダーキャッシュと同じくstatic。ゲーム終了まで残る)
static ShaderPs* GetZombieShader()
{
    static std::shared_ptr<ShaderPs> ps = std::make_shared<ShaderPs>("data/Shader/ps_zombie", Model::PS_VARIANT_COUNT);
    return ps.get();
}

ZombieBodyParts AddZombieBody(Object* owner)
{
    ZombieBodyParts parts;

    //MODEL + ANIMS. add a new Mixamo anim here ONLY after the .mv1 file really exists(モデルとアニメ。Mixamoの新アニメは.mv1ができてから追加)
    auto model = owner->AddComponent<ComponentModel>(ZOMBIE_MODEL_PATH);
    model->SetAnimation({
        {"attack",         "data/Game/Models/Enemy/Anims/Attack.mv1", 0, 1.0f}, // Attack
        {  "walk",           "data/Game/Models/Enemy/Anims/Walk.mv1", 0, 3.0f}, // Walk
        {  "dead",           "data/Game/Models/Enemy/Anims/Dead.mv1", 0, 1.0f}, // Dead
        {  "jump", "data/Game/Models/Enemy/Anims/Jump_NoInPlace.mv1", 0, 1.5f}, // Jump
    });
    model->SetShader(nullptr, GetZombieShader());    //nullptr = keep the normal vertex shader(nullptr=通常の頂点シェーダーのまま)

    //LOD - far zombies draw the low-poly "LOD1" mesh, if the model has one(LOD。遠いゾンビはモデルに"LOD1"メッシュがあれば低ポリを描く)
    owner->AddComponent<ComponentZombieLOD>();

    //BLOB SHADOW - a soft dark circle at the feet. much cheaper than a real shadow(ブロブシャドウ。足元の柔らかい暗い円。本物の影よりずっと軽い)
    owner->AddComponent<ComponentBlobShadow>()->SetRadius(Config::ZOMBIE_BLOB_RADIUS)->SetOpacity(Config::ZOMBIE_BLOB_OPACITY);

    //FEET - to stand(足。立つ用)
    parts.feet = owner->AddComponent<ComponentCollisionCapsule>();
    parts.feet->SetRadius(3.0f)->SetHeight(10.0f)->SetCollisionGroup(ComponentCollision::CollisionGroup::ENEMY)->UseGravity();

    //BODY - follows the hips bone(胴体。腰のボーンに追従)
    parts.body = owner->AddComponent<ComponentCollisionCapsule>();
    parts.body->SetRadius(2.0f)->SetHeight(9.0f)->SetTranslate({5.0f, -35.0f, 0.0f})->SetCollisionGroup(ComponentCollision::CollisionGroup::ENEMY);
    parts.body->AttachToModel("mixamorig:Hips");

    //HEAD - follows the head bone(頭。頭のボーンに追従)
    parts.head = owner->AddComponent<ComponentCollisionCapsule>();
    parts.head->SetRadius(3.0f)->SetHeight(5.0f)->SetTranslate({0.0f, -11.0f, 0.0f})->SetCollisionGroup(ComponentCollision::CollisionGroup::ENEMY);
    parts.head->AttachToModel("mixamorig:Head");

    return parts;
}

}    // namespace SniperVsZombie
