//----------------------------------------------------------------------------
//!	@file	ps_model.fx
//!	@brief	MV1モデルピクセルシェーダー - moonlit low-poly toon night(月夜のローポリ・トゥーン)
//!	@note	EVERY MV1 model uses this file: city, grass, sky, zombies, gun(全MV1モデルがこのファイルを使う)
//!	@note	hot reload: save while the game runs and it recompiles(ゲーム実行中に保存すると再コンパイルされる)
//!	@note	guide: AI Context/AdviceFromAI/Shader/(解説はこちら)
//----------------------------------------------------------------------------
#include "dxlib_ps.h"

// this model has a normal map texture only if SHADER_VARIANT says so
// (same rule as dxlib_vs_model.h, so vertex shader and pixel shader agree)
#define DX_MV1_VERTEX_TYPE_NMAP_1FRAME (4)
#if (SHADER_VARIANT >= DX_MV1_VERTEX_TYPE_NMAP_1FRAME)
#define USE_NORMALMAP
#endif

//============================================================================
// TUNING - change these while the game runs(調整値 - ゲーム実行中に変更できる)
//============================================================================
// DEBUG: 0 = normal game look, 1 = show normals as color, 2 = show moon bands only, 3 = show which normals got flipped, 4 = show shadows only(0=通常、1=法線を色で表示、2=月の段階だけ、3=反転された法線を表示、4=影だけ表示)
// in mode 4: white = moonlight reaches here, black = a building blocks it, blue = outside the shadow area(モード4: 白=月光が届く、黒=建物がさえぎる、青=影の範囲外)
// in mode 1: roofs/ground should be GREEN (normal points up)(モード1: 屋根と地面は緑になるはず。法線が上向き)
// in mode 3: RED = this pixel's normal was pointing the wrong way and got fixed(モード3: 赤=法線が逆向きだったので直した)
static const int DEBUG_VIEW = 0;

// STEP 0: fix normals that point INTO the model. see guide 07(モデルの内側を向いた法線を直す。解説07)
static const bool FIX_NORMALS = true;  //false = use the model normals as they are, to compare(false=比較用にモデルの法線をそのまま使う)

// STEP 2: moon(月)
static const float3 MOON_DIR      = normalize(float3(-0.15, -0.6, 0.75));  //from behind-left of the tower view. keep y about -0.6: steeper puts the ground in the top toon band = white. direction the moonlight TRAVELS. y must be NEGATIVE = light comes down(月光が進む向き。yは必ず負=光が上から来る)
static const float3 MOON_COLOR    = float3(0.85, 0.90, 1.0);            //almost white, a little cold(ほぼ白、少し冷たい)
static const float  MOON_STRENGTH = 1.0;                                //(月の強さ)

// STEP 2: hemisphere ambient(半球アンビエント)
static const float3 SKY_AMBIENT    = float3(0.18, 0.20, 0.27);  //light on surfaces facing UP(上向きの面の光)
static const float3 GROUND_AMBIENT = float3(0.06, 0.06, 0.08);  //light on surfaces facing DOWN(下向きの面の光)

// STEP 3: toon bands(トゥーンの段階)
static const float BANDS = 3.0;  //how many light steps. 2 = hard, 5 = softer(光の段階数)
static const float BAND_SOFTNESS = 0.15;  //0 = hard cut between steps, 0.3 = soft blend. too big = the ground gets brighter(0=段の境目くっきり、0.3=やわらかく混ざる。大きすぎると地面が明るくなる)

// STEP 7: fill light - weak cold light from the OTHER side of the moon, so dark walls get a gradient, not flat black(補助光 - 月の反対側からの弱い冷たい光。暗い壁が真っ黒でなくグラデーションになる)
static const float3 FILL_COLOR    = float3(0.12, 0.14, 0.22);  //bluish, like light bouncing off the night sky(夜空から跳ね返ったような青っぽい光)
static const float  FILL_STRENGTH = 1.0;                       //0 = off(0=オフ)
static const float  FILL_HEIGHT   = 0.3;                       //0 = comes from the side, 1 = from above(0=横から、1=上から)

// STEP 8: fake SSS - light "bleeds" a little past the moon's edge into the dark side, then fades(疑似SSS - 月光が明暗の境目を少し越えて暗い側ににじみ、消えていく)
static const float3 SSS_COLOR    = float3(0.35, 0.40, 0.60);   //color of the bleed. warmer = (0.6, 0.35, 0.3)(にじむ光の色。暖かくするなら(0.6, 0.35, 0.3))
static const float  SSS_STRENGTH = 0.6;                        //0 = off(0=オフ)
static const float  SSS_WIDTH    = 0.45;                       //how far into the dark side it reaches. 1 = very far(暗い側にどこまで届くか。1=とても遠く)

