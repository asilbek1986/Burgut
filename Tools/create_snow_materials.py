# Burgut: Megascans qor yuzalaridan "world-aligned" (dunyo koordinatasi bo'yicha takrorlanuvchi)
# materiallar yasaydi. Ular yer va tepalik kublariga qo'yiladi: kub qanchalik katta bo'lmasin,
# qor teksturasi har 2,5 metrda takrorlanadi va cho'zilmaydi.
import unreal

AT = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
DEST = "/Game/Burgut/Materials"
S = "/Game/Fab/Megascans/Surfaces/"

SETS = {
    "M_Burgut_SnowFresh": (S + "Fresh_Windswept_Snow_uexjfdxn/Medium/uexjfdxn_tier_2/Textures/T_uexjfdxn_2K_", 300.0),
    "M_Burgut_SnowTrampled": (S + "Dirty_Trampled_Snow_ugclecsn/Medium/ugclecsn_tier_2/Textures/T_ugclecsn_2K_", 250.0),
}


def sampler_for(tex):
    cs = tex.get_editor_property("compression_settings")
    srgb = tex.get_editor_property("srgb")
    if cs == unreal.TextureCompressionSettings.TC_NORMALMAP:
        return unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    if cs == unreal.TextureCompressionSettings.TC_MASKS:
        return unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    if cs in (unreal.TextureCompressionSettings.TC_GRAYSCALE, unreal.TextureCompressionSettings.TC_ALPHA):
        return unreal.MaterialSamplerType.SAMPLERTYPE_GRAYSCALE if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE
    return unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR


for name, (prefix, tile_cm) in SETS.items():
    path = DEST + "/" + name
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mat = AT.create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())

    # UV = dunyo koordinatasi (X, Y) / plitka o'lchami.
    wpos = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1200, 0)
    mask = MEL.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -1000, 0)
    mask.set_editor_property("r", True)
    mask.set_editor_property("g", True)
    mask.set_editor_property("b", False)
    mask.set_editor_property("a", False)
    tile = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -1000, 150)
    tile.set_editor_property("r", tile_cm)
    div = MEL.create_material_expression(mat, unreal.MaterialExpressionDivide, -800, 0)
    MEL.connect_material_expressions(wpos, "", mask, "")
    MEL.connect_material_expressions(mask, "", div, "A")
    MEL.connect_material_expressions(tile, "", div, "B")

    y = -300
    nodes = {}
    for key in ["B", "N", "ORM"]:
        tex = EAL.load_asset(prefix + key)
        if not tex:
            unreal.log_warning("Burgut: tekstura topilmadi " + prefix + key)
            continue
        node = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -500, y)
        node.set_editor_property("texture", tex)
        node.set_editor_property("sampler_type", sampler_for(tex))
        MEL.connect_material_expressions(div, "", node, "UVs")
        nodes[key] = node
        y += 300

    if "B" in nodes:
        MEL.connect_material_property(nodes["B"], "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    if "N" in nodes:
        MEL.connect_material_property(nodes["N"], "RGB", unreal.MaterialProperty.MP_NORMAL)
    if "ORM" in nodes:
        MEL.connect_material_property(nodes["ORM"], "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
        MEL.connect_material_property(nodes["ORM"], "G", unreal.MaterialProperty.MP_ROUGHNESS)

    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    unreal.log("Burgut: qor materiali yasaldi " + path)
