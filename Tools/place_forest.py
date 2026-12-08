# Burgut: Lvl_Norway ga qarag'ayzor (BurgutForest) qo'yadi yoki qayta ekadi, darajani saqlaydi.
# Eski holati: Docs/Zaxira_2026-12-04_orrmon/Lvl_Norway.umap
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
actors = unreal.EditorLevelLibrary.get_all_level_actors()
terrain = None
for a in actors:
    if a.get_actor_label() == "Norway_Terrain":
        terrain = a
    if a.get_class().get_name() == "BurgutForest":
        unreal.EditorLevelLibrary.destroy_actor(a)

forest = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.BurgutForest, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
forest.set_actor_label("Burgut_Forest")
forest.set_editor_property("terrain_actor", terrain)   # o'zgarish OnConstruction ni qayta ishga tushiradi
forest.rerun_construction_scripts() if hasattr(forest, "rerun_construction_scripts") else None
n = forest.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
total = sum(c.get_instance_count() for c in n)
unreal.log("BURGUT_FOREST_PLACED comps=%d inst=%d big=%d mid=%d small=%d" % (len(n), total,
    forest.get_editor_property("placed_big"), forest.get_editor_property("placed_mid"), forest.get_editor_property("placed_small")))
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
