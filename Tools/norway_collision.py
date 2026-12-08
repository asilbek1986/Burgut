# Burgut: ko'rinadigan Norvegiya binolariga to'qnashuv beradi va baland minoralarni ko'rsatadi.
# - Daraja (Lvl_Norway) saqlanadi; zaxira nusxa oldindan Docs/Zaxira_2026-12-09/ ga olingan.
# - Natija: Saved/norway_collision.txt (nima o'zgardi + tekshiruv nurlari)
import unreal

MAP = "/Game/Lvl_Norway"
GROUPS = ("Headquarters_", "Barracks_", "Generator_", "CameraRoom_", "Garage_", "GarageDoor_", "Warehouse_",
          "WestTower_", "EastTower_", "EntranceSteps_", "Table_")
SKIP_SUFFIX = ("_lamp", "_amber")
SHOW = ("Norway_WestTower_", "Norway_EastTower_", "Norway_Table_")

unreal.EditorLoadingAndSavingUtils.load_map(MAP)
world = unreal.EditorLevelLibrary.get_editor_world()
log = []

for a in unreal.EditorLevelLibrary.get_all_level_actors():
    lab = a.get_actor_label()
    if not lab.startswith("Norway_"):
        continue
    rest = lab[len("Norway_"):]
    if not rest.startswith(GROUPS) or lab.endswith(SKIP_SUFFIX):
        continue
    if lab.startswith(SHOW):
        a.set_actor_hidden_in_game(False)
        a.set_is_temporarily_hidden_in_editor(False)
        a.set_editor_property("hidden", False)
    a.set_actor_enable_collision(True)
    n = 0
    for c in a.get_components_by_class(unreal.PrimitiveComponent):
        if isinstance(c, unreal.DynamicMeshComponent):
            done = False
            for fn in ("set_complex_as_simple_collision_enabled",):
                if hasattr(c, fn):
                    try:
                        getattr(c, fn)(True, True)
                        done = True
                    except Exception as e:
                        log.append("  ! %s %s: %s" % (lab, fn, e))
            if not done:
                for prop, val in (("enable_complex_collision", True),
                                  ("collision_type", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)):
                    try:
                        c.set_editor_property(prop, val)
                    except Exception as e:
                        log.append("  ! %s %s: %s" % (lab, prop, e))
        c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
        c.set_collision_profile_name("BlockAll")
        n += 1
    log.append("ON  %-40s comps=%d" % (lab, n))

unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
log.append("SAVED " + MAP)

# Tekshiruv: kazarma va bosh bino orqali nurlar (endi to'qnashuvni majburlamasdan).
def trace(s, e):
    hit = unreal.SystemLibrary.line_trace_single(world, s, e, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [],
                                                 unreal.DrawDebugTrace.NONE, True)
    if not hit:
        return "yo'q"
    t = hit.to_tuple()
    act = t[9] if len(t) > 9 else None
    return "%.1f m %s" % ((t[4] - s).length() / 100.0, act.get_actor_label() if act else "?")

z = 2700 + 150
log.append("TEST kazarma g'arbdan: " + trace(unreal.Vector(-3000, -2584, z), unreal.Vector(-6150, -2584, z)))
log.append("TEST kazarma janubdan (eshik orqali): " + trace(unreal.Vector(-6150, -3500, z), unreal.Vector(-6150, -2484, z)))
log.append("TEST bosh bino janubdan (deraza qatori): " + trace(unreal.Vector(-9000, -1000, z + 300), unreal.Vector(-9000, 600, z + 300)))
log.append("TEST minora kabinasi: " + trace(unreal.Vector(-3750, 1050, 2700 + 2000), unreal.Vector(-3750, 1050, 2700)))

with open(unreal.Paths.project_saved_dir() + "norway_collision.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(log))
unreal.log("NORWAY_COLLISION_DONE")
