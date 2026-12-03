# Burgut: Megascans va Megaplants teksturalarini 2K bilan cheklaydi (6 GB videokarta uchun).
# Asl 8K fayl o'chmaydi - kerak bo'lsa MaxTextureSize ni 0 qilib qaytarish mumkin.
import unreal

reg = unreal.AssetRegistryHelpers.get_asset_registry()
changed = 0
for root in ["/Game/Fab/Megascans", "/Game/Megaplant_Library"]:
    for ad in reg.get_assets_by_path(root, recursive=True):
        if str(ad.asset_class_path.asset_name) != "Texture2D":
            continue
        tex = unreal.EditorAssetLibrary.load_asset(str(ad.package_name))
        if tex and tex.get_editor_property("max_texture_size") != 2048:
            tex.set_editor_property("max_texture_size", 2048)
            unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)
            changed += 1
unreal.log("Burgut: 2K ga cheklangan teksturalar: %d" % changed)
