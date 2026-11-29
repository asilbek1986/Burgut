import unreal, json, os

OUT = os.path.join(unreal.Paths.project_saved_dir(), "burgut_rifle_pose.json")
res = {}
AP = unreal.AnimPoseExtensions

def tr(t):
    r = t.rotation.rotator()
    return {"loc": [t.translation.x, t.translation.y, t.translation.z],
            "rot": [r.pitch, r.yaw, r.roll],
            "quat": [t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w]}

mesh = unreal.EditorAssetLibrary.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
try:
    res["sockets"] = [str(mesh.get_socket_by_index(i).socket_name) for i in range(mesh.num_sockets())]
except Exception as e:
    res["sockets_err"] = str(e)

anims = {
    "idle": "/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS",
    "walk": "/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Fwd",
    "jog": "/Game/Characters/Mannequins/Anims/Rifle/Jog/MF_Rifle_Jog_Fwd",
}
opts = unreal.AnimPoseEvaluationOptions()
for key, path in anims.items():
    a = unreal.EditorAssetLibrary.load_asset(path)
    d = {"length": a.get_play_length()}
    try:
        d["rate_scale"] = a.get_editor_property("rate_scale")
    except Exception:
        pass
    try:
        pose = AP.get_anim_pose_at_time(a, 0.0, opts)
        for b in ["root", "pelvis", "hand_r", "hand_l", "head", "ik_hand_gun", "ik_hand_r", "ik_hand_l", "lowerarm_r"]:
            try:
                d[b] = tr(AP.get_bone_pose(pose, b, unreal.AnimPoseSpaces.WORLD))
            except Exception as e:
                d[b] = str(e)
        if key != "idle":
            p1 = AP.get_anim_pose_at_time(a, a.get_play_length() * 0.999, opts)
            d["root_end"] = tr(AP.get_bone_pose(p1, "root", unreal.AnimPoseSpaces.WORLD))
            d["pelvis_end"] = tr(AP.get_bone_pose(p1, "pelvis", unreal.AnimPoseSpaces.WORLD))
    except Exception as e:
        d["err"] = str(e)
    res[key] = d

mi = unreal.EditorAssetLibrary.load_asset("/Game/Characters/Mannequins/Materials/Manny/MI_Manny_01_New")
try:
    res["mi_vec"] = [str(p.parameter_info.name) for p in mi.get_editor_property("vector_parameter_values")]
    res["mi_scalar"] = [str(p.parameter_info.name) for p in mi.get_editor_property("scalar_parameter_values")]
    res["mi_tex"] = [str(p.parameter_info.name) for p in mi.get_editor_property("texture_parameter_values")]
    res["mi_parent"] = mi.get_editor_property("parent").get_path_name()
except Exception as e:
    res["mi_err"] = str(e)
try:
    res["mesh_mats"] = [m.material_interface.get_path_name() for m in mesh.get_editor_property("materials")]
except Exception as e:
    res["mats_err"] = str(e)
try:
    base = unreal.EditorAssetLibrary.load_asset("/Game/Characters/Mannequins/Materials/M_Mannequin")
    res["base_vec"] = [str(n) for n in unreal.MaterialEditingLibrary.get_vector_parameter_names(base)]
    res["base_scalar"] = [str(n) for n in unreal.MaterialEditingLibrary.get_scalar_parameter_names(base)]
except Exception as e:
    res["base_err"] = str(e)

with open(OUT, "w") as f:
    json.dump(res, f, indent=1)
unreal.log("BURGUT_POSE_DONE")
