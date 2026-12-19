#---------------------------------------------------------------------------
# stage2_greybox.py
# builds the mission 2 "Dead Signal" GREYBOX = the whole level made of simple colored boxes,
# to test movement and parkour before the Kenney art goes on top. Design: docs/Mission2_Design.md
# (ミッション2「Dead Signal」のグレーボックスを作る=色付きの箱だけでできたレベル全体。
#  Kenneyのアートを乗せる前に移動とパルクールを試すため。設計: docs/Mission2_Design.md)
#
# units: 1 Blender unit = 1 m (game = x10, same as the city files)(単位: 1 Blender単位=1m。ゲーム=×10、街のファイルと同じ)
# colors: yellow = you can climb/jump here, green = checkpoint, blue = objective, red = landmark
# (色: 黄=登れる/跳べる、緑=チェックポイント、青=目的、赤=ランドマーク)
#
# run it 2 ways(実行方法は2つ):
#   1) in a live Blender (MCP or the Text Editor): exec this file. It only rebuilds the "Stage2" collection
#      (ライブのBlender(MCPかテキストエディタ)でこのファイルを実行。「Stage2」コレクションだけ作り直す)
#   2) from the repo root, no window(リポジトリのルートから、画面なし):
#      "C:\Program Files\Blender Foundation\Blender 5.1\blender.exe" --background --factory-startup
#          --python tools/blender/stage2_greybox.py -- --save
#   --save (or STAGE2_SAVE = True) also saves stage2_greybox.blend and exports stage2_greybox.fbx
#   (--save(またはSTAGE2_SAVE=True)で.blendの保存と.fbxの書き出しもする)
#
# WARNING: after you edit the level by hand in Blender, don't run this again, it rebuilds everything
# (注意: Blenderで手で編集した後はこれを再実行しないこと。全部作り直される)
#---------------------------------------------------------------------------
import bpy
import math
import os
import sys

#---------------------------------------------------------------------------
# SETTINGS(設定)
#---------------------------------------------------------------------------
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT_BLEND = os.path.join(ROOT, "data/Game/Models/Stage2/stage2_greybox.blend")
OUT_FBX = os.path.join(ROOT, "data/Game/Models/Stage2/stage2_greybox.fbx")
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
SAVE = globals().get("STAGE2_SAVE", "--save" in argv)

#player numbers the level is built for (must match the movement code later)(レベルが前提にするプレイヤーの数値。後で移動コードと合わせる)
#  height 1.8, eye 1.7, capsule radius 0.3(身長1.8、目1.7、カプセル半径0.3)
#  step up 0.4 (walk), jump 1.2 (no hands), mantle up to 2.0 (ledge grab)(段差0.4(歩き)、ジャンプ1.2、よじ登り2.0まで)
#  gap jump up to 3.0, door 1.4 wide x 2.4 high(隙間ジャンプ3.0まで、ドア幅1.4x高さ2.4)
#  a drop higher than 2.0 = one-way (you can't climb back)(2.0より高い落下=一方通行・戻れない)

#---------------------------------------------------------------------------
# HELPERS(補助)
#---------------------------------------------------------------------------
MATS = {}


