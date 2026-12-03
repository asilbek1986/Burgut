# Burgut: baland beton perimetr devori va sim to'rni yoqadi.
# - Burgut_Base (BurgutGreybox) ko'rinadigan qilinadi, lekin faqat perimetri (bShowOnlyPerimeter).
# - Eski past to'siq Norway_Perimeter_Wire yashiriladi va to'qnashuvi o'chiriladi (o'chirilmaydi, qaytarish mumkin).
# - Daraja saqlanadi. Eski holati: Docs/Zaxira_2026-12-03_kech/Lvl_Norway.umap
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
out = []
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    lab = a.get_actor_label()
    if a.get_class().get_name() == "BurgutGreybox":
        a.set_editor_property("show_only_perimeter", True)
        # Norway_Perimeter_Wire chegaralariga mos (mahalliy metrlarda).
        a.set_editor_property("perimeter_north_m", 54.5)
        a.set_editor_property("perimeter_south_m", 52.9)
        a.set_editor_property("perimeter_half_width_m", 76.8)
        a.set_editor_property("north_gate_width_m", 14.0)
        a.set_actor_hidden_in_game(False)
        a.set_editor_property("hidden", False)
        a.rerun_construction_scripts() if hasattr(a, "rerun_construction_scripts") else None
        out.append("base on: " + lab)
    elif lab.startswith("Norway_Perimeter"):
        a.set_actor_hidden_in_game(True)
        a.set_is_temporarily_hidden_in_editor(True)
        a.set_actor_enable_collision(False)
        a.set_editor_property("hidden", True)
        out.append("hidden: " + lab)
unreal.EditorLoadingAndSavingUtils.save_current_level()
open(unreal.Paths.project_saved_dir() + "perimeter_wall.txt", "w").write("\n".join(out))
