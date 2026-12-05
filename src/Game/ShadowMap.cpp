//---------------------------------------------------------------------------
//!	@file	ShadowMap.cpp
//! @brief	moon shadows from the buildings, drawn ONCE and reused every frame(建物の月の影。1回だけ描いて毎フレーム使い回す)
//---------------------------------------------------------------------------

#include "ShadowMap.h"
#include "ObjectNames.h"
#include "StageConfig.h"

namespace SniperVsZombie {

namespace {
constexpr int SLOT_INFO = 13;    //cbuffer b13 in ps_model.fx. b12 = ShaderCamera(ps_model.fxのb13。b12はShaderCamera)
constexpr int SLOT_TEXTURE =
    12;    //texture t12 in ps_model.fx. t8-t10 belong to DxLib's own shadow maps, so stay away(ps_model.fxのt12。t8〜t10はDxLib自身の影用なので避ける)
}    // namespace

//! @brief 初期化
//! @return 初期化終了
bool ShadowMap::Init()
{
    Super::Init();

    SetName(Names::SHADOW_MAP);

    const u32 size = Config::SHADOW_MAP_SIZE;
    depth_ = std::make_shared<Texture>(size, size, DXGI_FORMAT_D32_FLOAT);    //depth buffer we can also read in a shader(シェーダーで読める深度バッファ)
    color_ = std::make_shared<Texture>(size, size, DXGI_FORMAT_R8_UNORM);     //smallest color format, nothing reads it(一番小さいカラー形式。誰も読まない)

    vs_ = std::make_shared<ShaderVs>("data/Shader/vs_model", Model::VS_VARIANT_COUNT);
    ps_ = std::make_shared<ShaderPs>("data/Shader/ps_shadow_depth");

    cb_info_ = CreateShaderConstantBuffer(sizeof(ShaderInfo));

    //the moon looks at the play area from far away. ortho = parallel rays, like real moonlight(月が遠くからプレイエリアを見る。平行投影=本物の月光のような平行な光)
    const float3 dir    = normalize(Config::SHADOW_LIGHT_DIR);
    const float3 center = Config::SHADOW_CENTER;
    const float3 eye    = center - dir * Config::SHADOW_LIGHT_DISTANCE;
    const float  half   = Config::SHADOW_HALF_SIZE;

    light_view_      = matrix::lookAtLH(eye, center);
    light_proj_      = matrix::orthographicOffCenterLH(-half, half, -half, half, 1.0f, Config::SHADOW_LIGHT_DISTANCE * 2.0f);
    light_view_proj_ = mul(light_view_, light_proj_);    //row vectors: world * view * proj(行ベクトル: ワールド×ビュー×投影)

    //Shadow timing: the cameras are set, no model is drawn yet(Shadowタイミング: カメラは設定済み、モデルはまだ描かれていない)
    SetProc("ShadowMap", [this]() { OnShadowTiming(); }, ProcTiming::Shadow, ProcPriority::NORMAL);

    return true;
}

void ShadowMap::OnShadowTiming()
{
    if(need_redraw_ && DrawShadowMap()) {
        need_redraw_ = false;
        ready_       = true;
    }

    //every frame, in case something else used the slots(他の処理がスロットを使った時のため、毎フレーム)
    BindToShader();
}

bool ShadowMap::DrawShadowMap()
{
    auto casters = FindCasters();
    if(casters.empty())
        return false;

    //models load in the background. wait until ALL are ready, or the shadow has holes(モデルは裏で読み込まれる。全部終わるまで待つ。でないと影に穴が開く)
    for(auto& model : casters) {
        if(!model->GetModelClass() || !model->GetModelClass()->isActive())
            return false;
    }

    //remember what was set, to put it back after(後で戻すために今の設定を覚える)
    const TargetDesc    old_target = GetRenderTarget();
    const DxLib::MATRIX old_view   = DxLib::GetCameraViewMatrix();
    const DxLib::MATRIX old_proj   = DxLib::GetCameraProjectionMatrix();

    //the texture can't be read and written at the same time(テクスチャは読みながら書けない)
    ID3D11ShaderResourceView* no_srv = nullptr;
    GetD3DDeviceContext()->PSSetShaderResources(SLOT_TEXTURE, 1, &no_srv);

    SetRenderTarget(color_.get(), depth_.get());
    ClearColor(color_.get(), float4(0.0f, 0.0f, 0.0f, 0.0f));
    ClearDepth(depth_.get(), 1.0f);    //1 = farthest = nothing blocks the moon(1=一番遠い=月をさえぎる物なし)

    //look from the moon(月から見る)
    DxLib::SetCameraViewMatrix(cast(light_view_));
    DxLib::SetupCamera_ProjectionMatrix(cast(light_proj_));

    for(auto& model : casters) {
        Model* m = model->GetModelClass();
        m->setWorldMatrix(model->GetWorldMatrix());    //Draw() may not have run yet on the first frame(最初のフレームではDraw()がまだ動いていないかも)
        m->render(vs_.get(), ps_.get());
    }

    //put everything back(全部元に戻す)
    SetRenderTarget(old_target);
    DxLib::SetCameraViewMatrix(old_view);
    DxLib::SetupCamera_ProjectionMatrix(old_proj);

    return true;
}

void ShadowMap::BindToShader()
{
    auto* info = reinterpret_cast<ShaderInfo*>(GetBufferShaderConstantBuffer(cb_info_));
    {
        const DxLib::MATRIX m = cast(light_view_proj_);
        memcpy(info->light_view_proj_, &m, sizeof(info->light_view_proj_));
        info->enabled_  = (ready_ && Config::SHADOW_ENABLED) ? 1.0f : 0.0f;
        info->map_size_ = static_cast<float>(Config::SHADOW_MAP_SIZE);
        info->pad_[0]   = 0.0f;
        info->pad_[1]   = 0.0f;
    }
    UpdateShaderConstantBuffer(cb_info_);
    SetShaderConstantBuffer(cb_info_, DX_SHADERTYPE_PIXEL, SLOT_INFO);

    if(ready_)
        SetTexture(SLOT_TEXTURE, depth_.get());
}

std::vector<ComponentModelPtr> ShadowMap::FindCasters() const
{
    std::vector<ComponentModelPtr> casters;

    for(const char* name : {Names::CITY, Names::GATE, Names::GATE_CUTSCENE, Names::WOOD_TOWER}) {
        auto obj = Scene::GetObjectPtr<Object>(name);
        if(!obj)
            continue;
        for(auto& model : obj->GetComponents<ComponentModel>()) {
            if(!model->GetStatus(
                   Component::StatusBit::NoDraw))    //hidden models (like the cracked gate) cast nothing(隠れたモデル(ひび割れゲートなど)は影なし)
                casters.push_back(model);
        }
    }
    return casters;
}

void ShadowMap::Exit()
{
    //never leave a deleted buffer or texture on a slot. the next scene would read garbage(消したバッファやテクスチャをスロットに残さない。次のシーンがゴミを読む)
    SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, SLOT_INFO);
    ID3D11ShaderResourceView* no_srv = nullptr;
    GetD3DDeviceContext()->PSSetShaderResources(SLOT_TEXTURE, 1, &no_srv);

    if(cb_info_ != -1) {
        DeleteShaderConstantBuffer(cb_info_);
        cb_info_ = -1;
    }
    depth_.reset();
    color_.reset();

    Super::Exit();
}
}    // namespace SniperVsZombie