// STEP 4: rim light(リムライト)
static const float3 RIM_COLOR    = float3(0.55, 0.70, 1.0);  //(リムの色)
static const float  RIM_STRENGTH = 0.3;                      //(リムの強さ)
static const float  RIM_START    = 0.65;                     //rim begins at this edge-ness, higher = thinner(この値から縁が光る。高いほど細い)
static const float  RIM_END      = 0.90;                     //rim is full at this edge-ness(この値で最大)

// STEP 5: fog(フォグ)
static const float3 FOG_COLOR   = float3(0.04, 0.06, 0.12);  //dark navy night(濃紺の夜)
static const float  FOG_START   = 300.0;                     //no fog closer than this(これより近いとフォグなし)
static const float  FOG_DENSITY = 0.0008;                    //bigger = thicker(大きいほど濃い)

// STEP 6: building shadows, from src/Game/ShadowMap.cpp(建物の影。ShadowMap.cppから)
// stripes or dots of shadow on lit walls ("shadow acne") = make BIAS or NORMAL_OFFSET bigger(明るい壁に影のしま模様や点々=BIASかNORMAL_OFFSETを大きく)
// shadows float away from the building's foot ("peter panning") = make them smaller(影が建物の足元から離れる=小さく)
static const float SHADOW_BIAS          = 0.0005;  //depth units. about 1.5 world units with the current ShadowMap settings(深度の単位。今の設定でワールド約1.5)
static const float SHADOW_NORMAL_OFFSET = 1.0;     //world units: test a point pushed a little out of the surface(ワールド単位: 面から少し外に押した点で調べる)
static const bool  SHADOW_SOFT          = true;    //true = 4 samples, smooth edge. false = 1 sample, blocky edge, a bit cheaper(true=4回読む、なめらか。false=1回、ガタガタ、少し軽い)
static const float SHADOW_STRENGTH      = 0.6;     //1 = shadow blocks ALL moonlight (very dark), 0 = no shadow at all(1=影が月光を全部さえぎる(とても暗い)、0=影なし)

//============================================================================
// camera info from ComponentCamera, slot b10. FALLBACK ONLY(ComponentCameraのカメラ情報、b10。予備のみ)
// the FPS player camera never fills this, so it can hold an OLD camera. see guide 06(FPSプレイヤーカメラはこれを更新しないので、古いカメラが残ることがある)
//============================================================================
cbuffer CameraInfo : register(b10)
{
    float4x4 camera_view_;          //view matrix, unused here(ビュー行列。ここでは未使用)
    float4x4 camera_proj_;          //projection matrix, unused here(投影行列。ここでは未使用)
    float3   camera_eye_position_;  //camera position in the world(ワールドでのカメラ位置)
};

//============================================================================
// the camera that is REALLY drawing, from src/Game/ShaderCamera.cpp, slot b12, every frame(本当に描画しているカメラ。ShaderCamera.cppから毎フレームb12に届く)
// the layout must match ShaderCamera::ShaderInfo in C++(C++側のShaderInfoと並びを一致させる)
//============================================================================
cbuffer ShaderCameraInfo : register(b12)
{
    float3 real_eye_position_;  //camera position in the world(ワールドでのカメラ位置)
    float  real_eye_enabled_;   //1 = a ShaderCamera object exists. an empty slot reads as 0(1=ShaderCameraがある。空のスロットは0として読まれる)
};

//============================================================================
// shadow map from src/Game/ShadowMap.cpp, slot b13 + t12(ShadowMap.cppのシャドウマップ。b13とt12)
// the layout must match ShadowMap::ShaderInfo in C++(C++側のShaderInfoと並びを一致させる)
//============================================================================
cbuffer ShadowMapInfo : register(b13)
{
    float4x4 shadow_view_proj_;  //world -> shadow map(ワールド→シャドウマップ)
    float    shadow_enabled_;    //1 = ready. no ShadowMap object = empty slot = 0 = no shadows(1=準備完了。ShadowMapがない=空=0=影なし)
    float    shadow_map_size_;   //texture size in pixels(テクスチャのピクセルサイズ)
};
Texture2D<float> ShadowDepth : register(t12);  //distance from the moon, 0 = near, 1 = far(月からの距離。0=近い、1=遠い)

