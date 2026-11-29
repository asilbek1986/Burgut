import unreal, json, os
from collections import Counter

OUT = os.path.join(unreal.Paths.project_saved_dir(), "burgut_mout.json")
res = {}

def floor_levels(path, cx_range=None, cy_range=None):
    """Most common heights of upward-facing horizontal triangles (floors/platforms)."""
    m = unreal.EditorAssetLibrary.load_asset(path)
    levels = Counter()
    n = m.get_num_sections(0)
    for s in range(n):
        try:
            data = unreal.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, s)
        except Exception as e:
            return {"err": str(e)}
        verts, tris = data[0], data[1]
        for i in range(0, len(tris), 3):
            a, b, c = verts[tris[i]], verts[tris[i + 1]], verts[tris[i + 2]]
            if abs(a.z - b.z) < 1 and abs(a.z - c.z) < 1:
                area = abs((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) / 2
                if area > 50:
                    levels[round(a.z / 10) * 10] += area
    return [[k, round(v)] for k, v in levels.most_common(12)]

for p in ["/Game/MOUT_Fabrication/Meshes/" + x for x in []]:
    pass

# find full paths for meshes by name
want = ["SM_GuardTower_01", "SM_Guardtower_02", "SM_MobileRadar_01", "SM_RadioTower_02", "SM_Hangar"]
paths = {}
for a in unreal.EditorAssetLibrary.list_assets("/Game/MOUT_Fabrication", recursive=True):
    n = a.split(".")[-1]
    if n in want:
        paths[n] = a.split(".")[0]
res["paths"] = paths
for n, p in paths.items():
    try:
        res["floors_" + n] = floor_levels(p)
        b = unreal.EditorAssetLibrary.load_asset(p).get_bounding_box()
        res["bbox_" + n] = [b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z]
    except Exception as e:
        res["floors_" + n] = str(e)

# building blueprints: spawn into an editor world to measure
try:
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    res["world"] = str(world)
except Exception as e:
    world = None
    res["world_err"] = str(e)

bps = {}
for a in unreal.EditorAssetLibrary.list_assets("/Game/MOUT_Fabrication/Blueprints", recursive=True):
    n = a.split(".")[-1]
    if n.startswith("BP_MoutFab") or n.startswith("BP_Gate") or n.startswith("BP_Hangar") or n.startswith("BP_MetalDoor"):
        bps[n] = a.split(".")[0]
res["bp_bounds"] = {}
if world:
    for n, p in sorted(bps.items()):
        try:
            cls = unreal.EditorAssetLibrary.load_blueprint_class(p)
            actor = unreal.EditorLevelLibrary.spawn_actor_from_class(cls, unreal.Vector(0, 0, 0))
            origin, ext = actor.get_actor_bounds(False)
            comps = actor.get_components_by_class(unreal.StaticMeshComponent)
            res["bp_bounds"][n] = {"min": [origin.x - ext.x, origin.y - ext.y, origin.z - ext.z],
                                   "max": [origin.x + ext.x, origin.y + ext.y, origin.z + ext.z],
                                   "parts": len(comps)}
            actor.destroy_actor()
        except Exception as e:
            res["bp_bounds"][n] = str(e)

# materials useful for walls / ground
mats = []
for a in unreal.EditorAssetLibrary.list_assets("/Game/MOUT_Fabrication/Materials", recursive=True):
    n = a.split(".")[-1]
    if n.startswith("MI_") or n.startswith("M_"):
        mats.append(a.split(".")[0])
res["materials"] = mats

with open(OUT, "w") as f:
    json.dump(res, f, indent=1)
unreal.log("BURGUT_MOUT_DONE")
