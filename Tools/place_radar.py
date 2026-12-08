# Burgut: Lvl_Norway ga radar postini (BurgutRadar) qo'yadi - bazaning fyord tomonidagi tekis joyda
# (dunyo 25 m, -5 m; baza devoridan ~50 m). Keyin o'rmonni qayta ekadi (radar atrofi ochiq qolsin) va saqlaydi.
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
forest = None
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    cn = a.get_class().get_name()
    if cn == "BurgutRadar":
        unreal.EditorLevelLibrary.destroy_actor(a)
    elif cn == "BurgutForest":
        forest = a
radar = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.BurgutRadar, unreal.Vector(2500, -500, 2600), unreal.Rotator(0, 0, 0))
radar.set_actor_label("Burgut_Radar")
n = len(radar.get_components_by_class(unreal.StaticMeshComponent))
if forest:
    forest.set_editor_property("seed", forest.get_editor_property("seed"))   # qayta ekish
unreal.log("BURGUT_RADAR_PLACED parts=%d" % n)
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
