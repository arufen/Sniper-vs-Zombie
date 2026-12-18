#pragma once
#include <System/Scene.h>
#include <System/Component/Component.h>

USING_PTR(ComponentStaticCollision);

//builds the map collision ONCE, for models that never move (city, gate, tower...)(動かないモデル(街・門・塔など)の当たり判定を1回だけ作る)
//why: AttachToModel() with the default update=true rebuilds the whole collision data EVERY frame(理由: AttachToModel()はデフォルトのupdate=trueだと毎フレーム当たりデータを全部作り直す)
//so we call AttachToModel(false) and this component rebuilds it one time, on the first Update(だからAttachToModel(false)にして、このコンポーネントが最初のUpdateで1回だけ作り直す)
//the first Update is AFTER the scene moved the object (MainStage sets the gate/tower position after Create)(最初のUpdateはシーンが位置を決めた後。MainStageはCreateの後に門/塔の位置を設定する)
//use: AddComponent<ComponentCollisionModel>()->AttachToModel(false); AddComponent<ComponentStaticCollision>();(使い方)
class ComponentStaticCollision : public Component
{
public:
    BP_COMPONENT_DECL(ComponentStaticCollision, u8"動かない当たり判定(1回だけ作る)");

    void Init() override;

    void Update() override;

    void GUI() override;

    //dev test: true = rebuild every frame like the old default, to compare the speed (PerfProbe F11)(開発テスト: true=昔のデフォルトのように毎フレーム作り直す。速さ比較用(PerfProbeのF11))
    static void SetRefreshEveryFrame(bool on) { refresh_every_frame_ = on; }
    static bool IsRefreshEveryFrame() { return refresh_every_frame_; }

    //ms spent on rebuilds since the last call, all objects together. PerfProbe calls it once per frame(前回の呼び出しから作り直しに使ったms。全オブジェクトの合計。PerfProbeが毎フレーム1回呼ぶ)
    static float TakeRebuildMs();

private:
    //put the model at its real place, then rebuild the collision there. false = the model isn't loaded yet(モデルを本当の位置に置いて、そこで当たりを作り直す。false=モデルがまだ読み込まれていない)
    bool Rebuild();

    bool built_ = false;    //true after the first rebuild(最初の作り直しの後true)

    static inline bool  refresh_every_frame_ = false;
    static inline float rebuild_ms_          = 0.0f;

    //--------------------------------------------------------------------
    //! @name Cereal処理
    //--------------------------------------------------------------------
    //@{

    CEREAL_SAVELOAD(arc, ver) { arc(cereal::make_nvp("Component", cereal::base_class<Component>(this))); }

    //@}
};

CEREAL_CLASS_VERSION(ComponentStaticCollision, 1);
