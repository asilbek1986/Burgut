import unreal, json
out = {}
reg = unreal.AssetRegistryHelpers.get_asset_registry()

for ad in reg.get_assets_by_path("/Game/PN_interactiveSpruceForest/ExampleContent/Winter/Meshes", recursive=True):
    if str(ad.asset_class_path.asset_name) != "StaticMesh":
        continue
    m = unreal.EditorAssetLibrary.load_asset(str(ad.package_name))
    b = m.get_bounding_box(); s = b.max - b.min
    lods = m.get_num_lods()
    out[str(ad.package_name)] = {"size": [round(s.x), round(s.y), round(s.z)], "minz": round(b.min.z), "lods": lods,
        "tris": [m.get_num_triangles(i) for i in range(lods)],
        "nanite": bool(m.get_editor_property("nanite_settings").enabled),
        "mats": [str(x.get_editor_property("material_interface").get_path_name()) if x.get_editor_property("material_interface") else None for x in m.get_editor_property("static_materials")]}
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    if a.get_actor_label() == "Norway_Forest_HISM":
        for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
            out["forest_comp"] = {"cls": c.get_class().get_name(), "cull": [c.get_editor_property("instance_start_cull_distance"), c.get_editor_property("instance_end_cull_distance")],
                "shadow": c.get_editor_property("cast_shadow"), "coll": str(c.get_collision_enabled())}
with open(unreal.Paths.project_saved_dir() + "winter_dump.json", "w") as f:
    json.dump(out, f, indent=1)

