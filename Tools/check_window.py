import unreal, json
out = {}
W = "/Game/MOUT_Fabrication/Meshes/MOUTFabrications/ModularAssets/BreezeBlockKit/Walls/"
for p in [W + "Windows/SM_Wall_WindowRegular_Full", W + "Windows/SM_Wall_WindowLong_Full", W + "Windows/SM_Wall_WindowSmall_Full",
          W + "SM_Wall_Door_Full", "/Game/MOUT_Fabrication/Meshes/Barracks/SM_Lamps/SM_Lamp_01a",
          "/Game/MOUT_Fabrication/Meshes/MOUTFabrications/Props/SM_StreetLamps/SM_SingleLight_01",
          "/Game/MOUT_Fabrication/Meshes/MOUTFabrications/ModularAssets/ContainerKit/WindowAccessories/SM_Window_Single"]:
    m = unreal.EditorAssetLibrary.load_asset(p)
    if not m:
        out[p] = "YOQ"; continue
    slots = []
    for i, s in enumerate(m.static_materials):
        mi = s.material_interface
        base = mi.get_base_material() if mi else None
        slots.append({"i": i, "slot": str(s.material_slot_name), "mat": mi.get_path_name() if mi else None,
                      "base": base.get_name() if base else None,
                      "blend": str(base.get_editor_property("blend_mode")) if base else None})
    b = m.get_bounding_box()
    out[p.split("/")[-1]] = {"slots": slots, "min": [b.min.x, b.min.y, b.min.z], "max": [b.max.x, b.max.y, b.max.z]}
    # deraza teshigi: pastki LOD dagi uchburchaklar bo'yicha yo'q joyni topish qiyin, shuning uchun sectionlar bounds
    try:
        n = m.get_num_sections(0)
        secs = []
        for s in range(n):
            d = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, s)
            v = d[0]
            xs = [p_.x for p_ in v]; ys = [p_.y for p_ in v]; zs = [p_.z for p_ in v]
            secs.append({"s": s, "x": [round(min(xs)), round(max(xs))], "y": [round(min(ys)), round(max(ys))], "z": [round(min(zs)), round(max(zs))], "verts": len(v)})
        out[p.split("/")[-1]]["sections"] = secs
    except Exception as e:
        out[p.split("/")[-1]]["sec_err"] = str(e)
with open(unreal.Paths.project_saved_dir() + "check_window.json", "w") as f:
    json.dump(out, f, indent=1)
