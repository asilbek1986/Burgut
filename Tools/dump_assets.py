# Burgut: tanlangan modellarning o'lchami (bounding box) va materiallarini Saved/asset_dump.json ga yozadi.
import unreal, json
M = "/Game/MOUT_Fabrication/Meshes/"
W = M + "MOUTFabrications/ModularAssets/"
P = M + "MOUTFabrications/Props/"
paths = [
 "/Game/MOUT_Fabrication/Blueprints/Hangar/SM_Hangar",
 M + "Checkpoint/GuardTower/SM_GuardTower_01/SM_GuardTower_01",
 M + "Checkpoint/GuardTower/SM_GuardTower_02/SM_Guardtower_02",
 M + "Checkpoint/CheckPointBarrier/SM_Checkpoint_Barrier_01",
 M + "Communications/ATCandRadio/SM_RadioTower_01",
 M + "Communications/MobileRadar/SM_MobileRadar_01",
 M + "Barracks/SM_ACUnit/SM_ACUnit_01",
 M + "Barracks/SM_FuelWaterTank/SM_WaterTank_01",
 M + "Barracks/SM_Lamps/SM_Lamp_01a",
 W + "BreezeBlockKit/Walls/SM_Wall_Plain_Full",
 W + "BreezeBlockKit/Walls/SM_Wall_Door_Full",
 W + "BreezeBlockKit/Walls/SM_Wall_Pillar_2x2",
 W + "BreezeBlockKit/Walls/HalfHeight/SM_Wall_Plain",
 W + "BreezeBlockKit/Walls/Windows/SM_Wall_WindowRegular_Full",
 W + "BreezeBlockKit/Flooring/FullSize/SM_Floor_Full",
 W + "ContainerKit/Walls/SM_ContainerWall_01a",
 W + "ContainerKit/Walls/SM_ContainerDoor_01a",
 W + "ContainerKit/Walls/SM_ContainerWIndow_01a",
 W + "ContainerKit/FloorAndCeiling/SM_ContainerCeiling_01",
 W + "ContainerKit/FloorAndCeiling/SM_ContainerFloor_01",
 W + "ContainerKit/Pillars/SM_ContainerCornerPillar_01a",
 W + "Props/SM_AccessGate/SM_Access_Gate_01",
 P + "SM_ConcreteBlock/SM_ConcreteBarrierBlock_01",
 P + "SM_Sandbags/SM_Sandbags_01a",
 P + "SM_StreetLamps/SM_SingleLight_01",
 P + "SM_StreetLamps/SM_DoubleLight_01",
]
F = "/Game/Fab/Megascans/3D/"
paths += [
 F + "Forest_Nordic_Rock_Boulder_Stone_Large_02_zcmjaf0/Raw/SM_zcmjaf0_tier_0/StaticMeshes/SM_zcmjaf0_tier_0",
 F + "Nordic_Forest_Ledge_Rock_Large_tmrwaj1da/Raw/tmrwaj1da_tier_0/StaticMeshes/tmrwaj1da_tier_0",
 F + "Plowed_Snow_Ground_vcyhedzga/Raw/vcyhedzga_tier_0/StaticMeshes/vcyhedzga_tier_0",
 F + "Rocky_Snow_Pile_xfroec0qx/Raw/xfroec0qx_tier_0/StaticMeshes/xfroec0qx_tier_0",
 F + "Snow_Embankment_uhqffeyfa/Raw/uhqffeyfa_tier_0/StaticMeshes/uhqffeyfa_tier_0",
] + [F + "Military_Trenches_Wire_Barbed_Set_zjtmfhciy/Raw/SM_zjtmfhciy_tier_0/StaticMeshes/SM_zjtmfhciy_%d" % i for i in range(7)]

out = {}
for p in paths:
    m = unreal.EditorAssetLibrary.load_asset(p) if unreal.EditorAssetLibrary.does_asset_exist(p) else None
    if not m:
        out[p] = "YOQ"
        continue
    b = m.get_bounding_box()
    s = b.max - b.min
    out[p] = {"min": [round(b.min.x), round(b.min.y), round(b.min.z)], "size": [round(s.x), round(s.y), round(s.z)],
              "nanite": bool(m.get_editor_property("nanite_settings").enabled),
              "mats": [s2.material_interface.get_path_name() if s2.material_interface else "" for s2 in m.static_materials][:2]}

# Megaplant qarag'ayi ichida nima bor
reg = unreal.AssetRegistryHelpers.get_asset_registry()
out["_pine"] = sorted({"%s (%s)" % (a.package_name, a.asset_class_path.asset_name) for a in reg.get_assets_by_path("/Game/Megaplant_Library/Tree_Baltic_Pine/Tree_Baltic_Pine_01", recursive=True)})

mi = unreal.EditorAssetLibrary.load_asset(F + "Plowed_Snow_Ground_vcyhedzga/Raw/vcyhedzga_tier_0/Materials/MI_vcyhedzga")
if mi:
    L = unreal.MaterialEditingLibrary
    out["_snow_mi"] = {"parent": mi.get_editor_property("parent").get_path_name(),
                       "scalar": [str(x) for x in L.get_scalar_parameter_names(mi)],
                       "tex": [str(x) for x in L.get_texture_parameter_names(mi)],
                       "vec": [str(x) for x in L.get_vector_parameter_names(mi)]}

with open(unreal.Paths.project_saved_dir() + "asset_dump.json", "w") as f:
    json.dump(out, f, indent=1)
