# Burgut: muharrirda devor va sim to'rni uch nuqtadan suratga oladi -> Saved/Screenshots/WindowsEditor/fence_*.png
import unreal
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
import time as _t
_tag = _t.strftime("%H%M%S")
views = [
    ("fence_air_" + _tag, unreal.Vector(-10500, -12580, 9700), unreal.Rotator(roll=0, pitch=-40, yaw=90)),
    ("fence_outside_" + _tag, unreal.Vector(-9500, -8580, 2900), unreal.Rotator(roll=0, pitch=10, yaw=90)),
]
sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
cams = []
for name, loc, rot in views:
    cam = sub.spawn_actor_from_class(unreal.CameraActor, loc, rot, transient=True)
    cams.append((name, cam))
import time
state = {"i": 0, "next": time.time() + 40.0, "ticks": 0}
def tick(dt):
    state["ticks"] += 1
    if time.time() < state["next"] or state["ticks"] < 300:
        return
    if state["i"] < len(cams):
        name, cam = cams[state["i"]]
        unreal.AutomationLibrary.take_high_res_screenshot(1280, 720, name + ".png", cam)
        state["i"] += 1
        state["next"] = time.time() + 10.0
        state["ticks"] = 150
        return
    unreal.log("BURGUT_SHOTS_DONE")
    unreal.SystemLibrary.quit_editor()
unreal.register_slate_post_tick_callback(tick)
