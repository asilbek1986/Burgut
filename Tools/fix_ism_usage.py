# Burgut: o'z materiallarimizga "Instanced Static Meshes" belgisini qo'yadi va saqlaydi
# (aks holda tayyor o'yinda devorlar va derazalar ko'rinmay qolishi mumkin).
# Natija: Saved/fix_ism_usage.txt
import unreal
paths = [
    "/Game/Burgut/Materials/M_Burgut_BreezeBlock",
    "/Game/Burgut/Materials/M_Burgut_Concrete",
    "/Game/Burgut/Materials/M_Burgut_WindowGlow",
    "/Game/Burgut/Materials/M_Burgut_SnowFresh",
    "/Game/Burgut/Materials/M_Burgut_SnowTrampled",
]
out = []
for p in paths:
    m = unreal.EditorAssetLibrary.load_asset(p)
    if not m:
        out.append("YO'Q " + p); continue
    try:
        was = m.get_editor_property("used_with_instanced_static_meshes")
        if not was:
            m.set_editor_property("used_with_instanced_static_meshes", True)
            unreal.MaterialEditingLibrary.recompile_material(m)
            unreal.EditorAssetLibrary.save_loaded_asset(m, False)
        out.append(("ALLAQACHON " if was else "TUZATILDI ") + p)
    except Exception as e:
        out.append("XATO " + p + " " + str(e))
# Garaj, minora, yuk mashinasi modellarida to'qnashuv bormi
for p in ["/Game/MOUT_Fabrication/Blueprints/Hangar/SM_Hangar",
          "/Game/MOUT_Fabrication/Meshes/Checkpoint/GuardTower/SM_GuardTower_01/SM_GuardTower_01",
          "/Game/MOUT_Fabrication/Meshes/Communications/MobileRadar/SM_MobileRadar_01"]:
    sm = unreal.EditorAssetLibrary.load_asset(p)
    if not sm:
        out.append("YO'Q " + p); continue
    bs = sm.get_editor_property("body_setup")
    flag = bs.get_editor_property("collision_trace_flag") if bs else None
    n = unreal.EditorStaticMeshLibrary.get_simple_collision_count(sm)
    out.append("COLLISION %s simple=%d flag=%s" % (p, n, flag))
open(unreal.Paths.project_saved_dir() + "fix_ism_usage.txt", "w").write("\n".join(out))