def mat(name, rgb, emit=0.0):
    #one material per color, reused if the file already has it(色ごとに1マテリアル。既にあれば再利用)
    full = "S2_" + name
    m = bpy.data.materials.get(full) or bpy.data.materials.new(full)
    m.diffuse_color = (*rgb, 1.0)    #viewport color(ビューポートの色)
    try:
        m.use_nodes = True
    except Exception:
        pass
    if m.node_tree:
        bsdf = next((n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
        if bsdf:
            bsdf.inputs["Base Color"].default_value = (*rgb, 1.0)    #render/FBX color(レンダー・FBXの色)
            if emit > 0.0:
                bsdf.inputs["Emission Color"].default_value = (*rgb, 1.0)
                bsdf.inputs["Emission Strength"].default_value = emit
    MATS[name] = m
    return m


def new_coll(name, parent):
    c = bpy.data.collections.new(name)
    parent.children.link(c)
    return c


def box_c(name, center, size, m, coll, rot=(0.0, 0.0, 0.0)):
    #a box from its center and size, rotation in degrees(中心とサイズで箱を作る。回転は度)
    hx, hy, hz = size[0] / 2, size[1] / 2, size[2] / 2
    verts = [(-hx, -hy, -hz), (hx, -hy, -hz), (hx, hy, -hz), (-hx, hy, -hz),
             (-hx, -hy, hz), (hx, -hy, hz), (hx, hy, hz), (-hx, hy, hz)]
    faces = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]    #normals face out(法線は外向き)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.uv_layers.new(name="UVMap")
    mesh.materials.append(MATS[m] if isinstance(m, str) else m)
    obj = bpy.data.objects.new(name, mesh)
    obj.location = center
    obj.rotation_euler = tuple(math.radians(a) for a in rot)
    coll.objects.link(obj)
    return obj


def box(name, x0, y0, z0, x1, y1, z1, m, coll, rot=(0.0, 0.0, 0.0)):
    #a box from 2 corners (min and max)(2つの角(最小と最大)で箱を作る)
    return box_c(name, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), (x1 - x0, y1 - y0, z1 - z0), m, coll, rot)


def climb(name, x0, y0, x1, y1, z, coll):
    #thin yellow strip on top of something you can climb or jump from(登れる/跳べる場所の上の黄色い帯)
    return box(name, x0, y0, z, x1, y1, z + 0.04, "Climb", coll)


def wall_x(name, x0, x1, y0, y1, z0, z1, m, coll, holes=()):
    #a wall running along X, cut by holes (h0, h1, bottom, top) = doors/windows(X方向の壁。穴(h0,h1,下,上)=ドア・窓で切る)
    cur, i = x0, 0
    for h0, h1, hb, ht in sorted(holes):
        if h0 > cur:
            box(f"{name}_{i}", cur, y0, z0, h0, y1, z1, m, coll); i += 1
        if hb > z0:
            box(f"{name}_{i}", h0, y0, z0, h1, y1, hb, m, coll); i += 1    #under a window(窓の下)
        if ht < z1:
            box(f"{name}_{i}", h0, y0, ht, h1, y1, z1, m, coll); i += 1    #above a door/window(ドア・窓の上)
        cur = h1
    if x1 > cur:
        box(f"{name}_{i}", cur, y0, z0, x1, y1, z1, m, coll)


def wall_y(name, x0, x1, y0, y1, z0, z1, m, coll, holes=()):
    #same as wall_x, but the wall runs along Y(wall_xと同じ。壁はY方向)
    cur, i = y0, 0
    for h0, h1, hb, ht in sorted(holes):
        if h0 > cur:
            box(f"{name}_{i}", x0, cur, z0, x1, h0, z1, m, coll); i += 1
        if hb > z0:
            box(f"{name}_{i}", x0, h0, z0, x1, h1, hb, m, coll); i += 1
        if ht < z1:
            box(f"{name}_{i}", x0, h0, ht, x1, h1, z1, m, coll); i += 1
        cur = h1
    if y1 > cur:
        box(f"{name}_{i}", x0, cur, z0, x1, y1, z1, m, coll)


def stairs_y(name, x0, x1, y0, y1, z0, z1, steps, m, coll):
    #solid stairs going up toward +Y(+Y方向に上がる中身の詰まった階段)
    d, h = (y1 - y0) / steps, (z1 - z0) / steps
    for i in range(steps):
        box(f"{name}_{i:02d}", x0, y0 + i * d, z0, x1, y0 + (i + 1) * d, z0 + (i + 1) * h, m, coll)


