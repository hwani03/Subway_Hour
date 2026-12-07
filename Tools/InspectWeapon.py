"""Checks the copied rifle / mannequin assets: missing references, sockets, bones, anim lengths."""
import unreal

reg = unreal.AssetRegistryHelpers.get_asset_registry()
eal = unreal.EditorAssetLibrary


def log(msg):
    unreal.log("DEFENSE_WPN " + msg)


# Missing references anywhere under the copied folders.
missing = set()
for root in ["/Game/Weapons/Rifle", "/Game/Characters/Mannequins"]:
    for ad in reg.get_assets_by_path(root, recursive=True):
        pkg = str(ad.package_name)
        opts = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True)
        for dep in reg.get_dependencies(pkg, opts) or []:
            d = str(dep)
            if d.startswith("/Game/") and not eal.does_asset_exist(d):
                missing.add("%s -> %s" % (pkg, d))
log("missing_refs %d" % len(missing))
for m in sorted(missing)[:40]:
    log("missing " + m)

for path in ["/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple", "/Game/Weapons/Rifle/Meshes/SKM_Rifle"]:
    skm = unreal.load_asset(path)
    sockets = []
    for i in range(skm.num_sockets()):
        s = skm.get_socket_by_index(i)
        sockets.append("%s@%s" % (s.socket_name, s.bone_name))
    log("%s skeleton=%s physics=%s sockets=%s" % (path.split("/")[-1], skm.skeleton.get_name(),
        skm.physics_asset.get_name() if skm.physics_asset else None, ", ".join(sockets)))
    log("%s bounds=%s" % (path.split("/")[-1], skm.get_bounds().box_extent))

sm = unreal.load_asset("/Game/Weapons/Rifle/Meshes/SM_Rifle")
log("SM_Rifle sockets=%s bounds=%s" % (", ".join(str(sm.get_socket_by_index(i).socket_name) for i in range(sm.get_num_sockets()) ) if hasattr(sm, "get_num_sockets") else "?", sm.get_bounds().box_extent))

for a in reg.get_assets_by_path("/Game/Characters/Mannequins/Anims/Rifle", recursive=True):
    obj = a.get_asset()
    if isinstance(obj, unreal.AnimSequence):
        log("anim %s len=%.2f skel=%s" % (a.package_name, obj.get_play_length(), obj.get_editor_property("skeleton").get_name()))
    else:
        log("asset %s (%s)" % (a.package_name, obj.get_class().get_name()))
