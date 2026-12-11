# Mixamo FBX animatsiyasini (Without Skin) SwatGuy skeletiga import qilish.
import unreal, os
SRC = r"E:\Unreal Engine\Burgut\Burgut\Mixamo"
DST = "/Game/Burgut_Assets/Characters/SwatGuy/Animations"
skel = unreal.load_asset("/Game/Burgut_Assets/Characters/SwatGuy/SK_SwatGuy_Skeleton")
print("BURGUT_IMPORT skeleton", skel)
tasks = []
for f in os.listdir(SRC):
    if not f.lower().endswith(".fbx"):
        continue
    t = unreal.AssetImportTask()
    t.filename = os.path.join(SRC, f)
    t.destination_path = DST
    t.destination_name = "A_" + os.path.splitext(f)[0].replace(" ", "_").lower()
    t.automated = True
    t.replace_existing = True
    t.save = True
    o = unreal.FbxImportUI()
    o.import_mesh = False
    o.import_animations = True
    o.import_as_skeletal = True
    o.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
    o.skeleton = skel
    o.anim_sequence_import_data.set_editor_property("import_translation", unreal.Vector(0, 0, 0))
    o.anim_sequence_import_data.set_editor_property("remove_redundant_keys", False)
    t.options = o
    tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    print("BURGUT_IMPORT", t.filename, "->", list(t.imported_object_paths))