def marker(name, pos, coll):
    #an empty = a position for the game code (spawn, objective...). Not exported to the FBX
    #(エンプティ=ゲームコード用の位置(スポーン、目的など)。FBXには書き出さない)
    e = bpy.data.objects.new(name, None)
    e.empty_display_type = "SPHERE" if name.startswith("SPAWN") else "PLAIN_AXES"
    e.empty_display_size = 0.6
    e.location = pos
    coll.objects.link(e)
    return e


#---------------------------------------------------------------------------
# CLEAN UP the old Stage2 collection (other things in the file are kept)(古いStage2コレクションを消す。他は残す)
#---------------------------------------------------------------------------
def remove_coll(c):
    for child in list(c.children):
        remove_coll(child)
    for o in list(c.objects):
        data = o.data
        bpy.data.objects.remove(o, do_unlink=True)
        if data is not None and data.users == 0:
            bpy.data.meshes.remove(data)
    bpy.data.collections.remove(c)


old = bpy.data.collections.get("Stage2")
if old:
    remove_coll(old)

scene = bpy.context.scene
top = new_coll("Stage2", scene.collection)
c_ground = new_coll("S2_Ground", top)
c_a = new_coll("S2_A_CrashRoof", top)
c_b = new_coll("S2_B_ShopOffice", top)
c_c = new_coll("S2_C_Rooftops", top)
c_d = new_coll("S2_D_Yard", top)
c_e = new_coll("S2_E_Generator", top)
c_f = new_coll("S2_F_Factory", top)
c_mk = new_coll("S2_Markers", top)

#---------------------------------------------------------------------------
# MATERIALS(マテリアル)
#---------------------------------------------------------------------------
mat("Ground", (0.16, 0.16, 0.18))
mat("Concrete", (0.50, 0.50, 0.52))
mat("ConcreteDark", (0.34, 0.34, 0.37))
mat("Floor", (0.40, 0.36, 0.30))
mat("Wood", (0.45, 0.30, 0.15))
mat("Crate", (0.55, 0.40, 0.20))
mat("Furniture", (0.50, 0.42, 0.32))
mat("Shelf", (0.30, 0.32, 0.45))
mat("Debris", (0.30, 0.28, 0.25))
mat("Fence", (0.24, 0.24, 0.26))
mat("ContainerRed", (0.60, 0.16, 0.10))
mat("ContainerBlue", (0.15, 0.32, 0.60))
mat("Car", (0.70, 0.70, 0.75))
mat("Tank", (0.55, 0.55, 0.50))
mat("Heli", (0.85, 0.35, 0.05))
mat("Climb", (1.00, 0.80, 0.05))                 #yellow = climbable(黄=登れる)
mat("Checkpoint", (0.10, 0.80, 0.20))            #green = safe room(緑=セーフルーム)
mat("Objective", (0.10, 0.40, 1.00))             #blue = radio, fuel, generator(青=無線・燃料・発電機)
mat("Landmark", (1.00, 0.05, 0.02), emit=5.0)    #red light on the chimney(煙突の赤いライト)

#---------------------------------------------------------------------------
# GROUND + map edge (180 x 80 m)(地面+マップの端)
#---------------------------------------------------------------------------
box("Ground", -20, -30, -0.3, 160, 50, 0, "Ground", c_ground)
box("Edge_S", -20, -30, 0, 160, -29.5, 8, "Fence", c_ground)
box("Edge_N", -20, 49.5, 0, 160, 50, 8, "Fence", c_ground)
box("Edge_W", -20, -29.5, 0, -19.5, 49.5, 8, "Fence", c_ground)
box("Edge_E", 159.5, -29.5, 0, 160, 49.5, 8, "Fence", c_ground)