//----------------------------------------------------------------------------
// 1 = moonlight reaches this point, 0 = something closer to the moon blocks it(1=月光が届く、0=月により近い物がさえぎる)
// -1 = outside the shadow map, treat as lit (only used by DEBUG_VIEW 4)(-1=シャドウマップの外。明るい扱い。DEBUG_VIEW 4用)
//----------------------------------------------------------------------------
float GetShadow(float3 world_position, float3 face_N)
{
    // where is this point on the shadow map? (このピクセルはシャドウマップのどこ?)
    float3 p  = world_position + face_N * SHADOW_NORMAL_OFFSET;
    float4 lp = mul(float4(p, 1.0), shadow_view_proj_);      //row vector * matrix: the engine compiles with ROW_MAJOR. ortho: w is always 1(行ベクトル×行列: エンジンはROW_MAJORでコンパイル。平行投影なのでwは常に1)
    float2 uv = lp.xy * float2(0.5, -0.5) + 0.5;             //-1..1 -> 0..1, and texture y goes down(テクスチャのyは下向き)
    float  depth = lp.z - SHADOW_BIAS;                       //my distance from the moon(自分と月の距離)

    // ONE return at the end: early returns inside an if give warning X4000(returnは最後に1つだけ: if内で早めにreturnすると警告X4000が出る)
    float result = -1.0;

    if (all(uv >= 0.0) && all(uv <= 1.0) && depth <= 1.0)
    {
        // Load = read one exact pixel, no sampler needed(Load=ピクセルを1つそのまま読む。サンプラー不要)
        float  size  = shadow_map_size_;
        float2 texel = uv * size - 0.5;
        int2   base  = int2(floor(texel));
        int    last  = int(size) - 1;

        float s00 = (depth <= ShadowDepth.Load(int3(clamp(base + int2(0, 0), 0, last), 0))) ? 1.0 : 0.0;
        if (SHADOW_SOFT)
        {
            // 4 neighbours, blended by how close we are to each = smooth edge(近い4ピクセルを距離で混ぜる=なめらかな縁)
            float2 f   = texel - float2(base);
            float  s10 = (depth <= ShadowDepth.Load(int3(clamp(base + int2(1, 0), 0, last), 0))) ? 1.0 : 0.0;
            float  s01 = (depth <= ShadowDepth.Load(int3(clamp(base + int2(0, 1), 0, last), 0))) ? 1.0 : 0.0;
            float  s11 = (depth <= ShadowDepth.Load(int3(clamp(base + int2(1, 1), 0, last), 0))) ? 1.0 : 0.0;
            result = lerp(lerp(s00, s10, f.x), lerp(s01, s11, f.x), f.y);
        }
        else
        {
            result = s00;
        }
    }
    return result;
}

// 頂点シェーダーの出力
struct VS_OUTPUT_MODEL
{
	float4	position_       : SV_Position;      //!< 座標       (スクリーン空間)
    float4  curr_position_  : CURR_POSITION;    //!< 現在の座標 (スクリーン空間)
	float3	world_position_ : WORLD_POSITION;   //!< ワールド座標
	float3	normal_         : NORMAL0;          //!< 法線
	float4	diffuse_        : COLOR0;           //!< Diffuseカラー
	float2	uv0_            : TEXCOORD0;        //!< テクスチャ座標
    float4  prev_position_  : PREV_POSITION;    //!< 1フレーム前の座標 (スクリーン空間) ※末尾に追加されているため注意
};

typedef	VS_OUTPUT_MODEL	PS_INPUT_MODEL;

