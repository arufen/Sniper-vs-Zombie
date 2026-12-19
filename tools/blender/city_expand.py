#---------------------------------------------------------------------------
# city_expand.py
# makes city_extension.fbx = a new ring around the whole city, the same on all 4 sides:
#   old edge road | 2 tiles of new blocks with buildings | new outer ring road
# (city_extension.fbx = 街全体を囲む新しいリング。4辺とも同じ:
#   元の外周道路 | 建物のある新しい区画2タイル | 新しい外周道路)
#
# the old city_normal_fix.fbx is only READ, never changed(元のcity_normal_fix.fbxは読むだけで変更しない)
#
# run from the repo root, no Blender window needed(リポジトリのルートから実行。Blenderの画面は不要):
#   "C:\Program Files\Blender Foundation\Blender 5.0\blender.exe" --background --factory-startup
#       --python tools/blender/city_expand.py
#---------------------------------------------------------------------------
import bpy
import math
import os
import random
from mathutils import Matrix, Vector

#---------------------------------------------------------------------------
# SETTINGS(設定)
#---------------------------------------------------------------------------
SRC_FBX = "data/Game/Models/Stage/city_normal_fix.fbx"    #the old city, read only(元の街・読むだけ)
OUT_FBX = "data/Game/Models/Stage/city_extension.fbx"     #the new ring only(新しいリングだけ)

#the city is made of 10x10 tiles. cell (0,0) = the south-west corner tile of the old ring road
#(街は10x10のタイルでできている。セル(0,0)=元の外周道路の南西の角タイル)
TILE = 10.0
X0, Y0 = -33.85, -20.77         #center of cell (0,0), Blender units (game = x10)(セル(0,0)の中心・Blender単位。ゲーム=×10)
OLD_MAX_X, OLD_MAX_Y = 11, 12   #old ring road = cells 0..11 x 0..12(元の外周道路=セル0..11 x 0..12)
STRIP = 2                       #new block depth in tiles between the old and new road(新旧の道路の間の区画の奥行き・タイル数)

#tiles copied from the old city(元の街からコピーするタイル)
ROAD_STRAIGHT = "Plane.003"    #straight road, runs north-south at rotation 0(直線道路。回転0で南北向き)
ROAD_CORNER   = "Plane.012"    #corner road, south-west corner at rotation 90(角の道路。回転90で南西の角)
GROUND        = "Plane"        #plain sidewalk tile for the new blocks(新しい区画の歩道タイル)

#buildings to copy (with their roofs/windows), and how many tiles wide they are along the road
#(コピーする建物(屋根や窓ごと)と、道路沿いの幅のタイル数)
BUILDINGS = [
    ("Casa", 1), ("Condominio", 1), ("Condominio.001", 1), ("Condominio.001", 1), ("Home", 1),    #listed twice = picked more often(2回書く=選ばれやすい)
    ("SuperMarket", 2), ("Factory", 2), ("Villa", 2), ("Ufficio", 2), ("Ufficio", 2),
]
#"Storage" is left out: it is turned inside the pack and is really 22 long, it sticks onto the road(「Storage」は除外: パック内で回転していて実は長さ22、道路にはみ出す)
CORNER_BUILDINGS = ["Ufficio", "Ufficio", "Villa"]    #one big building in each 2x2 corner block(2x2の角の区画に大きい建物を1つ)
SEED = 7                                    #change it for a different building order(変えると建物の並びが変わる)
#hand picked swaps after the random pick: "side + slot" -> building, same width only(ランダムの後で手で選んだ入れ替え: 「辺+番号」→建物。同じ幅だけ)
#the random order does not change, so the other slots stay the same(ランダムの順番は変わらないので、他の場所はそのまま)
OVERRIDES = {
    "S05": "Factory",        #was Ufficio, too many towers in a row on the south side(元はUfficio。南側にタワーが並びすぎ)
    "S10": "SuperMarket",    #was Ufficio(元はUfficio)
}

