# Burgut: BurgutAI plaginida birinchi dushman turini yaratadi.
#   DA_Soqchi          - BurgutEnemyProfile (sozlamalar)
#   BP_Dushman_Soqchi  - BurgutEnemyBase dan meros olgan Blueprint
# Qayta ishga tushirsa bo'ladi: bor assetlar qayta yaratilmaydi, faqat sozlamalari yangilanadi.
import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
DEST = "/BurgutAI/Agents/Dushmanlar"

MANNY = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"
ANIM = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C"


def log(msg):
    unreal.log("[BurgutAI] " + msg)


# 1) Profil
prof_path = DEST + "/DA_Soqchi"
if EAL.does_asset_exist(prof_path):
    prof = EAL.load_asset(prof_path)
    log("DA_Soqchi bor, yangilanmoqda")
else:
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.BurgutEnemyProfile)
    prof = AT.create_asset("DA_Soqchi", DEST, unreal.BurgutEnemyProfile, factory)
    log("DA_Soqchi yaratildi")

prof.set_editor_property("display_name", unreal.Text("Soqchi"))
mesh = unreal.load_asset(MANNY)
if mesh:
    prof.set_editor_property("body_mesh", mesh)
else:
    unreal.log_warning("[BurgutAI] Manny topilmadi: " + MANNY)
anim = unreal.load_object(None, ANIM)
if anim:
    prof.set_editor_property("anim_class", anim)
else:
    unreal.log_warning("[BurgutAI] ABP_Unarmed topilmadi: " + ANIM)
EAL.save_loaded_asset(prof)

# 2) Blueprint
bp_path = DEST + "/BP_Dushman_Soqchi"
if EAL.does_asset_exist(bp_path):
    bp = EAL.load_asset(bp_path)
    log("BP_Dushman_Soqchi bor, yangilanmoqda")
else:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.BurgutEnemyBase)
    bp = AT.create_asset("BP_Dushman_Soqchi", DEST, unreal.Blueprint, factory)
    log("BP_Dushman_Soqchi yaratildi")

gen = unreal.BlueprintEditorLibrary.generated_class(bp)
cdo = unreal.get_default_object(gen)
cdo.set_editor_property("profile", prof)
cdo.set_editor_property("debug_show_awareness", True)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_loaded_asset(bp)

log("TAYYOR: " + DEST)