#---------------------------------------------------------------------------
# A + B: SHOP BUILDING x 0..30, y 0..24. roof z 8 (crash), upper floor z 4 (office)
# (店の建物。屋上z8(墜落)、2階z4(オフィス))
#---------------------------------------------------------------------------
H = 8.6    #walls stick out 0.6 above the roof = parapet(壁は屋上より0.6高い=手すり壁)
wall_x("Shop_WallS", 0, 30, 0, 0.3, 0, H, "Concrete", c_b)
wall_x("Shop_WallN", 0, 30, 23.7, 24, 0, H, "Concrete", c_b)
wall_y("Shop_WallW", 0, 0.3, 0.3, 23.7, 0, H, "Concrete", c_b)
wall_y("Shop_WallE", 29.7, 30, 0.3, 23.7, 0, H, "Concrete", c_b, holes=[(3, 5, 5.0, 6.8)])    #exit window of the office(オフィスの出口の窓)
box("Shop_Floor2", 0.3, 0.3, 3.7, 29.7, 23.7, 4.0, "Floor", c_b)

#A: roof with a broken hole = one-way drop into the storage(A: 穴の開いた屋上=倉庫への一方通行の落下)
box("Roof_0", 0.3, 0.3, 7.7, 29.7, 16, 8.0, "ConcreteDark", c_a)
box("Roof_1", 0.3, 19, 7.7, 29.7, 23.7, 8.0, "ConcreteDark", c_a)
box("Roof_2", 0.3, 16, 7.7, 6, 19, 8.0, "ConcreteDark", c_a)
box("Roof_3", 9, 16, 7.7, 29.7, 19, 8.0, "ConcreteDark", c_a)
box("Roof_StairHut", 24, 18, 8, 28, 22, 10.6, "Concrete", c_a)          #the normal way down... (普通の下り口…)
box("Roof_StairBlocked", 24.3, 16.6, 8, 27.7, 18, 9.4, "Debris", c_a)   #...is blocked(…は塞がれている)
#crashed heli (body, tail, broken rotor)(墜落したヘリ: 胴体、尾、折れたローター)
box_c("Heli_Body", (14, 8, 9.2), (8, 4, 2.4), "Heli", c_a, rot=(0, 6, -15))
box_c("Heli_Tail", (21.7, 5.9, 9.4), (8, 1.0, 0.8), "Heli", c_a, rot=(0, -4, -15))
box_c("Heli_Rotor", (12, 12.5, 8.1), (9, 0.35, 0.15), "Heli", c_a, rot=(0, 0, 30))
#debris to jump over (teaches jump)(飛び越える瓦礫・ジャンプを教える)
box("Roof_Debris_0", 4, 4, 8, 5.2, 9, 8.5, "Debris", c_a)
box("Roof_Debris_1", 19, 12, 8, 21, 13.2, 8.9, "Debris", c_a)
box("Roof_Debris_2", 8, 13, 8, 9.5, 14, 8.4, "Debris", c_a)

#B: upper floor. storage (west) | hall (east) | security office (south-east)(B: 2階。倉庫(西)|廊下(東)|警備室(南東))
wall_y("Shop_Wall_Storage", 17.85, 18.15, 0.3, 23.7, 4, 7.7, "Concrete", c_b, holes=[(12, 13.4, 4, 6.4)])
wall_x("Office_WallN", 24, 29.7, 7.85, 8.15, 4, 7.7, "Concrete", c_b, holes=[(25, 26.4, 4, 6.4)])    #checkpoint door(チェックポイントのドア)
wall_y("Office_WallW", 23.85, 24.15, 0.3, 8.15, 4, 7.7, "Concrete", c_b)
wall_x("Closet_WallN", 18.15, 23.85, 7.85, 8.15, 4, 7.7, "Concrete", c_b)
#crates under the roof hole = landing(屋上の穴の下の木箱=着地点)
box("Storage_CrateBig", 6.5, 16.5, 4, 8.5, 18.5, 5.2, "Crate", c_b)
box("Storage_CrateSmall", 8.5, 17, 4, 9.3, 17.8, 4.6, "Crate", c_b)
#shelf rows (food kit goes here later)(棚の列。後でフードキットを置く)
for i, y in enumerate((3.7, 7.7, 11.7)):
    box(f"Storage_Shelf_{i}a", 2, y, 4, 7, y + 0.6, 6.2, "Shelf", c_b)
    box(f"Storage_Shelf_{i}b", 9, y, 4, 15, y + 0.6, 6.2, "Shelf", c_b)
