import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
out = []
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    lab = a.get_actor_label()
    if lab.startswith(("Norway_Perimeter", "Norway_Approach", "Norway_Review")) or a.get_class().get_name() == "BurgutGreybox":
        o, e = a.get_actor_bounds(False)
        out.append("%s class=%s loc=%s rot=%s bounds_o=%s ext=%s" % (lab, a.get_class().get_name(), a.get_actor_location(), a.get_actor_rotation(), o, e))
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            sm = c.get_editor_property("static_mesh")
            n = c.get_instance_count() if isinstance(c, unreal.InstancedStaticMeshComponent) else 1
            if lab.startswith("Norway"):
                out.append("   comp %s mesh=%s inst=%d scale=%s" % (c.get_name(), sm.get_name() if sm else None, n, c.get_world_scale()))
open(unreal.Paths.project_saved_dir() + "check_perimeter.txt", "w").write("\n".join(out))
