import unreal, json
out = {}
def mats(path):
    m = unreal.EditorAssetLibrary.load_asset(path)
    if not m: return "YOQ"
    res = []
    slots = m.static_materials if isinstance(m, unreal.StaticMesh) else m.materials
    for s in slots:
        mi = s.material_interface
        if not mi:
            res.append("None"); continue
        base = mi.get_base_material()
        res.append({"mat": mi.get_path_name(), "base": base.get_path_name() if base else None, "slot": str(s.material_slot_name)})
    return res
W = "/Game/MOUT_Fabrication/Meshes/MOUTFabrications/ModularAssets/"
out["wall"] = mats(W + "BreezeBlockKit/Walls/SM_Wall_Plain_Full")
out["container"] = mats(W + "ContainerKit/Walls/SM_ContainerWall_01a")
out["floor"] = mats(W + "BreezeBlockKit/Flooring/FullSize/SM_Floor_Full")
out["tower"] = mats("/Game/MOUT_Fabrication/Meshes/Checkpoint/GuardTower/SM_GuardTower_01/SM_GuardTower_01")
out["pineA"] = mats("/Game/Megaplant_Library/Tree_Baltic_Pine/Tree_Baltic_Pine_01/Tree_Baltic_Pine_01_A")
sk = unreal.EditorAssetLibrary.load_asset("/Game/Megaplant_Library/Tree_Baltic_Pine/Tree_Baltic_Pine_01/Tree_Baltic_Pine_01_A")
if sk:
    b = sk.get_bounds()
    out["pine_bounds"] = [b.box_extent.x, b.box_extent.y, b.box_extent.z]
# MOUT ichidagi oddiy (SBSAR bo'lmagan) beton/devor materiallari
reg = unreal.AssetRegistryHelpers.get_asset_registry()
cands = []
for ad in reg.get_assets_by_path("/Game/MOUT_Fabrication/Materials", recursive=True):
    n = str(ad.asset_name).lower()
    if any(k in n for k in ["concrete", "wall", "brick", "breeze", "metal", "container"]) and "sbsar" not in str(ad.package_path).lower():
        cands.append("%s (%s)" % (ad.package_name, ad.asset_class_path.asset_name))
out["mout_mats"] = sorted(cands)[:60]
sb = []
for ad in reg.get_assets_by_path("/Game/MOUT_Fabrication/Materials/TilingMaterials", recursive=True):
    sb.append("%s (%s)" % (ad.package_name, ad.asset_class_path.asset_name))
out["tiling"] = sorted(sb)[:60]
with open(unreal.Paths.project_saved_dir() + "check_mats.json", "w") as f:
    json.dump(out, f, indent=1)
