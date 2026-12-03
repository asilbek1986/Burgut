import unreal, json
out = {}
reg = unreal.AssetRegistryHelpers.get_asset_registry()
for ad in reg.get_assets_by_path("/Game/PN_interactiveSpruceForest/Meshes", recursive=True):
    if str(ad.asset_class_path.asset_name) != "StaticMesh":
        continue
    m = unreal.EditorAssetLibrary.load_asset(str(ad.package_name))
    b = m.get_bounding_box()
    s = b.max - b.min
    out[str(ad.package_name)] = {"min": [round(b.min.x), round(b.min.y), round(b.min.z)], "size": [round(s.x), round(s.y), round(s.z)],
        "tris": m.get_num_triangles(0) if hasattr(m, "get_num_triangles") else -1,
        "nanite": bool(m.get_editor_property("nanite_settings").enabled)}
with open(unreal.Paths.project_saved_dir() + "spruce_dump.json", "w") as f:
    json.dump(out, f, indent=1)
