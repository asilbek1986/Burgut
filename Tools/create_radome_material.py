# Burgut: radar gumbazi uchun oq material (M_Burgut_Radome): biroz xira oq, yengil yaltiroq.
import unreal
path = "/Game/Burgut/Materials"
name = "M_Burgut_Radome"
full = path + "/" + name
if unreal.EditorAssetLibrary.does_asset_exist(full):
    unreal.EditorAssetLibrary.delete_asset(full)
tools = unreal.AssetToolsHelpers.get_asset_tools()
mat = tools.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
mel = unreal.MaterialEditingLibrary
white = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -100)
white.set_editor_property("constant", unreal.LinearColor(0.78, 0.8, 0.82, 1.0))
mel.connect_material_property(white, "", unreal.MaterialProperty.MP_BASE_COLOR)
rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 50)
rough.set_editor_property("r", 0.45)
mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(full)
unreal.log("BURGUT_RADOME_MAT_OK")
