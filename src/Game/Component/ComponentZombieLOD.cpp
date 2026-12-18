#include <Game/Component/ComponentZombieLOD.h>
#include <Game/StageConfig.h>
#include <System/Component/ComponentModel.h>
#include <cwctype>

namespace Config = SniperVsZombie::Config;    //StageConfig.h lives in the game namespace(StageConfig.hはゲームの名前空間の中)

namespace {
//true if the frame name has "lod1" in it, any upper/lower case (Blender name: Zombie_LOD1)(フレーム名に"lod1"があればtrue。大文字小文字は問わない。Blenderの名前: Zombie_LOD1)
bool IsLowName(const TCHAR* name)
{
    if(!name)
        return false;
    std::wstring lower;
    for(const TCHAR* c = name; *c; ++c) lower += static_cast<wchar_t>(std::towlower(static_cast<wint_t>(*c)));
    return lower.find(L"lod1") != std::wstring::npos;
}
}    // namespace

void ComponentZombieLOD::Init()
{
    __super::Init();

    SetName<Component>("ZombieLOD");
}

bool ComponentZombieLOD::FindMeshFrames()
{
    auto model = GetOwner()->GetComponent<ComponentModel>();
    if(!model || !model->IsValid())
        return false;

    const int handle = model->GetModel();
    high_frames_.clear();
    low_frames_.clear();
    high_tris_ = 0;
    low_tris_  = 0;

    //only frames that really hold a mesh. bones are frames too, but have no mesh(本当にメッシュを持つフレームだけ。骨もフレームだがメッシュは無い)
    const int frame_count = DxLib::MV1GetFrameNum(handle);
    for(int i = 0; i < frame_count; ++i) {
        if(DxLib::MV1GetFrameMeshNum(handle, i) <= 0)
            continue;
        const int tris = DxLib::MV1GetFrameTriangleNum(handle, i);
        if(IsLowName(DxLib::MV1GetFrameName(handle, i))) {
            low_frames_.push_back(i);
            low_tris_ += tris;
        }
        else {
            high_frames_.push_back(i);
            high_tris_ += tris;
        }
    }

    has_lod_ = Config::ZOMBIE_LOD_ENABLED && !low_frames_.empty() && !high_frames_.empty();
    return true;
}

float ComponentZombieLOD::GetEffectiveDistance() const
{
    //camera position = translate of the inverse view matrix (same trick as ShaderCamera)(カメラ位置=ビュー行列の逆行列の移動成分。ShaderCameraと同じ方法)
    matrix view;
    view                = GetCameraViewMatrix();
    const matrix camera = inverse(view);
    const float  dist   = static_cast<float>(length(GetOwner()->GetTranslate() - camera.translate()));

    //how big things look depends on tan(fov / 2). smaller fov (scope) = bigger on screen = "closer"(見た目の大きさはtan(fov/2)で決まる。fovが小さい(スコープ)=画面で大きい=「近い」)
    const float base_half = Config::ZOMBIE_LOD_BASE_FOV * 0.5f * (DX_PI_F / 180.0f);
    const float now_half  = DxLib::GetCameraFov() * 0.5f;    //radians(ラジアン)
    if(now_half <= 0.0f)
        return dist;
    return dist * std::tan(now_half) / std::tan(base_half);
}

void ComponentZombieLOD::ApplyLevel(bool low)
{
    if(applied_ && low == is_low_)
        return;    //SetDrawMeshIndex only when it changes(変わった時だけSetDrawMeshIndex)

    auto model = GetOwner()->GetComponent<ComponentModel>();
    if(!model)
        return;
    model->SetDrawMeshIndex(low ? low_frames_ : high_frames_);
    is_low_  = low;
    applied_ = true;
}

void ComponentZombieLOD::Update()
{
    __super::Update();

    if(!searched_) {
        if(!FindMeshFrames())
            return;    //model still loading(モデル読み込み中)
        searched_ = true;
    }
    if(!has_lod_)
        return;    //no LOD1 mesh: draw everything like before(LOD1メッシュ無し: 今まで通り全部描く)

    distance_ = GetEffectiveDistance();

    bool low = is_low_;
    switch(force_) {
    case Force::High:
        low = false;
        break;
    case Force::Low:
        low = true;
        break;
    case Force::Auto:
        //2 lines (hysteresis): go low past DISTANCE, back to high only inside DISTANCE x MARGIN(2本の線(ヒステリシス): DISTANCEを超えたら低ポリ、DISTANCE×MARGINより内側でだけ高ポリに戻る)
        if(!is_low_ && distance_ > Config::ZOMBIE_LOD_DISTANCE)
            low = true;
        else if(is_low_ && distance_ < Config::ZOMBIE_LOD_DISTANCE * Config::ZOMBIE_LOD_MARGIN)
            low = false;
        break;
    }
    ApplyLevel(low);
}

int ComponentZombieLOD::GetDrawnTriangles() const
{
    if(!has_lod_)
        return high_tris_ + low_tris_;    //no LOD: everything is drawn(LOD無し: 全部描く)
    return is_low_ ? low_tris_ : high_tris_;
}

void ComponentZombieLOD::GUI()
{
    __super::GUI();

    ImGui::Begin(GetOwner()->GetName().data());
    {
        ImGui::Separator();
        if(ImGui::TreeNode(u8"Zombie LOD")) {
            bool enable = GetStatus(StatusBit::Enable);
            if(ImGui::Checkbox(u8"有効", &enable))
                SetStatus(StatusBit::Enable, enable);

            if(!searched_)
                ImGui::Text("model loading (読み込み中)");
            else if(!has_lod_)
                ImGui::Text("no LOD1 mesh in the model: %d tris, all drawn (LOD1メッシュ無し)", high_tris_ + low_tris_);
            else {
                ImGui::Text("high: %d tris   low: %d tris", high_tris_, low_tris_);
                ImGui::Text("distance %.0f -> %s", distance_, is_low_ ? "LOW" : "HIGH");
                int force = static_cast<int>(force_);
                ImGui::RadioButton("auto", &force, 0);
                ImGui::SameLine();
                ImGui::RadioButton("high", &force, 1);
                ImGui::SameLine();
                ImGui::RadioButton("low", &force, 2);
                force_ = static_cast<Force>(force);
            }
            if(ImGui::Button(u8"削除"))
                GetOwner()->RemoveComponent(shared_from_this());
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

CEREAL_REGISTER_TYPE(ComponentZombieLOD)
CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentZombieLOD)