#hall: a desk barricade you must climb over (teaches mantle)(廊下: 乗り越える机のバリケード・よじ登りを教える)
box("Hall_Barricade", 18.15, 9.5, 4, 29.7, 10.5, 5.0, "Furniture", c_b)
climb("Hall_Barricade_Climb", 18.15, 9.5, 29.7, 10.5, 5.0, c_b)
box("Hall_Desk_0", 20, 16, 4, 22, 17, 4.8, "Furniture", c_b)
box("Hall_Desk_1", 25, 19, 4, 27, 20, 4.8, "Furniture", c_b)
#security office = CHECKPOINT 1 + the radio(警備室=チェックポイント1+無線)
box("Office_Checkpoint", 24.5, 3, 4.0, 29.2, 7, 4.02, "Checkpoint", c_b)
box("Office_Desk", 27, 0.8, 4, 29.4, 2, 4.8, "Furniture", c_b)
box("Office_Radio", 27.9, 1.2, 4.8, 28.5, 1.6, 5.1, "Objective", c_b)
climb("Office_WindowSill", 29.6, 3, 30.05, 5, 4.96, c_b)
#awning outside the window -> low roof (awning = Kenney detail-awning later)(窓の外のひさし→低い屋根)
box("Shop_Awning", 30, 2.5, 4.55, 32.5, 5.5, 4.75, "Wood", c_c)

#---------------------------------------------------------------------------
# C: ROOFTOP RUN. B2 -> plank -> B3 -> gap jump -> B4 annex -> crate -> B4 roof -> drop
# (C: 屋上ラン。B2→板→B3→隙間ジャンプ→B4の別棟→木箱→B4屋上→落下)
#---------------------------------------------------------------------------
box("B2", 32, -2, 0, 44, 12, 4, "Concrete", c_c)
box("B2_AC", 36, 6, 4, 37.5, 8, 4.9, "ConcreteDark", c_c)
box("Plank", 43.8, 4, 4.0, 47.2, 5, 4.12, "Wood", c_c)    #over the alley(路地の上)
box("B3", 47, -2, 0, 57, 12, 4, "ConcreteDark", c_c)
box("B3_AC_0", 49, 7, 4, 51, 9, 5, "Concrete", c_c)
box("B3_AC_1", 53, 1, 4, 55, 2.5, 4.8, "Concrete", c_c)
climb("B3_JumpEdge", 56.6, -2, 57, 12, 4.0, c_c)          #take off here, 2.5 m gap(ここから跳ぶ。隙間2.5m)
box("B4_Annex", 59.5, -2, 0, 63, 12, 4, "Concrete", c_c)
box("B4_Crate", 61.5, 5, 4, 63, 6.5, 5.2, "Crate", c_c)
climb("B4_Crate_Climb", 61.5, 5, 63, 6.5, 5.2, c_c)
box("B4", 63, -2, 0, 72, 12, 6, "ConcreteDark", c_c)
climb("B4_DropEdge", 71.6, 2, 72, 8, 6.0, c_c)            #one-way drop to the yard(ヤードへの一方通行の落下)
#the street below (danger) + the car alarm trap(下の通り(危険)+車のアラームの罠)
box("Street_Car_Alarm", 48, -8, 0, 52.5, -6, 1.4, "Car", c_c)
box("Street_Car_1", 60, -9.5, 0, 64.5, -7.5, 1.4, "Car", c_c)
box("Street_Car_2", 36, -6, 0, 38, -1.5, 1.4, "Car", c_c, rot=(0, 0, 12))
box("Street_Fence_S", 0, -12.2, 0, 72, -12, 3, "Fence", c_c)          #blocked street(塞がれた通り)
box("Street_Fence_W", -0.2, -12, 0, 0, 0, 3, "Fence", c_c)
box("Back_Fence_N", 30, 13, 0, 72, 13.2, 3, "Fence", c_c)
#fell into the alley? crate steps back up (L4D2 always gives a way back)(路地に落ちた? 木箱の階段で戻れる)
for i, (y0, z) in enumerate(((8.0, 1.2), (9.4, 2.4), (10.8, 3.4))):
    box(f"Alley_Crate_{i}", 45.6, y0, 0, 47, y0 + 1.4, z, "Crate", c_c)
    climb(f"Alley_Crate_{i}_Climb", 45.6, y0, 47, y0 + 1.4, z, c_c)

