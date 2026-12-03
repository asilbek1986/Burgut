# Burgut: BurgutGreybox yashirilganmi va darajadagi boshqa baza aktyorlari -> Saved/check_hidden.txt
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
out = []
labels = {}
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    lab = a.get_actor_label()
    if a.get_class().get_name() == "BurgutGreybox":
        out.append("GREYBOX %s hidden=%s hiddenEd=%s tags=%s" % (lab, a.get_editor_property("hidden"), a.is_hidden_ed(), a.tags))
        for prop in ["b_real_models", "b_use_level_environment", "b_spawn_guards"]:
            try: out.append("  %s=%s" % (prop, a.get_editor_property(prop)))
            except Exception as e: out.append("  %s ? %s" % (prop, e))
    pref = lab.split("_")[0] + "_" + (lab.split("_")[1] if "_" in lab else "")
    labels[pref] = labels.get(pref, 0) + (0 if a.get_editor_property("hidden") else 1)
for k in sorted(labels):
    if labels[k]: out.append("VISIBLE %s x%d" % (k, labels[k]))
open(unreal.Paths.project_saved_dir() + "check_hidden.txt", "w").write("\n".join(out))
