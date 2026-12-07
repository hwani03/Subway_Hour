"""Reports collision setup of the subway meshes and of the zombie assets."""
import unreal

reg = unreal.AssetRegistryHelpers.get_asset_registry()
sub = unreal.EditorStaticMeshLibrary
assets = reg.get_assets_by_path("/Game/ModularSubwayTunnels/Meshes", recursive=True)
no_coll = []
total = 0
for ad in assets:
    if str(ad.asset_class_path.asset_name) != "StaticMesh":
        continue
    total += 1
    sm = ad.get_asset()
    simple = sub.get_simple_collision_count(sm)
    cx = sub.get_collision_complexity(sm)
    if simple == 0 and cx != unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE:
        no_coll.append(str(ad.asset_name))
    if total <= 25 or "Tunnel" in str(ad.package_path) and total % 5 == 0:
        unreal.log("DEFENSE_COLL %s simple=%d complexity=%s" % (ad.asset_name, simple, cx))
unreal.log("DEFENSE_COLL total=%d without_collision=%d" % (total, len(no_coll)))
unreal.log("DEFENSE_COLL without: " + ", ".join(no_coll[:60]))

for p in ["/Game/ZombieFemale/Asset/Meshes/ZombieFemale_NurseOutfit", "/Game/ZombieFemale/Asset/Meshes/SK_ZombieFemale",
          "/Game/ZombieFemale/Asset/Animations/ANMS_ZombieFemaleWalk01Forward",
          "/Game/ZombieFemale/Asset/Animations/ANMS_ZombieFemaleAttackForward05",
          "/Game/ZombieFemale/Asset/Animations/ANMS_ZombieFemaleIdle05"]:
    a = unreal.load_asset(p)
    info = a.get_class().get_name()
    if isinstance(a, unreal.SkeletalMesh):
        b = a.get_bounds()
        info += " skeleton=%s physics=%s bounds_extent=%s" % (a.skeleton.get_name(), a.physics_asset.get_name() if a.physics_asset else None, b.box_extent)
        bones = [str(a.get_bone_name(i)) if hasattr(a, "get_bone_name") else "" for i in range(0)]
    if isinstance(a, unreal.AnimSequence):
        info += " length=%.2f skeleton=%s root_motion=%s" % (a.get_play_length(), a.get_editor_property("skeleton").get_name(), a.get_editor_property("enable_root_motion"))
    unreal.log("DEFENSE_ZOMBIE %s %s" % (p.split("/")[-1], info))

skm = unreal.load_asset("/Game/ZombieFemale/Asset/Meshes/ZombieFemale_NurseOutfit")
ref = skm.skeleton.get_reference_pose() if hasattr(skm.skeleton, "get_reference_pose") else None
names = [str(n) for n in unreal.SkeletalMeshEditorSubsystem.get_bone_names(skm)] if hasattr(unreal, "SkeletalMeshEditorSubsystem") and hasattr(unreal.SkeletalMeshEditorSubsystem, "get_bone_names") else []
unreal.log("DEFENSE_ZOMBIE bones(%d): %s" % (len(names), ", ".join(n for n in names if any(k in n.lower() for k in ("head", "neck", "root", "pelvis")))))
