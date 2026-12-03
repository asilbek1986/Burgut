# Burgut: Lvl_Norway ni yuklab, bezash komponentlarini sanaydi (Saved/check_level.txt).
import unreal
world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/Lvl_Norway")
lines = []
spawned = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.BurgutGreybox, unreal.Vector(0, 0, 0))
lines.append("Sinov uchun Greybox yaratildi: %s" % (spawned is not None))
for actor in unreal.EditorLevelLibrary.get_all_level_actors():
    if "Greybox" in actor.get_class().get_name():
        ism = actor.get_components_by_class(unreal.InstancedStaticMeshComponent)
        sk = actor.get_components_by_class(unreal.SkeletalMeshComponent)
        total = 0
        for c in ism:
            n = c.get_instance_count()
            total += n
            lines.append("%s: %d" % (c.get_name(), n))
        lines.append("ISM komponentlar: %d, nusxalar: %d, qarag'aylar: %d" % (len(ism), total, len(sk)))
with open(unreal.Paths.project_saved_dir() + "check_level.txt", "w") as f:
    f.write("\n".join(lines) if lines else "Greybox topilmadi")
