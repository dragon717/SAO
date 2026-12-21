import unreal as u
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.wait_for_completion()
root = '/MetaHumanCharacter/Optional/Presets'
registry.scan_paths_synchronous([root],force_rescan=True)
assets=registry.get_assets_by_path(root,recursive=True)
u.log('SAO PRESETS '+str(len(assets)))
for p in ['/MetaHumanCharacter/Optional/Presets/Grace.Grace','/MetaHumanCharacter/Optional/Presets/Trey.Trey']:
    actor=u.load_asset(p)
    if not actor:raise RuntimeError('Preset unavailable: '+p)
    u.log('SAO VERIFIED '+actor.get_name()+' type '+actor.get_class().get_name())
u.log('SAO METAHUMAN CHECK OK')
