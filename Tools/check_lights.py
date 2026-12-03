import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
lines = []
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    cls = a.get_class().get_name()
    if any(k in cls for k in ["Light", "Sky", "Fog", "PostProcess", "Cloud", "Atmosphere", "Exponential"]):
        info = cls + " " + a.get_actor_label()
        for c in a.get_components_by_class(unreal.LightComponentBase):
            info += " | intensity=%.2f" % c.get_editor_property("intensity")
        lines.append(info)
with open(unreal.Paths.project_saved_dir() + "check_lights.txt", "w") as f:
    f.write("\n".join(lines))
