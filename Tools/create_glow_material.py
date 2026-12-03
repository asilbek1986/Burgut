# Burgut: yonib turgan deraza uchun nur sochuvchi (emissive) material.
# Rang va kuchi C++ da har bir deraza guruhi uchun alohida beriladi.
import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
path = "/Game/Burgut/Materials/M_Burgut_WindowGlow"
if EAL.does_asset_exist(path):
    EAL.delete_asset(path)
mat = AT.create_asset("M_Burgut_WindowGlow", "/Game/Burgut/Materials", unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

color = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, 0)
color.set_editor_property("parameter_name", "Color")
color.set_editor_property("default_value", unreal.LinearColor(1.0, 0.72, 0.42, 1.0))
strength = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 200)
strength.set_editor_property("parameter_name", "Strength")
strength.set_editor_property("default_value", 6.0)
mul = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 100)
MEL.connect_material_expressions(color, "", mul, "A")
MEL.connect_material_expressions(strength, "", mul, "B")
MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

MEL.recompile_material(mat)
EAL.save_loaded_asset(mat)
unreal.log("Burgut: deraza materiali yasaldi")