#---------------------------------------------------------------------------
# HELPERS(補助)
#---------------------------------------------------------------------------
def cell_center(gx, gy):
    return Vector((X0 + gx * TILE, Y0 + gy * TILE, 0.0))


def tree_of(obj):
    #the object + all its children (roof, windows...)(オブジェクトと全部の子(屋根・窓など))
    out = [obj]
    for c in obj.children:
        out += tree_of(c)
    return out


def footprint_center(objs):
    #middle of all parts seen from above(上から見た全パーツの中心)
    pts = [o.matrix_world @ Vector(c) for o in objs if o.type == 'MESH' for c in o.bound_box]
    return Vector(((min(p.x for p in pts) + max(p.x for p in pts)) / 2, (min(p.y for p in pts) + max(p.y for p in pts)) / 2, 0.0))


made = []


def place(name, pos, angle_deg):
    #copy an object (and its children) so its footprint center lands on pos, turned by angle
    #(オブジェクト(と子)をコピーし、上から見た中心をposに置いてangle度回す)
    src = bpy.data.objects[name]
    parts = tree_of(src)
    move = (Matrix.Translation(pos) @ Matrix.Rotation(math.radians(angle_deg), 4, 'Z') @ Matrix.Translation(-footprint_center(parts)))
    for o in parts:
        if o.type != 'MESH':
            continue
        c = o.copy()
        c.data = o.data.copy()
        c.parent = None
        c.matrix_world = move @ o.matrix_world
        bpy.context.scene.collection.objects.link(c)
        made.append(c)


def place_tile(name, gx, gy, angle_deg):
    #tiles keep their own rotation, plus angle(タイルは元の回転に、さらにangleを足す)
    src = bpy.data.objects[name]
    c = src.copy()
    c.data = src.data.copy()
    c.parent = None
    here = src.matrix_world.translation
    c.matrix_world = (Matrix.Translation(cell_center(gx, gy) + Vector((0, 0, here.z))) @ Matrix.Rotation(math.radians(angle_deg), 4, 'Z') @
                      Matrix.Translation(-here) @ src.matrix_world)
    bpy.context.scene.collection.objects.link(c)
    made.append(c)


#---------------------------------------------------------------------------
# BUILD(作成)
#---------------------------------------------------------------------------
root = os.getcwd()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(root, SRC_FBX))
originals = list(bpy.context.scene.objects)
rng = random.Random(SEED)

#new ring road cells(新しい外周道路のセル)
lo_x, hi_x = -STRIP - 1, OLD_MAX_X + STRIP + 1
lo_y, hi_y = -STRIP - 1, OLD_MAX_Y + STRIP + 1

#ROADS: straight tiles on the 4 sides, corner tiles on the 4 corners(道路: 4辺に直線タイル、4つの角に角タイル)
#rotation picks the side the sidewalk faces: always toward the new blocks inside(回転で歩道の向きを決める: いつも内側の新区画へ)
for gy in range(lo_y + 1, hi_y):
    place_tile(ROAD_STRAIGHT, lo_x, gy, 0)      #west(西)
    place_tile(ROAD_STRAIGHT, hi_x, gy, 180)    #east(東)
for gx in range(lo_x + 1, hi_x):
    place_tile(ROAD_STRAIGHT, gx, lo_y, 90)     #south(南)
    place_tile(ROAD_STRAIGHT, gx, hi_y, 270)    #north(北)
place_tile(ROAD_CORNER, lo_x, lo_y, 0)      #south-west(南西)
place_tile(ROAD_CORNER, hi_x, lo_y, 90)     #south-east(南東)
place_tile(ROAD_CORNER, hi_x, hi_y, 180)    #north-east(北東)
place_tile(ROAD_CORNER, lo_x, hi_y, 270)    #north-west(北西)

