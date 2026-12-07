"""Finds floor points under the Metro showcase cameras (candidate player/enemy spots)."""
import unreal

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level("/Game/ModularSubwayTunnels/Scenes/Metro")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()


def trace(start, end):
    hit = unreal.SystemLibrary.line_trace_single(
        world, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
        False, [], unreal.DrawDebugTrace.NONE, True)
    if hit is None:
        return None
    t = hit.to_tuple()
    return t[4] if t[0] else None  # impact point


for a in actors:
    if a.get_class().get_name() != "CineCameraActor":
        continue
    loc = a.get_actor_location()
    floor = trace(loc, loc - unreal.Vector(0, 0, 1500))
    ceil = trace(loc, loc + unreal.Vector(0, 0, 1500))
    unreal.log("DEFENSE_PROBE %s cam=(%d,%d,%d) floor=%s ceil=%s" % (
        a.get_actor_label(), loc.x, loc.y, loc.z,
        "(%d,%d,%d)" % (floor.x, floor.y, floor.z) if floor else None,
        "%d" % ceil.z if ceil else None))