//----------------------------------------------------------------------------
// メイン関数 - runs once for EVERY pixel of every model(全モデルの全ピクセルで1回ずつ実行)
//----------------------------------------------------------------------------
PS_OUTPUT main(PS_INPUT_MODEL input)
{
    PS_OUTPUT output;

    float2 uv = input.uv0_;
    float3 N  = normalize(input.normal_);  //which way this pixel's surface faces, from the model file(このピクセルの面の向き。モデルファイルの値)

    // camera position: from ShaderCamera (b12) when it exists, otherwise the old b10(カメラ位置: ShaderCamera(b12)があればそれ、なければ古いb10)
    float3 eye = (real_eye_enabled_ > 0.5) ? real_eye_position_ : camera_eye_position_;

    //------------------------------------------------------------
    // STEP 0: normal fix - the REAL direction of this triangle, measured on screen(法線の修正 - 画面上で測った、この三角形の本当の向き)
    // must run BEFORE discard: ddx/ddy read the neighbour pixels(discardより前に実行: ddx/ddyは隣のピクセルを読む)
    //------------------------------------------------------------
    float3 dp_dx  = ddx(input.world_position_);           //world position change to the pixel on the RIGHT(右隣のピクセルとのワールド座標の差)
    float3 dp_dy  = ddy(input.world_position_);           //world position change to the pixel BELOW(下隣のピクセルとのワールド座標の差)
    float3 face_N = normalize(cross(dp_dy, dp_dx));       //2 arrows lying ON the triangle -> cross = arrow sticking OUT of it(三角形の上の2本の矢印 → 外積=面から突き出る矢印)
    face_N       *= (dot(face_N, eye - input.world_position_) < 0.0) ? -1.0 : 1.0;  //we can see this side, so it must face the camera(この面が見えている=カメラを向いているはず)

    bool flipped = FIX_NORMALS && dot(N, face_N) < 0.0;  //model normal points the other way = wrong(モデルの法線が逆向き=間違い)
    if (flipped)
        N = -N;                                           //flip only the wrong ones: smooth shading stays(間違いだけ反転。なめらかな陰影は残る)

	// apply normal map (only if this model actually has one)
#if defined(USE_NORMALMAP)
    N = Normalmap(N, input.world_position_, uv);
#endif

	// sample texture color
    float4 textureColor = DiffuseTexture.Sample(DiffuseSampler, uv);

    // combine texture with material/vertex diffuse color
    // (this way, materials with NO texture, like flat-color wood, still show their color instead of turning black/invisible)
    float4 baseColor = textureColor * input.diffuse_;

	// alpha test (discard fully transparent pixels)
    if (baseColor.a < 0.5)
        discard;

    //------------------------------------------------------------
    // STEP 1: light direction - dot() needs the way TO the light(ライトの向き - dotには「ライトへ向かう向き」が必要)
    //------------------------------------------------------------
    float3 L     = -MOON_DIR;                  //flip: from surface toward the moon(反転: 面から月へ)
    float  nl    = dot(N, L);                  //-1..1, below 0 = the dark side(-1〜1。0より下=暗い側)
    float  ndotl = saturate(nl);               //1 = faces the moon, 0 = faces away(1=月を向く、0=背を向ける)

    //------------------------------------------------------------
    // STEP 3: toon bands - cut the smooth 0..1 into steps, with a short soft blend at each step(トゥーン - なめらかな0〜1を段階に切る。段の境目だけ短くやわらかく混ぜる)
    //------------------------------------------------------------
    float steps = ndotl * BANDS;
    float band  = saturate((floor(steps) + smoothstep(1.0 - BAND_SOFTNESS, 1.0, frac(steps))) / (BANDS - 1.0));

    //------------------------------------------------------------
    // STEP 6: building shadow - only the moonlight is blocked, the ambient stays(建物の影 - さえぎるのは月光だけ。アンビエントは残る)
    // skipped when the surface faces away from the moon: saves 4 texture reads(月に背を向けた面では省略: テクスチャ読み4回の節約)
    //------------------------------------------------------------
    float shadow_raw = -1.0;
    if (shadow_enabled_ > 0.5 && nl > 0.0)
        shadow_raw = GetShadow(input.world_position_, face_N);
    float shadow = (shadow_raw < 0.0) ? 1.0 : shadow_raw;  //outside the map = lit(マップの外=明るい)
    shadow       = lerp(1.0, shadow, SHADOW_STRENGTH);     //keep some moonlight in the shadow, so you can still see zombies there(影にも少し月光を残す。影の中のゾンビも見えるように)

    //------------------------------------------------------------
    // STEP 2: moonlight + hemisphere ambient(月光 + 半球アンビエント)
    //------------------------------------------------------------
    float3 moon    = MOON_COLOR * MOON_STRENGTH * band * shadow;
    float  up      = N.y * 0.5 + 0.5;                                 //-1..1 -> 0..1, 1 = faces straight up(1=真上を向く)
    float3 ambient = lerp(GROUND_AMBIENT, SKY_AMBIENT, up);

    //------------------------------------------------------------
    // STEP 7: fill light - smooth (not banded) light from the opposite side. strongest where the moon is weakest(補助光 - 反対側からのなめらかな光(段なし)。月が弱い所ほど強い)
    //------------------------------------------------------------
    float3 L_fill = normalize(float3(-L.x, FILL_HEIGHT, -L.z));
    float3 fill   = FILL_COLOR * FILL_STRENGTH * saturate(dot(N, L_fill)) * (1.0 - band * 0.7);

    //------------------------------------------------------------
    // STEP 8: fake SSS - just past the edge of the moonlight (nl a bit below 0) glows, fading deeper into the dark(疑似SSS - 月光の境目のすぐ先(nlが0より少し下)が光り、暗い側の奥へ消えていく)
    // also blocked by building shadows, so it doesn't glow inside a shadow(建物の影でもさえぎられるので、影の中では光らない)
    //------------------------------------------------------------
    float  sss       = smoothstep(-SSS_WIDTH, 0.0, nl) * (1.0 - band);
    float3 sss_light = SSS_COLOR * SSS_STRENGTH * sss * shadow;

    float3 color = baseColor.rgb * (ambient + moon + fill + sss_light);

    //------------------------------------------------------------
    // STEP 4: rim light - glow where the surface turns away from the camera(リム - カメラから見て面が横を向く所が光る)
    //------------------------------------------------------------
    float3 V     = normalize(eye - input.world_position_);                   //from pixel toward the camera(ピクセルからカメラへ)
    float  edge  = 1.0 - saturate(dot(N, V));                                //0 = faces camera, 1 = side-on(0=正面、1=真横)
    float  rim   = smoothstep(RIM_START, RIM_END, edge);
    rim         *= 0.4 + 0.6 * band * shadow;                                //weaker in shadow, so dark walls do not glow(影では弱く。暗い壁が光らないように)
    color       += RIM_COLOR * RIM_STRENGTH * rim;

    //------------------------------------------------------------
    // STEP 5: distance fog - far pixels fade into the night color(距離フォグ - 遠いピクセルは夜の色に溶ける)
    //------------------------------------------------------------
    float dist = distance(input.world_position_, eye);
    float fog  = 1.0 - exp(-max(dist - FOG_START, 0.0) * FOG_DENSITY);  //0 = clear, 1 = full fog(0=くっきり、1=完全にフォグ)
    color      = lerp(color, FOG_COLOR, fog);

    //------------------------------------------------------------
    // ZOMBIE OUTLINE - only in ps_zombie.fx, which defines ZOMBIE_OUTLINE and includes this file(ゾンビの輪郭 - ps_zombie.fxだけ。ZOMBIE_OUTLINEを定義してこのファイルを読み込む)
    // red glow where the body turns away from the camera = its outline. AFTER the fog, so far zombies stay easy to spot(体がカメラから横を向く所が赤く光る=輪郭。フォグの後なので遠いゾンビも見つけやすい)
    //------------------------------------------------------------
#if defined(ZOMBIE_OUTLINE)
    float  z_edge = 1.0 - saturate(dot(N, V));                                   //0 = faces the camera, 1 = side-on(0=正面、1=真横)
    float  z_line = smoothstep(ZOMBIE_OUTLINE_START, ZOMBIE_OUTLINE_FULL, z_edge);
    color         = lerp(color, ZOMBIE_OUTLINE_COLOR, z_line * ZOMBIE_OUTLINE_OPACITY);
#endif

    output.color0_ = float4(color, baseColor.a);

    //------------------------------------------------------------
    // DEBUG views - replace the final color to SEE a value(デバッグ表示 - 最終色を置き換えて値を「見る」)
    //------------------------------------------------------------
    if (DEBUG_VIEW == 1)
        output.color0_ = float4(N * 0.5 + 0.5, 1.0);  //x->red, y->green, z->blue(x→赤、y→緑、z→青)
    else if (DEBUG_VIEW == 2)
        output.color0_ = float4(band.xxx, 1.0);       //black = shadow band, white = lit band(黒=影、白=光)
    else if (DEBUG_VIEW == 3)
        output.color0_ = flipped ? float4(1.0, 0.1, 0.1, 1.0) : float4(0.2, 0.2, 0.2, 1.0);  //red = fixed, grey = was already correct(赤=修正済み、灰=元から正しい)
    else if (DEBUG_VIEW == 4)
    {
        float s = (shadow_enabled_ > 0.5) ? GetShadow(input.world_position_, face_N) : -1.0;  //here also for band 0, to see the whole map(band 0でも調べて全体を見る)
        output.color0_ = (s < 0.0) ? float4(0.1, 0.2, 0.6, 1.0) : float4(s.xxx, 1.0);
    }

    return output;
}