#GROUND: every cell between the old ring and the new ring(地面: 新旧の外周道路の間の全セル)
for gx in range(lo_x + 1, hi_x):
    for gy in range(lo_y + 1, hi_y):
        if 0 <= gx <= OLD_MAX_X and 0 <= gy <= OLD_MAX_Y:
            continue
        place_tile(GROUND, gx, gy, 0)

#BUILDINGS along each side, fronts facing the old city(各辺に建物。正面は元の街の方へ)
#a side = (first cell, step along the side, how many cells, outward direction, facing angle)
#(辺=(最初のセル、辺に沿った1歩、セル数、外向き、向きの角度))
mid = (STRIP + 1) / 2.0    #strip middle, in tiles from the old road(区画の中央・元の道路からのタイル数)
sides = [
    ("W", Vector((0, 0)), Vector((0, 1)), OLD_MAX_Y + 1, Vector((-1, 0)), 270),         #west(西)
    ("E", Vector((OLD_MAX_X, 0)), Vector((0, 1)), OLD_MAX_Y + 1, Vector((1, 0)), 90),   #east(東)
    ("S", Vector((0, 0)), Vector((1, 0)), OLD_MAX_X + 1, Vector((0, -1)), 0),           #south(南)
    ("N", Vector((0, OLD_MAX_Y)), Vector((1, 0)), OLD_MAX_X + 1, Vector((0, 1)), 180),  #north(北)
]
for tag, start, step, count, out, angle in sides:
    i = 0
    while i < count:
        name, width = rng.choice(BUILDINGS)
        if i + width > count:
            name, width = rng.choice([b for b in BUILDINGS if b[1] == 1])
        name = OVERRIDES.get(f"{tag}{i:02d}", name)    #slot name like "S05", same as in Blender(「S05」のような名前。Blenderと同じ)
        cell = start + step * (i + (width - 1) / 2.0) + out * mid
        place(name, cell_center(cell.x, cell.y), angle)
        i += width

#one big building in each corner block(角の区画に大きい建物を1つずつ)
for cx, cy in [(-mid, -mid), (OLD_MAX_X + mid, -mid), (OLD_MAX_X + mid, OLD_MAX_Y + mid), (-mid, OLD_MAX_Y + mid)]:
    place(rng.choice(CORNER_BUILDINGS), cell_center(cx, cy), rng.choice([0, 90, 180, 270]))

#remove the old city, keep only the new parts(元の街を消して、新しい部分だけ残す)
for o in originals:
    bpy.data.objects.remove(o)

#join into ONE object = one mesh per material in the game (few draw calls)(1つに結合=ゲームではマテリアルごとに1メッシュ。描画回数が少ない)
bpy.ops.object.select_all(action='DESELECT')
for o in made:
    o.select_set(True)
bpy.context.view_layer.objects.active = made[0]
bpy.ops.object.join()
joined = bpy.context.view_layer.objects.active
joined.name = "CityExtension"
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

#---------------------------------------------------------------------------
# EXPORT(書き出し)
#---------------------------------------------------------------------------
#same units as the old city file (UnitScaleFactor 1 = cm), so the game reads both at the same size
#(元の街ファイルと同じ単位(UnitScaleFactor 1=cm)。ゲームで両方同じ大きさになる)
bpy.context.scene.unit_settings.scale_length = 0.01
bpy.ops.export_scene.fbx(
    filepath=os.path.join(root, OUT_FBX),
    use_selection=False,
    object_types={'MESH'},
    apply_scale_options='FBX_SCALE_NONE',
    global_scale=100.0,      #checked: loads back at the same size as the old city(確認済み: 読み込み直すと元の街と同じ大きさ)
    path_mode='RELATIVE',    #textures stay in city_normal_fix.fbm/(テクスチャはcity_normal_fix.fbm/のまま)
    embed_textures=False,
    add_leaf_bones=False,
    bake_anim=False,
)
tris = sum(len(p.vertices) - 2 for p in joined.data.polygons)
print("CITY_EXPAND done:", OUT_FBX, "triangles", tris)
