import unreal, json, os

OUT = os.path.join(unreal.Paths.project_saved_dir(), "burgut_inspect.json")
res = {}

def box_info(b):
    return {"min": [b.min.x, b.min.y, b.min.z], "max": [b.max.x, b.max.y, b.max.z]}

static = [
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA74U/SM_KA74U_X",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA74U/SM_KA74U_Mag_X",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/Ka47/SM_KA47_X",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/M9_Knife/SM_M9_Knife_X",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/M9_Knife/SM_M9_Knife",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67_X",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/G67_Grenade/SM_G67_Thrown",
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/Accessories/SM_Suppressor5",
    "/Game/M1911/Meshes/NonRigged_M1911",
    "/Game/M1911/Meshes/NonRigged_M1911_Magazine",
]
skeletal = [
    "/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA74U/SK_KA74U_X",
    "/Game/M1911/Meshes/SkeletalMesh/Rigged_M1911",
]

def scan_static(p):
    a = unreal.EditorAssetLibrary.load_asset(p)
    if not a:
        return {"error": "not found"}
    d = {"bbox": box_info(a.get_bounding_box())}
    try:
        d["sockets"] = []
        for s in a.get_editor_property("sockets"):
            loc = s.get_editor_property("relative_location")
            d["sockets"].append([str(s.get_editor_property("socket_name")), loc.x, loc.y, loc.z])
    except Exception as e:
        d["sock_err"] = str(e)
    try:
        d["materials"] = len(a.get_editor_property("static_materials"))
    except Exception:
        pass
    return d

for p in static:
    try:
        res[p] = scan_static(p)
    except Exception as e:
        res[p] = {"error": str(e)}

for p in skeletal:
    try:
        a = unreal.EditorAssetLibrary.load_asset(p)
        d = {}
        bb = a.get_bounds()
        d["origin"] = [bb.origin.x, bb.origin.y, bb.origin.z]
        d["extent"] = [bb.box_extent.x, bb.box_extent.y, bb.box_extent.z]
        try:
            pose = unreal.AnimPoseExtensions.get_reference_pose(a.skeleton)
            bones = {}
            for n in unreal.AnimPoseExtensions.get_bone_names(pose):
                t = unreal.AnimPoseExtensions.get_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD)
                l = t.translation
                bones[str(n)] = [round(l.x, 2), round(l.y, 2), round(l.z, 2)]
            d["bones"] = bones
        except Exception as e:
            d["bone_err"] = str(e)
        res[p] = d
    except Exception as e:
        res[p] = {"error": str(e)}

# environment candidates: every static mesh in MOUT Meshes folder
env = {}
for p in unreal.EditorAssetLibrary.list_assets("/Game/MOUT_Fabrication/Meshes", recursive=True):
    try:
        data = unreal.EditorAssetLibrary.find_asset_data(p)
        if str(data.asset_class_path.asset_name) != "StaticMesh":
            continue
        a = data.get_asset()
        b = a.get_bounding_box()
        env[p.split(".")[0]] = [round(b.min.x), round(b.min.y), round(b.min.z), round(b.max.x), round(b.max.y), round(b.max.z)]
    except Exception as e:
        env[p] = str(e)
res["env"] = env

# building blueprints: spawn-free bounds via generated class CDO is unreliable; record names only
res["bp"] = [p.split(".")[0] for p in unreal.EditorAssetLibrary.list_assets("/Game/MOUT_Fabrication/Blueprints", recursive=True)]

with open(OUT, "w") as f:
    json.dump(res, f, indent=1)
unreal.log("BURGUT_INSPECT_DONE " + OUT)
