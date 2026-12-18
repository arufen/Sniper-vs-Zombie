#pragma once
#include <System/Scene.h>
#include <System/Component/Component.h>

USING_PTR(ComponentZombieLOD);

//LOD = Level Of Detail: far zombies draw a low-poly mesh, near ones the normal mesh(LOD=詳細度: 遠いゾンビは低ポリ、近いゾンビは通常のメッシュを描く)
//both meshes are in ONE .mv1 on the same skeleton, so animation and the bone capsules (headshots!) never change(両メッシュは同じ骨の1つの.mv1にあるので、アニメと骨のカプセル(ヘッドショット!)は変わらない)
//we only change WHICH mesh is drawn, with ComponentModel::SetDrawMeshIndex(描くメッシュだけをComponentModel::SetDrawMeshIndexで変える)
//"distance" counts the scope: zoomed in = the zombie looks closer, so it keeps the high mesh(「距離」はスコープも考える: ズーム中=近く見えるので高ポリのまま)
class ComponentZombieLOD : public Component
{
public:
    BP_COMPONENT_DECL(ComponentZombieLOD, u8"ゾンビのLOD(遠いと低ポリ)");

    void Init() override;

    void Update() override;

    void GUI() override;

    //false = the model has no "LOD1" mesh (or not loaded yet), so nothing changes(false=モデルに"LOD1"メッシュが無い(またはまだ読み込み中)ので何も変えない)
    bool HasLod() const { return has_lod_; }

    //true = drawing the low mesh now(true=今は低ポリを描いている)
    bool IsLow() const { return is_low_; }

    //triangles drawn for this zombie now(このゾンビが今描いている三角形の数)
    int GetDrawnTriangles() const;

private:
    //find the mesh frames once the model is loaded. false = not loaded yet(モデルの読み込み後にメッシュのフレームを探す。false=まだ読み込み中)
    bool FindMeshFrames();

    //camera distance, scaled by the zoom: 2x zoom = counts as half the distance(カメラ距離をズームで調整: 2倍ズーム=半分の距離として数える)
    float GetEffectiveDistance() const;

    void ApplyLevel(bool low);

    enum class Force
    {
        Auto,
        High,
        Low
    };

    bool             searched_ = false;    //true after FindMeshFrames ran on a loaded model(読み込み済みモデルでFindMeshFramesが動いた後true)
    bool             has_lod_  = false;
    bool             is_low_   = false;
    bool             applied_  = false;    //true after the first SetDrawMeshIndex(最初のSetDrawMeshIndexの後true)
    float            distance_ = 0.0f;     //last effective distance, for the GUI(最後の実効距離。GUI用)
    Force            force_    = Force::Auto;
    std::vector<int> high_frames_;    //normal mesh frames(通常メッシュのフレーム)
    std::vector<int> low_frames_;     //"LOD1" mesh frames("LOD1"メッシュのフレーム)
    int              high_tris_ = 0;
    int              low_tris_  = 0;

    //--------------------------------------------------------------------
    //! @name Cereal処理
    //--------------------------------------------------------------------
    //@{

    CEREAL_SAVELOAD(arc, ver) { arc(cereal::make_nvp("Component", cereal::base_class<Component>(this))); }

    //@}
};

CEREAL_CLASS_VERSION(ComponentZombieLOD, 1);
