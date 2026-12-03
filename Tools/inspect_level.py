# Burgut: Lvl_Norway ichida nima borligini Saved/inspect_level.txt ga yozadi.
import unreal
from collections import Counter
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
world = unreal.EditorLevelLibrary.get_editor_world()
lines = []
ws = world.get_world_settings()
gm = ws.get_editor_property("default_game_mode")
lines.append("WorldSettings GameMode override: %s" % (gm.get_name() if gm else "yo'q"))
bp = unreal.EditorAssetLibrary.load_asset("/Game/Burgut/NorwayEnvironment/BP_NorwayGameMode")
if bp:
    gen = bp.generated_class()
    lines.append("BP_NorwayGameMode parent: %s" % unreal.SystemLibrary.get_class_display_name(gen))
    try:
        cdo = unreal.get_default_object(gen)
        lines.append("  parent chain: %s" % [c.get_name() for c in [type(cdo)]])
    except Exception as e:
        lines.append("  cdo err %s" % e)
actors = unreal.EditorLevelLibrary.get_all_level_actors()
cnt = Counter(a.get_class().get_name() for a in actors)
lines.append("Aktorlar soni: %d" % len(actors))
for k, v in cnt.most_common(40):
    lines.append("  %s: %d" % (k, v))
lines.append("--- nomli aktorlar (StaticMeshActor bo'lmaganlar va 'Outpost/HQ/Base' nomlilar):")
for a in actors:
    cls = a.get_class().get_name()
    label = a.get_actor_label()
    loc = a.get_actor_location()
    if cls not in ("StaticMeshActor",) or any(k in label for k in ["HQ", "Outpost", "Base", "Building", "Tower", "Helipad", "Fence", "Start", "Player"]):
        o, e = a.get_actor_bounds(False)
        lines.append("  %-40s %-28s loc=(%.0f,%.0f,%.0f) ext=(%.0f,%.0f,%.0f)" % (label[:40], cls[:28], loc.x, loc.y, loc.z, e.x, e.y, e.z))
with open(unreal.Paths.project_saved_dir() + "inspect_level.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
