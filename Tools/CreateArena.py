"""
Builds /Game/Maps/Arena: a walled test arena with cover, lighting, a nav mesh
volume, a player start and enemy spawn points.

Run (from PowerShell):
  & "C:\\Program Files\\Epic Games\\UE_5.7\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" `
    "$env:USERPROFILE\\Desktop\\Defense\\Defense.uproject" -run=pythonscript `
    -script="$env:USERPROFILE\\Desktop\\Defense\\Tools\\CreateArena.py" -unattended -nosplash

Re-running overwrites the map. When your own map is ready, set it as
Game Default Map in Project Settings > Maps & Modes and drop DefenseSpawnPoint
actors and a NavMeshBoundsVolume into it.
"""
import random
import unreal

MAP_PATH = "/Game/Maps/Arena"
MAT_DIR = "/Game/Maps/Materials"
HALF = 4000.0          # arena half size (80 m x 80 m)
WALL_H = 500.0

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
base_mat = unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")
grid_mat = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")


def make_mi(name, color):
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = asset_tools.create_asset(name, MAT_DIR, unreal.MaterialInstanceConstant,
                                      unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", base_mat)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        mi, "Color", unreal.LinearColor(*color, 1.0))
    eal.save_loaded_asset(mi)
    return mi


wall_mat = make_mi("MI_Wall", (0.18, 0.17, 0.16))
cover_mat = make_mi("MI_Cover", (0.45, 0.36, 0.24))
crate_mat = make_mi("MI_Crate", (0.22, 0.28, 0.20))

if eal.does_asset_exist(MAP_PATH):
    eal.delete_asset(MAP_PATH)
level_sub.new_level(MAP_PATH)


def box(label, center, size, material, folder="Geometry"):
    """size is in cm; the engine cube is 100 cm."""
    a = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*center))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
    smc = a.static_mesh_component
    smc.set_static_mesh(cube)
    smc.set_material(0, material)
    return a


# Floor (top surface at z = 0).
box("Floor", (0, 0, -50), (HALF * 2, HALF * 2, 100), grid_mat)

# Perimeter walls.
t = 100.0
box("Wall_N", (HALF + t / 2, 0, WALL_H / 2), (t, HALF * 2 + t * 2, WALL_H), wall_mat)
box("Wall_S", (-HALF - t / 2, 0, WALL_H / 2), (t, HALF * 2 + t * 2, WALL_H), wall_mat)
box("Wall_E", (0, HALF + t / 2, WALL_H / 2), (HALF * 2, t, WALL_H), wall_mat)
box("Wall_W", (0, -HALF - t / 2, WALL_H / 2), (HALF * 2, t, WALL_H), wall_mat)

# Cover, placed with a fixed seed so the layout is the same every run.
rng = random.Random(7)
placed = []
count = 0
while count < 38:
    x = rng.uniform(-HALF + 400, HALF - 400)
    y = rng.uniform(-HALF + 400, HALF - 400)
    if abs(x) < 900 and abs(y) < 600:
        continue  # keep the spawn area open
    if any((x - px) ** 2 + (y - py) ** 2 < 450 ** 2 for px, py in placed):
        continue
    placed.append((x, y))
    kind = rng.random()
    yaw = rng.choice([0, 0, 90, 45])
    if kind < 0.45:      # low wall: crouch cover
        a = box(f"Cover_Low_{count}", (x, y, 55), (rng.uniform(300, 600), 60, 110), cover_mat, "Cover")
    elif kind < 0.8:     # tall wall: full cover
        a = box(f"Cover_Tall_{count}", (x, y, 140), (rng.uniform(250, 450), 70, 280), cover_mat, "Cover")
    else:                # crate stack
        s = rng.uniform(120, 200)
        a = box(f"Crate_{count}", (x, y, s / 2), (s, s, s), crate_mat, "Cover")
    a.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    count += 1

# Center platform with walkable ramps on two sides (gives height to fight from).
# Note: unreal.Rotator's positional order is (roll, pitch, yaw), so use keywords.
import math
PLAT_HALF, PLAT_H, RUN, THICK = 250.0, 120.0, 420.0, 20.0
box("Platform", (0, 0, PLAT_H / 2), (PLAT_HALF * 2, PLAT_HALF * 2, PLAT_H), wall_mat, "Cover")
slope_deg = math.degrees(math.atan2(PLAT_H, RUN))
length = math.hypot(RUN, PLAT_H) + 40.0  # a little overlap at both ends
for i, sign in enumerate((1, -1)):
    cx = sign * (PLAT_HALF + RUN / 2)
    # Top surface passes through (edge, PLAT_H) and (edge + RUN, 0); centre the slab under it.
    cz = PLAT_H / 2 - (THICK / 2) / math.cos(math.radians(slope_deg))
    r = box(f"Ramp_{i}", (cx, 0, cz), (length, 300, THICK), wall_mat, "Cover")
    # +X ramp: its far (+X) end must be low -> nose down -> negative pitch.
    r.set_actor_rotation(unreal.Rotator(roll=0, pitch=-sign * slope_deg, yaw=0), False)

# Player start on the platform.
ps = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 220))
ps.set_folder_path("Gameplay")

# Enemy spawn points around the edge.
spawn_cls = unreal.load_class(None, "/Script/Defense.DefenseSpawnPoint")
edge = HALF - 350
points = [(edge, edge), (edge, -edge), (-edge, edge), (-edge, -edge),
          (edge, 0), (-edge, 0), (0, edge), (0, -edge)]
for i, (x, y) in enumerate(points):
    sp = actors.spawn_actor_from_class(spawn_cls, unreal.Vector(x, y, 20))
    sp.set_actor_label(f"EnemySpawn_{i}")
    sp.set_folder_path("Gameplay")
    sp.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=unreal.MathLibrary.find_look_at_rotation(
        unreal.Vector(x, y, 0), unreal.Vector(0, 0, 0)).yaw), False)

# Nav mesh volume (brush is 200 cm, so scale = size / 200).
nav = actors.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector(0, 0, 200))
nav.set_actor_scale3d(unreal.Vector(HALF * 2 / 200.0 + 1, HALF * 2 / 200.0 + 1, 6))
nav.set_folder_path("Gameplay")

# Lighting: sun, sky, atmosphere, fog (all movable, for Lumen).
sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000))
sun.set_actor_rotation(unreal.Rotator(roll=0, pitch=-42, yaw=35), False)
sun_c = sun.get_component_by_class(unreal.DirectionalLightComponent)
sun_c.set_mobility(unreal.ComponentMobility.MOVABLE)
sun_c.set_editor_property("intensity", 8.0)
sun_c.set_editor_property("atmosphere_sun_light", True)
sun.set_folder_path("Lighting")

sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 800))
sky_c = sky.get_component_by_class(unreal.SkyLightComponent)
sky_c.set_mobility(unreal.ComponentMobility.MOVABLE)
sky_c.set_editor_property("real_time_capture", True)
sky.set_folder_path("Lighting")

atm = actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
atm.set_folder_path("Lighting")
fog = actors.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
fog.set_folder_path("Lighting")
clouds = actors.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0))
clouds.set_folder_path("Lighting")

ppv = actors.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
ppv.set_editor_property("unbound", True)
ppv.set_folder_path("Lighting")

level_sub.save_current_level()
unreal.log("Defense: Arena map created at " + MAP_PATH)
