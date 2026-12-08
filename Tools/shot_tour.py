# Burgut: muharrirda bir nechta nuqtadan suratga oladi -> Saved/Screenshots/WindowsEditor/tour_*.png
# Ishga tushirish: UnrealEditor.exe Burgut.uproject -BurgutTour   (init_unreal.py shu skriptni chaqiradi)
import unreal, time
unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
_tag = time.strftime("%H%M%S")
def R(p, y):
    return unreal.Rotator(roll=0, pitch=p, yaw=y)
views = [
    ("tour1_baza_havo", unreal.Vector(-10500, -36000, 14500), R(-27, 90)),
    ("tour2_vodiy", unreal.Vector(-40000, -75000, 42000), R(-30, 62)),
    ("tour3_evak_tepa", unreal.Vector(29000, 40000, 12000), R(-50, 90)),
    ("tour4_baza_jg", unreal.Vector(-21000, -11000, 6200), R(-22, 45)),
    ("tour5_baza_shs", unreal.Vector(0, 6000, 6200), R(-22, 225)),
    ("tour6_darvoza", unreal.Vector(-10500, -13500, 2950), R(-2, 90)),
]
sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
cams = []
for name, loc, rot in views:
    cam = sub.spawn_actor_from_class(unreal.CameraActor, loc, rot, transient=True)
    cam.camera_component.set_editor_property("field_of_view", 80.0)
    cams.append((name + "_" + _tag, cam))
state = {"i": 0, "next": time.time() + 60.0, "ticks": 0}
def tick(dt):
    state["ticks"] += 1
    if time.time() < state["next"] or state["ticks"] < 300:
        return
    if state["i"] < len(cams):
        name, cam = cams[state["i"]]
        unreal.AutomationLibrary.take_high_res_screenshot(1600, 900, name + ".png", cam)
        state["i"] += 1
        state["next"] = time.time() + 12.0
        state["ticks"] = 150
        return
    unreal.log("BURGUT_SHOTS_DONE")
    unreal.SystemLibrary.quit_editor()
unreal.register_slate_post_tick_callback(tick)
