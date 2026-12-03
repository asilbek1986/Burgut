# Burgut: tayyor tog'-manzarali Lvl_Norway ga o'yin bazasini (BurgutGreybox) qo'yadi.
# - Baza markazi: manzaradagi tekis maydoncha (27 m balandlikda), shimol = dunyo +Y (yaw 90).
# - Manzaradagi bezak binolar yashiriladi va to'qnashuvi o'chiriladi (o'chirilmaydi, qaytarish mumkin).
# - Daraja saqlanadi. Eski holati: Docs/Zaxira_2026-12-03.
import unreal

MAP = "/Game/Lvl_Norway"
BASE_LOC = unreal.Vector(-10500.0, -2580.0, 2700.0)
BASE_YAW = 90.0
HIDE_PREFIXES = (
    "Norway_Outpost_", "Norway_Headquarters_", "Norway_Barracks_", "Norway_Generator_",
    "Norway_CameraRoom_", "Norway_Garage_", "Norway_Warehouse_", "Norway_WestTower_",
    "Norway_EastTower_", "Norway_Architecture_", "Norway_OutpostLight_", "Norway_EntryLantern_",
)

unreal.EditorLoadingAndSavingUtils.load_map(MAP)
actors = unreal.EditorLevelLibrary.get_all_level_actors()

# Eski bazalar bo'lsa, olib tashlaymiz (skript qayta ishlatilganda ikki baza bo'lmasin).
for a in actors:
    if a.get_class().get_name() == "BurgutGreybox":
        unreal.EditorLevelLibrary.destroy_actor(a)

hidden = 0
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    if a.get_actor_label().startswith(HIDE_PREFIXES):
        a.set_actor_hidden_in_game(True)
        a.set_is_temporarily_hidden_in_editor(True)
        a.set_actor_enable_collision(False)
        a.set_editor_property("hidden", True)
        hidden += 1

base = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.BurgutGreybox, BASE_LOC, unreal.Rotator(0.0, 0.0, BASE_YAW))
base.set_actor_label("Burgut_Base")
base.set_editor_property("use_level_environment", True)

unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("Burgut: baza qo'yildi %s, yashirilgan bezak aktorlar: %d" % (base.get_actor_location(), hidden))
