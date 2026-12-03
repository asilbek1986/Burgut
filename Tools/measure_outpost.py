# Burgut: yangi darajadagi baza maydonchasining joyi, balandligi va yo'nalishini o'lchaydi.
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
world = unreal.EditorLevelLibrary.get_editor_world()
L = []
for a in unreal.EditorLevelLibrary.get_all_level_actors():
    lab = a.get_actor_label()
    if lab.startswith(("Norway_Outpost_asphalt", "Norway_Outpost_concrete", "Norway_Headquarters_dark", "Norway_Barracks_dark",
                       "Norway_Generator_dark", "Norway_CameraRoom_dark", "Norway_Garage_dark", "Norway_Warehouse_dark",
                       "Norway_WestTower_dark", "Norway_EastTower_dark", "Norway_Approach_Gravel", "Norway_Architecture_concrete")) or a.get_class().get_name() == "PlayerStart":
        o, e = a.get_actor_bounds(False)
        r = a.get_actor_rotation()
        L.append("%-32s center=(%.0f, %.0f, %.0f) ext=(%.0f, %.0f, %.0f) yaw=%.0f" % (lab[:32], o.x, o.y, o.z, e.x, e.y, e.z, r.yaw))
# Yer balandligi: tepadan pastga nur.
for x in range(-16000, -4000, 2000):
    row = []
    for y in range(-9000, 5000, 2000):
        hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, 20000), unreal.Vector(x, y, -5000),
                                                     unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
        if hit:
            t = hit.to_tuple()
            row.append("%5.0f" % t[4].z if len(t) > 4 else "?")
        else:
            row.append("  -  ")
    L.append("x=%6d: %s" % (x, " ".join(row)))
with open(unreal.Paths.project_saved_dir() + "measure_outpost.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(L))