#---------------------------------------------------------------------------
# D: FACTORY YARD x 72..112, y -10..32. container tops = safe, ground = danger
# (D: 工場のヤード。コンテナの上=安全、地面=危険)
#---------------------------------------------------------------------------
box("Yard_Fence_S", 72, -10.2, 0, 112, -10, 3, "Fence", c_d)
box("Yard_Fence_N", 72, 32, 0, 112, 32.2, 3, "Fence", c_d)
box("Yard_Fence_W0", 71.8, -10, 0, 72, -2, 3, "Fence", c_d)
box("Yard_Fence_W1", 71.8, 12, 0, 72, 32, 3, "Fence", c_d)
box("Yard_Fence_E0", 111.8, -10, 0, 112, 0, 3, "Fence", c_d)
box("Yard_Fence_E1", 111.8, 14, 0, 112, 32, 3, "Fence", c_d)
#container route (6 x 2.5 x 2.6, Kenney shipping-container later)(コンテナのルート)
CONT = [
    ("C1_Landing", 72.5, 2, 75, 8, "ContainerRed"),
    ("C2", 76.5, 4, 82.5, 6.5, "ContainerBlue"),
    ("C3", 84, 2, 86.5, 8, "ContainerRed"),
    ("C4", 88, -2, 90.5, 4, "ContainerBlue"),
    ("C5", 92, -6, 98, -3.5, "ContainerRed"),
    ("C6", 100, 4, 102.5, 10, "ContainerBlue"),
    ("C7", 100, 11, 106, 13.5, "ContainerRed"),
    ("C8_Decor", 76, 14, 82, 16.5, "ContainerBlue"),
    ("C9_Decor", 80, 22, 86, 24.5, "ContainerRed"),
]
for name, x0, y0, x1, y1, m in CONT:
    box("Yard_" + name, x0, y0, 0, x1, y1, 2.6, m, c_d)
box("Yard_C9_Stack", 80, 22, 2.6, 86, 24.5, 5.2, "ContainerBlue", c_d)
#steps up from the ground (after the fuel)(地面から上がる段・燃料の後)
box("Yard_Step_C5", 98, -6, 0, 99.2, -4.8, 1.2, "Crate", c_d)
climb("Yard_Step_C5_Climb", 98, -6, 99.2, -4.8, 1.2, c_d)
box("Yard_Step_C6", 99, 6, 0, 100, 7.2, 1.2, "Crate", c_d)
climb("Yard_Step_C6_Climb", 99, 6, 100, 7.2, 1.2, c_d)
#the fuel container: open on the west side, fuel can inside(燃料のコンテナ: 西側が開いていて中に燃料缶)
box("Fuel_Cont_Roof", 104, -9.5, 2.4, 110, -6.5, 2.6, "ContainerRed", c_d)
box("Fuel_Cont_SideS", 104, -9.5, 0, 110, -9.3, 2.4, "ContainerRed", c_d)
box("Fuel_Cont_SideN", 104, -6.7, 0, 110, -6.5, 2.4, "ContainerRed", c_d)
box("Fuel_Cont_Back", 109.8, -9.3, 0, 110, -6.7, 2.4, "ContainerRed", c_d)
box("Fuel_Can", 108, -8.3, 0, 108.6, -7.7, 0.6, "Objective", c_d)
#tanks (Kenney detail-tank later)(タンク)
box("Yard_Tank_0", 88, 20, 0, 91, 23, 5, "Tank", c_d)
box("Yard_Tank_1", 92, 20, 0, 95, 23, 5, "Tank", c_d)
#control room = CHECKPOINT 2(制御室=チェックポイント2)
wall_x("CP2_WallS", 100, 108, 24, 24.3, 0, 3.5, "Concrete", c_d, holes=[(103, 104.4, 0, 2.4)])
wall_x("CP2_WallN", 100, 108, 31.2, 31.5, 0, 3.5, "Concrete", c_d)
wall_y("CP2_WallW", 100, 100.3, 24.3, 31.2, 0, 3.5, "Concrete", c_d)
wall_y("CP2_WallE", 107.7, 108, 24.3, 31.2, 0, 3.5, "Concrete", c_d)
box("CP2_Roof", 100, 24, 3.5, 108, 31.5, 3.8, "ConcreteDark", c_d)
box("CP2_Checkpoint", 100.5, 24.5, 0, 107.5, 31, 0.02, "Checkpoint", c_d)

