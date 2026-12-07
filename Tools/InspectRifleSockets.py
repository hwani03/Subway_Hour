"""Prints SKM_Rifle socket positions in mesh space and the mesh bounds."""
import unreal

skm = unreal.load_asset("/Game/Weapons/Rifle/Meshes/SKM_Rifle")
b = skm.get_bounds()
unreal.log("DEFENSE_RIFLE bounds origin=%s extent=%s" % (b.origin, b.box_extent))
for i in range(skm.num_sockets()):
    s = skm.get_socket_by_index(i)
    unreal.log("DEFENSE_RIFLE socket %s bone=%s loc=%s rot=%s" % (s.socket_name, s.bone_name, s.relative_location, s.relative_rotation))

# Bone reference pose (component space) via a temporary component in an editor world.
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
comp = actor.skeletal_mesh_component
comp.set_skeletal_mesh_asset(skm)
for name in ["GripPoint", "Muzzle", "GripPoint_002"]:
    t = comp.get_socket_transform(name, unreal.RelativeTransformSpace.RTS_COMPONENT)
    unreal.log("DEFENSE_RIFLE component-space %s loc=%s" % (name, t.translation))
n = comp.get_num_bones()
for i in range(n):
    bn = comp.get_bone_name(i)
    t = comp.get_socket_transform(bn, unreal.RelativeTransformSpace.RTS_COMPONENT)
    unreal.log("DEFENSE_RIFLE bone %s loc=%s" % (bn, t.translation))
actor.destroy_actor()
