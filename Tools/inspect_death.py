import unreal, json, os
OUT = os.path.join(unreal.Paths.project_saved_dir(), "burgut_death.json")
AP = unreal.AnimPoseExtensions
res = {}
opts = unreal.AnimPoseEvaluationOptions()
for name in ["MM_Death_Front_01", "MM_Death_Front_02", "MM_Death_Front_03", "MM_Death_Back_01", "MM_Death_Left_01", "MM_Death_Right_01"]:
    a = unreal.EditorAssetLibrary.load_asset("/Game/Characters/Mannequins/Anims/Death/" + name)
    d = {"len": a.get_play_length()}
    for prop in ["enable_root_motion", "force_root_lock", "root_motion_root_lock", "additive_anim_type", "rate_scale"]:
        try:
            d[prop] = str(a.get_editor_property(prop))
        except Exception as e:
            d[prop] = "?"
    frames = []
    for f in [0.0, 0.25, 0.5, 0.75, 0.999]:
        p = AP.get_anim_pose_at_time(a, a.get_play_length() * f, opts)
        r = AP.get_bone_pose(p, "root", unreal.AnimPoseSpaces.WORLD).translation
        pe = AP.get_bone_pose(p, "pelvis", unreal.AnimPoseSpaces.WORLD).translation
        h = AP.get_bone_pose(p, "head", unreal.AnimPoseSpaces.WORLD).translation
        frames.append({"t": f, "root": [round(r.x), round(r.y), round(r.z)], "pelvis": [round(pe.x), round(pe.y), round(pe.z)], "head": [round(h.x), round(h.y), round(h.z)]})
    d["frames"] = frames
    res[name] = d
with open(OUT, "w") as fh:
    json.dump(res, fh, indent=1)
unreal.log("BURGUT_DEATH_DONE")
