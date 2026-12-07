"""Prints a summary of a level: actor counts by class, bounds, and gameplay actors.
Usage: -run=pythonscript -script="InspectMap.py /Game/Path/MapName"
"""
import sys
import collections
import unreal

map_path = sys.argv[-1] if len(sys.argv) > 1 and sys.argv[-1].startswith("/Game") else "/Game/ModularSubwayTunnels/Scenes/Metro"
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(map_path)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()

counts = collections.Counter(a.get_class().get_name() for a in actors)
unreal.log(" ".join(str(x) for x in ("DEFENSE_INSPECT map", map_path, "actors", len(actors))))
for name, n in counts.most_common(40):
    unreal.log(" ".join(str(x) for x in ("DEFENSE_INSPECT class", n, name)))
lo = [1e18] * 3
hi = [-1e18] * 3
for a in actors:
    if isinstance(a, unreal.StaticMeshActor):
        origin, extent = a.get_actor_bounds(False)
        for i, k in enumerate("xyz"):
            lo[i] = min(lo[i], getattr(origin, k) - getattr(extent, k))
            hi[i] = max(hi[i], getattr(origin, k) + getattr(extent, k))
unreal.log(" ".join(str(x) for x in ("DEFENSE_INSPECT bounds", [round(v) for v in lo], [round(v) for v in hi])))
for a in actors:
    cls = a.get_class().get_name()
    if cls in ("PlayerStart", "NavMeshBoundsVolume", "DirectionalLight", "SkyLight", "PostProcessVolume", "WorldSettings", "CameraActor"):
        unreal.log(" ".join(str(x) for x in ("DEFENSE_INSPECT actor", cls, a.get_actor_label(), a.get_actor_location(), a.get_actor_scale3d())))
ws = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings()
gm = ws.get_editor_property("default_game_mode")
unreal.log(" ".join(str(x) for x in ("DEFENSE_INSPECT gamemode_override", gm.get_name() if gm else None)))