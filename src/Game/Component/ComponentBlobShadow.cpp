#include <Game/Component/ComponentBlobShadow.h>
#include <Game/Component/ComponentStalkerJump.h>

namespace {
constexpr int   TEXTURE_SIZE  = 64;      //pixels, small is fine: it's a blurry circle(ピクセル。ぼやけた円なので小さくて十分)
constexpr float GROUND_OFFSET = 0.3f;    //lift above the ground so it doesn't flicker into it(地面より少し上げる。地面とチラつかないように)
constexpr float FADE_SPEED    = 6.0f;    //how fast it fades out/in for a jump, per second(ジャンプで消える/戻る速さ・毎秒)
}    // namespace

void ComponentBlobShadow::Init()
{
    __super::Init();

    SetName<Component>("BlobShadow");
}

int ComponentBlobShadow::GetCircleTexture()
{
    static int handle = -1;

    //GetGraphSize fails if the handle was deleted (e.g. all graphics cleared), then make it again(ハンドルが消されていたらGetGraphSizeが失敗する。その時は作り直す)
    int w, h;
    if(handle != -1 && DxLib::GetGraphSize(handle, &w, &h) == 0)
        return handle;

    //black circle: solid in the middle, fading to clear at the edge(黒い円: 中心は濃く、縁で透明に消える)
    const int   soft = DxLib::MakeARGB8ColorSoftImage(TEXTURE_SIZE, TEXTURE_SIZE);
    const float half = TEXTURE_SIZE * 0.5f;
    for(int y = 0; y < TEXTURE_SIZE; ++y) {
        for(int x = 0; x < TEXTURE_SIZE; ++x) {
            const float dx = (x + 0.5f - half) / half;
            const float dy = (y + 0.5f - half) / half;
            const float d  = std::sqrt(dx * dx + dy * dy);                 //0 = center, 1 = edge(0=中心、1=縁)
            float       t  = std::clamp((d - 0.3f) / 0.7f, 0.0f, 1.0f);    //soft from 30% of the radius outward(半径の30%から外がやわらかい)
            t              = t * t * (3.0f - 2.0f * t);                    //smoothstep
            DxLib::DrawPixelSoftImage(soft, x, y, 0, 0, 0, static_cast<int>((1.0f - t) * 255.0f));
        }
    }
    handle = DxLib::CreateGraphFromSoftImage(soft);
    DxLib::DeleteSoftImage(soft);
    return handle;
}

void ComponentBlobShadow::LateDraw()
{
    __super::LateDraw();

    //Stalker in the middle of a jump = no shadow on the ground under it (we don't know where the ground is)(ジャンプ中のストーカー=足元に影なし(地面の位置がわからないため))
    bool in_air = false;
    if(auto jump = GetOwner()->GetComponent<ComponentStalkerJump>())
        in_air = jump->IsInAir();
    const float target = in_air ? 0.0f : 1.0f;
    const float step   = FADE_SPEED * GetDeltaTime();
    fade_              = (fade_ < target) ? std::min(fade_ + step, target) : std::max(fade_ - step, target);
    if(fade_ <= 0.0f)
        return;

    const int texture = GetCircleTexture();
    if(texture == -1)
        return;

    //a flat square on the ground at the owner's feet(持ち主の足元の地面に平らな四角)
    const float3 feet = GetOwner()->GetWorldMatrix().translate();
    float        p[3];
    store(feet, p);
    const float y = p[1] + GROUND_OFFSET;
    const float r = radius_;

    DxLib::VERTEX3D v[6]{};
    const float     corners[4][4] = {
        {p[0] - r, p[2] - r, 0.0f, 0.0f},
        {p[0] + r, p[2] - r, 1.0f, 0.0f},
        {p[0] - r, p[2] + r, 0.0f, 1.0f},
        {p[0] + r, p[2] + r, 1.0f, 1.0f},
    };
    const int order[6] = {0, 2, 1, 1, 2, 3};    //2 triangles(三角形2枚)
    for(int i = 0; i < 6; ++i) {
        const auto& c = corners[order[i]];
        v[i].pos      = DxLib::VGet(c[0], y, c[1]);
        v[i].norm     = DxLib::VGet(0.0f, 1.0f, 0.0f);
        v[i].dif      = DxLib::GetColorU8(255, 255, 255, 255);
        v[i].spc      = DxLib::GetColorU8(0, 0, 0, 0);
        v[i].u        = c[2];
        v[i].v        = c[3];
    }

    //see-through, hidden behind walls, but doesn't hide things behind it(半透明。壁の後ろでは隠れるが、自分の後ろの物は隠さない)
    DxLib::SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(opacity_ * fade_ * 255.0f));
    DxLib::SetWriteZBuffer3D(FALSE);
    DxLib::DrawPolygon3D(v, 2, texture, TRUE);
    DxLib::SetWriteZBuffer3D(TRUE);    //WinMain.cpp turns it on at start, put it back(WinMain.cppが最初にオンにしている。戻す)
    DxLib::SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

ComponentBlobShadowPtr ComponentBlobShadow::SetRadius(float radius)
{
    radius_ = radius;
    return std::dynamic_pointer_cast<ComponentBlobShadow>(shared_from_this());
}

ComponentBlobShadowPtr ComponentBlobShadow::SetOpacity(float opacity)
{
    opacity_ = opacity;
    return std::dynamic_pointer_cast<ComponentBlobShadow>(shared_from_this());
}

void ComponentBlobShadow::GUI()
{
    __super::GUI();

    ImGui::Begin(GetOwner()->GetName().data());
    {
        ImGui::Separator();
        if(ImGui::TreeNode(u8"Blob Shadow")) {
            bool enable = GetStatus(StatusBit::Enable);
            if(ImGui::Checkbox(u8"有効", &enable))
                SetStatus(StatusBit::Enable, enable);

            ImGui::DragFloat("radius(半径)", &radius_, 0.1f, 0.5f, 50.0f);
            ImGui::SliderFloat("opacity(濃さ)", &opacity_, 0.0f, 1.0f);
            if(ImGui::Button(u8"削除"))
                GetOwner()->RemoveComponent(shared_from_this());
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

CEREAL_REGISTER_TYPE(ComponentBlobShadow)
CEREAL_REGISTER_POLYMORPHIC_RELATION(Component, ComponentBlobShadow)
