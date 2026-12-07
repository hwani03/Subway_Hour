"""
Makes /Game/Maps/Subway: a copy of the ModularSubwayTunnels "Metro" scene set up
for Defense (player start, nav mesh volume, zombie spawn points). The original
pack map is left untouched. Re-running rebuilds the copy from Metro.

Floor heights below were measured in-game under the scene's showcase cameras
(run the game with -DefenseProbe to measure again).
"""
import unreal

SRC = "/Game/ModularSubwayTunnels/Scenes/Metro"
DST = "/Game/Maps/Subway"

eal = unreal.EditorAssetLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

if eal.does_asset_exist(DST):
    eal.delete_asset(DST)
if not eal.duplicate_asset(SRC, DST):
    raise RuntimeError("Could not copy " + SRC)
level_sub.load_level(DST)

# Player starts in the station hall near the origin.
PLAYER = (982, 65, -219)

# Measured floor points inside the tunnels (x, y, floor z).
SPAWNS = [
    (-329, -670, -128), (-350, 4708, -205), (-294, 8209, -191), (126, 6028, -216),
    (4300, 2887, -136), (4248, 7047, -191), (4041, -7928, -216), (7961, -2184, -250),
    (3688, -16538, -219), (5130, -13187, -191), (4611, -12126, -191), (4733, -16487, -216),
    (8091, -16861, -219), (10524, -16949, -219), (9531, -16861, -219), (11571, -16861, -281),
    (6803, -16572, -219), (4400, -6056, -190), (12610, -374, -192), (3892, -167, -219),
    (1332, -6011, -144), (1090, -5695, -121), (2334, -1819, -121), (3062, -4216, -524),
    (2636, -2692, -524), (2564, -6057, -208), (2051, 6051, -192), (0, -6357, -250),
]

ps = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(PLAYER[0], PLAYER[1], PLAYER[2] + 100))
ps.set_folder_path("Defense")

spawn_cls = unreal.load_class(None, "/Script/Defense.DefenseSpawnPoint")
for i, (x, y, z) in enumerate(SPAWNS):
    sp = actors.spawn_actor_from_class(spawn_cls, unreal.Vector(x, y, z + 20))
    sp.set_actor_label("ZombieSpawn_%02d" % i)
    sp.set_folder_path("Defense/Spawns")

# Nav mesh over the underground part only (surface is above z ~3400).
lo = (-600, -21000, -800)
hi = (13600, 8500, 900)
center = unreal.Vector((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2)
nav = actors.spawn_actor_from_class(unreal.NavMeshBoundsVolume, center)
nav.set_actor_scale3d(unreal.Vector((hi[0] - lo[0]) / 200.0, (hi[1] - lo[1]) / 200.0, (hi[2] - lo[2]) / 200.0))
nav.set_folder_path("Defense")

level_sub.save_current_level()
unreal.log("Defense: Subway map created at " + DST)
