# Burgut: perimetr devori va sim to'r komponentlarining joyi va o'lchami -> Saved/check_fence.txt
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
out = []
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    if a.get_class().get_name() != "BurgutGreybox":
        continue
    try:
        a.rerun_construction_scripts()
    except Exception as e:
        out.append("rerun: " + str(e))
    out.append("ACTOR %s loc=%s rot=%s" % (a.get_name(), a.get_actor_location(), a.get_actor_rotation()))
    for c in a.get_components_by_class(unreal.SceneComponent):
        n = c.get_name()
        if n.startswith(("Fence_", "Culvert_Top", "WireNet", "Dress_SM_zjt", "Dress_")):
            loc = c.get_world_location(); sc = c.get_world_scale()
            extra = ""
            if isinstance(c, unreal.InstancedStaticMeshComponent):
                n_i = c.get_instance_count()
                sm = c.get_editor_property("static_mesh")
                extra = " inst=%d mesh=%s" % (n_i, sm.get_name() if sm else None)
                if n_i:
                    t = c.get_instance_transform(0, True)
                    extra += " first=%s scale=%s" % (t.translation, t.scale3d)
            out.append("%s visible=%s hiddenInGame=%s loc=%s scale=%s%s" % (n, c.is_visible(), c.get_editor_property("hidden_in_game"), loc, sc, extra))
open(unreal.Paths.project_saved_dir() + "check_fence.txt", "w").write("\n".join(out))
