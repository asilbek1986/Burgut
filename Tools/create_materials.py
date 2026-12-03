# Burgut: MOUT devor va pol teksturalaridan oddiy materiallar yasaydi.
# Sabab: MOUT asl materiallari Substance (.sbsar) ga bog'liq, UE 5.8 ularni ochmaydi
# va devorlar kulrang to'r (WorldGrid) bo'lib ko'rinadi.
import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
DEST = "/Game/Burgut/Materials"
T = "/Game/MOUT_Fabrication/Materials/TilingMaterials/"

SETS = {
    "M_Burgut_BreezeBlock": T + "M_BreezeBlock_SBSAR/ConcreteVariant/BreezeBlock_INST1_",
    "M_Burgut_Concrete": T + "M_Concrete_SBSAR/Concrete1_INST_",
}


def sampler_for(tex):
    cs = tex.get_editor_property("compression_settings")
    srgb = tex.get_editor_property("srgb")
    if cs == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if cs in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
    if cs == unreal.TextureCompressionSettings.TC_MASKS:
        return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR


def sample(mat, tex_path, y):
    tex = EAL.load_asset(tex_path)
    if not tex:
        unreal.log_warning("Burgut: tekstura topilmadi " + tex_path)
        return None
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, y)
    node.set_editor_property("texture", tex)
    node.set_editor_property("sampler_type", sampler_for(tex))
    return node


for name, prefix in SETS.items():
    path = DEST + "/" + name
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mat = AT.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())

    base = sample(mat, prefix + "basecolor", -300)
    normal = sample(mat, prefix + "normal", 0)
    rough = sample(mat, prefix + "roughness", 300)
    ao = sample(mat, prefix + "ambientocclusion", 600)

    if base:
        MEL.connect_material_property(base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    if normal:
        MEL.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    if rough:
        MEL.connect_material_property(rough, "R", unreal.MaterialProperty.MP_ROUGHNESS)
    if ao:
        MEL.connect_material_property(ao, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)

    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    unreal.log("Burgut: material yasaldi " + path)
