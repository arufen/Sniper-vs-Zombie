#include <Game/Component/ComponentStaticCollision.h>
#include <System/Component/ComponentCollisionModel.h>
#include <System/Component/ComponentModel.h>

void ComponentStaticCollision::Init()
{
    __super::Init();

    SetName<Component>("StaticCollision");
}

void ComponentStaticCollision::Update()
{
    __super::Update();

    //normal: only once. dev test mode: every frame, like the old default(通常: 1回だけ。開発テストモード: 昔のデフォルトのように毎フレーム)
    if(built_ && !refresh_every_frame_)
        return;

    if(Rebuild())
        built_ = true;
}

bool ComponentStaticCollision::Rebuild()
{
    auto model = GetOwner()->GetComponent<ComponentModel>();
    auto col   = GetOwner()->GetComponent<ComponentCollisionModel>();
    if(!model || !col || !model->IsValid() || !model->GetModelClass())
        return false;

    const LONGLONG start = DxLib::GetNowHiPerformanceCount();    //microseconds(マイクロ秒)

    //ComponentModel::Update may not have run yet this frame, so set the matrix here (same trick as ShadowMap)(ComponentModel::Updateがこのフレームまだ動いていないかもしれないので、ここで行列を設定する。ShadowMapと同じ方法)
    model->GetModelClass()->setWorldMatrix(model->GetWorldMatrix());

    //the same 2 calls ComponentCollisionModel::Draw does every frame when update=true, but only once(update=trueの時にComponentCollisionModel::Drawが毎フレーム行う2つの処理。ただし1回だけ)
    const int handle = model->GetModel();
    DxLib::MV1RefreshReferenceMesh(handle, -1, TRUE);    //only used by the polygon debug draw(ポリゴンのデバッグ表示だけに使う)
    DxLib::MV1RefreshCollInfo(handle, -1);               //the data that bullets and zombie feet really check(弾とゾンビの足が実際に判定するデータ)

    rebuild_ms_ += static_cast<float>(DxLib::GetNowHiPerformanceCount() - start) / 1000.0f;
    return true;
}

float ComponentStaticCollision::TakeRebuildMs()
{
    const float ms = rebuild_ms_;
    rebuild_ms_    = 0.0f;
    return ms;
}

void ComponentStaticCollision::GUI()
{
    __super::GUI();

    ImGui::Begin(GetOwner()->GetName().data());
    {
        ImGui::Separator();
        if(ImGui::TreeNode(u8"Static Collision")) {
            bool enable = GetStatus(StatusBit::Enable);
            if(ImGui::Checkbox(u8"有効", &enable))
                SetStatus(StatusBit::Enable, enable);

            ImGui::Text(built_ ? "built (作成済み)" : "waiting for model (モデル待ち)");
            if(ImGui::Button("rebuild now (今すぐ作り直す)"))
                Rebuild();
            if(ImGui::Button(u8"削除"))
                GetOwner()->RemoveComponent(shared_from_this());
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

CEREAL_REGISTER_TYPE(ComponentStaticCollision)
CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentStaticCollision)