#---------------------------------------------------------------------------
# E: GENERATOR = crescendo. a scaffold to hold on, stepped down to the generator
# (E: 発電機=クレッシェンド。耐える足場、発電機へ段で下りる)
#---------------------------------------------------------------------------
box("Generator", 107.5, 11.5, 0, 110.5, 14, 2, "Objective", c_e)
box("Hold_Scaffold", 100, 16, 0, 103, 19, 4.8, "Wood", c_e)
for i, (x0, z) in enumerate(((103, 3.6), (104.2, 2.4), (105.4, 1.2))):
    box(f"Hold_Step_{i}", x0, 16, 0, x0 + 1.2, 19, z, "Crate", c_e)
    climb(f"Hold_Step_{i}_Climb", x0, 16, x0 + 1.2, 19, z, c_e)

#---------------------------------------------------------------------------
# F: FACTORY. annex roof z 5 -> stairs -> main roof z 10 (finale) -> stairs -> water tower z 15
# (F: 工場。別棟の屋上z5→階段→本館の屋上z10(フィナーレ)→階段→給水塔z15)
#---------------------------------------------------------------------------
box("Factory_Annex", 112, 0, 0, 120, 14, 5, "Concrete", c_f)
box("Factory_Main", 120, -10, 0, 140, 32, 10, "ConcreteDark", c_f)
box("Factory_Cont", 109, 4, 0, 111.5, 10, 2.6, "ContainerBlue", c_f)    #up to the annex(別棟へ上がる)
box("Factory_Cont_Crate", 110, 6, 2.6, 111.5, 7.5, 3.8, "Crate", c_f)
climb("Factory_Cont_Crate_Climb", 110, 6, 111.5, 7.5, 3.8, c_f)
climb("Factory_Annex_Edge", 112, 4, 112.4, 10, 5.0, c_f)
stairs_y("Factory_Stairs", 117, 120, 1, 12, 5, 10, 20, "Fence", c_f)
#parapet around the finale roof, open where the stairs arrive(フィナーレの屋上の手すり壁。階段の所は開いている)
P = 10.8
box("Parapet_S", 120, -10, 10, 140, -9.7, P, "Concrete", c_f)
box("Parapet_N", 120, 31.7, 10, 140, 32, P, "Concrete", c_f)
wall_y("Parapet_W", 120, 120.3, -9.7, 31.7, 10, P, "Concrete", c_f, holes=[(10, 14, 10, P)])
box("Parapet_E", 139.7, -9.7, 10, 140, 31.7, P, "Concrete", c_f)
box("Roof_Vent_0", 123, 0, 10, 125, 2, 10.8, "Concrete", c_f)
box("Roof_Vent_1", 126, 24, 10, 128, 26, 11, "Concrete", c_f)
box("Roof_Skylight", 130, -4, 10, 136, 2, 10.5, "Concrete", c_f)
#water tower (Kenney water-tower later): platform z 15, tank on top(給水塔: 足場z15、上にタンク)
stairs_y("Tower_Stairs", 127.5, 129, 8, 17, 10, 15, 20, "Fence", c_f)
box("Tower_Platform", 127.5, 17, 14.8, 135, 23, 15, "Wood", c_f)
for i, (lx, ly) in enumerate(((128, 17.5), (134.2, 17.5), (128, 22.2), (134.2, 22.2))):
    box(f"Tower_Leg_{i}", lx, ly, 10, lx + 0.4, ly + 0.4, 14.8, "Fence", c_f)
