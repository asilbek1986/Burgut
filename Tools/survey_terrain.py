# Burgut: Lvl_Norway manzarasini o'rganadi -> Saved/survey_terrain.json
# (landshaft chegaralari, balandlik to'ri, qiyalik, daraxtlar, aktorlar ro'yxati). Hech narsa o'zgartirmaydi.
import unreal, json, math
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
world = unreal.EditorLevelLibrary.get_editor_world()
actors = unreal.EditorLevelLibrary.get_all_level_actors()
out = {"classes": {}, "landscapes": [], "trees": {}, "labels": []}
lmin = None; lmax = None
for a in actors:
    cn = a.get_class().get_name()
    out["classes"][cn] = out["classes"].get(cn, 0) + 1
    if a.get_actor_label() == "Norway_Terrain":
        o, e = a.get_actor_bounds(False)
        out["landscapes"].append({"label": a.get_actor_label(), "cls": cn, "o": [o.x, o.y, o.z], "e": [e.x, e.y, e.z]})
        mn = [o.x - e.x, o.y - e.y]; mx = [o.x + e.x, o.y + e.y]
        lmin = mn if lmin is None else [min(lmin[0], mn[0]), min(lmin[1], mn[1])]
        lmax = mx if lmax is None else [max(lmax[0], mx[0]), max(lmax[1], mx[1])]
    loc = a.get_actor_location()
    if cn not in ("Landscape", "LandscapeStreamingProxy"):
        o, e = a.get_actor_bounds(False)
        out["labels"].append([a.get_actor_label(), cn, round(loc.x), round(loc.y), round(loc.z), round(e.x), round(e.y), round(e.z), a.is_hidden_ed(), round(o.x), round(o.y), round(o.z)])
    for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
        sm = c.get_editor_property("static_mesh")
        if not sm:
            continue
        n = c.get_instance_count()
        key = a.get_actor_label() + "|" + sm.get_path_name()
        pts = []
        for i in range(0, n, max(1, n // 3000)):
            t = c.get_instance_transform(i, True)
            pts.append([round(t.translation.x), round(t.translation.y), round(t.translation.z), round(t.scale3d.z, 2)])
        out["trees"][key] = {"n": n, "pts": pts}
out["lmin"] = lmin; out["lmax"] = lmax
# Balandlik to'ri (100 x 100) - yuqoridan pastga nur.
grid = []
if lmin:
    N = 120
    for j in range(N):
        row = []
        for i in range(N):
            x = lmin[0] + (lmax[0] - lmin[0]) * (i + 0.5) / N
            y = lmin[1] + (lmax[1] - lmin[1]) * (j + 0.5) / N
            hit = unreal.SystemLibrary.line_trace_single(world, unreal.Vector(x, y, 300000), unreal.Vector(x, y, -300000),
                unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
            if hit:
                h = hit.to_tuple()
                vs = [v for v in h if isinstance(v, unreal.Vector)]
                ac = [v for v in h if isinstance(v, unreal.Actor)]
                row.append([round(vs[0].z), round(vs[2].z, 3), ac[0].get_actor_label() if ac else ""])
            else:
                row.append(None)
        grid.append(row)
out["grid"] = grid
with open(unreal.Paths.project_saved_dir() + "survey_terrain.json", "w") as f:
    json.dump(out, f)
unreal.log("BURGUT_SURVEY_DONE")


