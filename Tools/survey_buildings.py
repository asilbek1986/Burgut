# Burgut: Norvegiya binolarini aniq o'lchaydi (faqat o'qiydi, daraja SAQLANMAYDI).
# Natija: Saved/survey_buildings.json
#  - har bir Norway_* bino bo'lagi: chegarasi (dunyo va greybox metrlari), yashirinmi, to'qnashuvi, mesh, uchburchaklar
#  - har bir bino bo'yicha 1,2 m balandlikda kesim: sharq-g'arb va shimol-janub chiziqlarida devor sirtlari qayerda
#    (ichi bo'shmi, devor qalinligi, eshik/teshik bormi)
import json
import unreal

MAP = "/Game/Lvl_Norway"
BUILDINGS = ("Headquarters", "Barracks", "Generator", "CameraRoom", "Garage", "GarageDoor", "Warehouse",
             "WestTower", "EastTower", "Architecture", "Outpost", "InteriorLight", "CCTV", "CCTVBody",
             "CCTVFrame", "CCTVScreen", "FacadeFill", "Perimeter", "Approach", "EntryLantern", "OutpostLight")
SKIP = ("Norway_Rock", "Norway_Drift", "Norway_Forest", "Norway_Fjord", "Norway_Snow", "Norway_SnowRock",
        "Norway_Fractured", "Norway_Night", "Norway_Review")

unreal.EditorLoadingAndSavingUtils.load_map(MAP)
world = unreal.EditorLevelLibrary.get_editor_world()
actors = unreal.EditorLevelLibrary.get_all_level_actors()

base = None
for a in actors:
    if a.get_class().get_name() == "BurgutGreybox":
        base = a
        break
bt = base.get_actor_transform() if base else None


def to_local_m(v):
    if not bt:
        return None
    p = bt.inverse_transform_location(v)
    return [round(p.x / 100.0, 2), round(p.y / 100.0, 2), round(p.z / 100.0, 2)]


def vec(v):
    return [round(v.x, 1), round(v.y, 1), round(v.z, 1)]


out = {"base": None, "pieces": [], "sections": {}, "other": []}
if base:
    out["base"] = {"label": base.get_actor_label(), "loc": vec(base.get_actor_location()),
                   "yaw": round(base.get_actor_rotation().yaw, 2)}

groups = {}
for a in actors:
    lab = a.get_actor_label()
    if not lab.startswith("Norway_") or lab.startswith(SKIP):
        if a.get_class().get_name() in ("PlayerStart",):
            out["other"].append({"label": lab, "loc": vec(a.get_actor_location()), "local": to_local_m(a.get_actor_location())})
        continue
    key = lab[len("Norway_"):].split("_")[0]
    o, e = a.get_actor_bounds(False)
    info = {"label": lab, "group": key, "class": a.get_class().get_name(),
            "center": vec(o), "ext": vec(e),
            "local_min": to_local_m(o - e), "local_max": to_local_m(o + e),
            "hidden_game": a.is_hidden_ed() if False else bool(a.get_editor_property("hidden")),
            "collision": bool(a.get_actor_enable_collision())}
    comps = a.get_components_by_class(unreal.StaticMeshComponent)
    meshes = []
    for c in comps:
        m = c.get_editor_property("static_mesh")
        if m:
            tris = 0
            try:
                tris = m.get_num_triangles(0)
            except Exception:
                pass
            meshes.append({"mesh": m.get_path_name(), "tris": tris,
                           "coll": str(c.get_collision_enabled()), "profile": str(c.get_collision_profile_name())})
    info["meshes"] = meshes[:6]
    info["mesh_count"] = len(meshes)
    out["pieces"].append(info)
    groups.setdefault(key, []).append(a)

# Kesim uchun to'qnashuvni vaqtincha yoqamiz (daraja saqlanmaydi).
for key, lst in groups.items():
    for a in lst:
        a.set_actor_enable_collision(True)
        for c in a.get_components_by_class(unreal.StaticMeshComponent):
            c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
            c.set_collision_profile_name("BlockAll")


def hits_along(start, end, max_hits=40):
    """Chiziq bo'ylab barcha sirtlar (complex trace, har urishdan keyin 2 sm oldinga)."""
    res = []
    d = end - start
    length = d.length()
    if length < 1:
        return res
    dirv = d / length
    cur = start
    for _ in range(max_hits):
        hit = unreal.SystemLibrary.line_trace_single(world, cur, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
                                                     True, [], unreal.DrawDebugTrace.NONE, True)
        if not hit:
            break
        t = hit.to_tuple()
        loc = t[4]
        actor = t[9] if len(t) > 9 else None
        lab = actor.get_actor_label() if actor else "?"
        dist = (loc - start).length()
        res.append([round(dist / 100.0, 2), lab[:40]])
        cur = loc + dirv * 2.0
        if (cur - start).length() >= length:
            break
    return res


for key in ("Headquarters", "Barracks", "Generator", "CameraRoom", "Garage", "Warehouse", "WestTower", "EastTower"):
    lst = groups.get(key)
    if not lst:
        continue
    mn = None
    mx = None
    for a in lst:
        o, e = a.get_actor_bounds(False)
        lo, hi = o - e, o + e
        mn = lo if mn is None else unreal.Vector(min(mn.x, lo.x), min(mn.y, lo.y), min(mn.z, lo.z))
        mx = hi if mx is None else unreal.Vector(max(mx.x, hi.x), max(mx.y, hi.y), max(mx.z, hi.z))
    c = (mn + mx) / 2.0
    sec = {"min": vec(mn), "max": vec(mx), "local_min": to_local_m(mn), "local_max": to_local_m(mx), "rows": []}
    for hz in (120.0, 250.0):
        z = mn.z + hz
        for frac in (0.25, 0.5, 0.75):
            y = mn.y + (mx.y - mn.y) * frac
            s = unreal.Vector(mn.x - 300, y, z)
            e = unreal.Vector(mx.x + 300, y, z)
            sec["rows"].append({"axis": "X+", "h": hz / 100, "at_y": round(y), "from": vec(s), "hits": hits_along(s, e)})
            sec["rows"].append({"axis": "X-", "h": hz / 100, "at_y": round(y), "from": vec(e), "hits": hits_along(e, s)})
            x = mn.x + (mx.x - mn.x) * frac
            s = unreal.Vector(x, mn.y - 300, z)
            e = unreal.Vector(x, mx.y + 300, z)
            sec["rows"].append({"axis": "Y+", "h": hz / 100, "at_x": round(x), "from": vec(s), "hits": hits_along(s, e)})
            sec["rows"].append({"axis": "Y-", "h": hz / 100, "at_x": round(x), "from": vec(e), "hits": hits_along(e, s)})
    out["sections"][key] = sec

path = unreal.Paths.project_saved_dir() + "survey_buildings.json"
with open(path, "w", encoding="utf-8") as f:
    json.dump(out, f, ensure_ascii=False, indent=1)
unreal.log("SURVEY_DONE " + path)