box("Tower_Tank", 130, 18.5, 15, 134, 22.5, 19.5, "Tank", c_f)
#the landmark: tall chimney with a red light, seen from the crash roof(ランドマーク: 赤いライトの高い煙突。墜落した屋上から見える)
box("Chimney", 136, 26, 10, 139, 29, 36, "Concrete", c_f)
box("Chimney_Light", 135.8, 25.8, 36, 139.2, 29.2, 36.6, "Landmark", c_f)

#---------------------------------------------------------------------------
# MARKERS for the game code (Blender meters. game = x10)(ゲームコード用のマーカー。Blenderのm、ゲーム=×10)
#---------------------------------------------------------------------------
MARKERS = {
    "PLAYER_START": (14, 13, 8),
    "HELI_CRASH": (14, 8, 8),
    "FX_FIRE": (15, 8, 10.5),
    "CHECKPOINT_1": (27, 5, 4),
    "OBJ_RADIO": (28.2, 1.4, 5.1),
    "CAR_ALARM": (50.25, -7, 1.4),
    "CHECKPOINT_2": (104, 28, 0),
    "OBJ_FUEL": (108.3, -8, 0.6),
    "OBJ_GENERATOR": (109, 12.75, 0),
    "HOLD_SPOT": (101.5, 17.5, 4.8),
    "FINALE_HOLD": (130, 6, 10),
    "STALKER_CLIMB": (141, 0, 0),
    "HELI_RESCUE": (131, 28, 16),
    "LANDMARK_LIGHT": (137.5, 27.5, 36.6),
    #spawn points: all out of sight, the Director-lite picks one the camera can't see(スポーン地点: 全部見えない場所)
    "SPAWN_01": (16, 22, 4),
    "SPAWN_02": (28, 22, 4),
    "SPAWN_03": (35, -9, 0),
    "SPAWN_04": (68, -9, 0),
    "SPAWN_05": (45.5, 0, 0),
    "SPAWN_06": (75, 29, 0),
    "SPAWN_07": (96, 30, 0),
    "SPAWN_08": (100, -9, 0),
    "SPAWN_09": (90, 10, 0),
    "SPAWN_10": (110, 25, 0),
}
for name, pos in MARKERS.items():
    marker(name, pos, c_mk)

#---------------------------------------------------------------------------
# SAVE + EXPORT (only with --save)(保存+書き出し。--saveの時だけ)
#---------------------------------------------------------------------------
meshes = [o for o in top.all_objects if o.type == "MESH"]
print("STAGE2 greybox built:", len(meshes), "boxes,", len(MARKERS), "markers")

if SAVE:
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
    #same units trick as city_expand.py, so the game reads it at the same size as the city
    #(city_expand.pyと同じ単位の設定。ゲームで街と同じ大きさになる)
    us = scene.unit_settings
    old_scale = us.scale_length
    us.scale_length = 0.01
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=OUT_FBX,
        use_selection=True,
        object_types={"MESH"},
        apply_scale_options="FBX_SCALE_NONE",
        global_scale=100.0,
        add_leaf_bones=False,
        bake_anim=False,
    )
    us.scale_length = old_scale
    print("STAGE2 saved:", OUT_BLEND, "and", OUT_FBX)
