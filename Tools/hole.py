import unreal, json
W = "/Game/MOUT_Fabrication/Meshes/MOUTFabrications/ModularAssets/BreezeBlockKit/Walls/"
out = {}
for n in ["Windows/SM_Wall_WindowRegular_Full", "Windows/SM_Wall_WindowLong_Full", "SM_Wall_Door_Full"]:
    m = unreal.EditorAssetLibrary.load_asset(W + n)
    d = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, 0)
    v = d[0]
    xs = sorted({round(p.x) for p in v}); zs = sorted({round(p.z) for p in v})
    out[n] = {"x": xs, "z": zs}
open(unreal.Paths.project_saved_dir() + "hole.json", "w").write(json.dumps(out))
