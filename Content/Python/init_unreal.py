# Burgut: muharrir ishga tushganda faqat maxsus bayroq bilan sinov skriptini ishga tushiradi.
import unreal
if "-BurgutFenceShot" in unreal.SystemLibrary.get_command_line():
    import runpy
    runpy.run_path(unreal.Paths.project_dir() + "Tools/shot_fence.py")

if "-BurgutTour" in unreal.SystemLibrary.get_command_line():
    import runpy
    runpy.run_path(unreal.Paths.project_dir() + "Tools/shot_tour.py")

