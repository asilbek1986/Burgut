import unreal, json
out = {}
reg = unreal.AssetRegistryHelpers.get_asset_registry()
for path in ["/Game/MOUT_Fabrication/Meshes/Communications", "/Engine/BasicShapes"]:
    for ad in reg.get_assets_by_path(path, recursive=True):
        if str(ad.asset_class_path.asset_name) != "StaticMesh":
            continue
        m = unreal.EditorAssetLibrary.load_asset(str(ad.package_name))
        b = m.get_bounding_box(); s = b.max - b.min
        out[str(ad.package_name)] = {"min": [round(b.min.x), round(b.min.y), round(b.min.z)], "size": [round(s.x), round(s.y), round(s.z)],
            "tris": m.get_num_triangles(0), "coll": bool(m.get_editor_property("body_setup")),
            "mats": [str(x.get_editor_property("material_interface").get_path_name()) if x.get_editor_property("material_interface") else None for x in m.get_editor_property("static_materials")]}
for ad in reg.get_assets_by_path("/Game/Burgut", recursive=True):
    if "Material" in str(ad.asset_class_path.asset_name):
        out.setdefault("_mats", []).append(str(ad.package_name))
with open(unreal.Paths.project_saved_dir() + "radar_dump.json", "w") as f:
    json.dump(out, f, indent=1)
