#!/bin/zsh
# From the project root, pass an app path if Xcode used nondefault DerivedData.
set -euo pipefail
cd "${0:A:h:h:h}"
app="${1:-$PWD/LocalProof/XcodeScratch/Build/Products/Development-xros/Aincrad.app}"
temp="$(mktemp -d "${TMPDIR:-/tmp}/sao-verify.XXXXXXXX")"
trap 'rm -f "$temp/check" "$temp/strings"; rmdir "$temp" 2>/dev/null || true' EXIT
xcrun --sdk macosx swiftc -parse-as-library Apple/VisionPro/Launch/Startup.swift Tests/Launch.swift -o "$temp/check"
[[ -d "$app" ]] || { print -u2 "先构建 SAO 或传入 Aincrad.app 的路径"; exit 1; }
"$temp/check" "$app"
codesign --verify --strict --deep "$app"
exe="$app/$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$app/Info.plist")"
uuid="$(xcrun dwarfdump --uuid "$exe" | awk 'NR==1{print $2}')"
debug="$(xcrun dwarfdump --uuid "$app.dSYM" | awk 'NR==1{print $2}')"
[[ -n "$uuid" && "$uuid" == "$debug" ]] || { print -u2 '调试符号与程序不匹配';exit 2; }
print "PASS signature and dSYM $uuid"
python3 - "$app" "$exe" <<'PY'
import sys,pathlib,plistlib,mmap,re,subprocess,json
imports=set(subprocess.check_output(["xcrun","nm","-uj",sys.argv[2]],text=True).splitlines())
assert "_cp_frame_query_drawables" in imports and "_cp_frame_query_drawable" not in imports, "UE 仍依赖旧版单画面接口"
print("PASS compositor drawable collection for launch and OpenXR")
assert "_ar_hand_tracking_provider_get_latest_anchors" not in imports
assert {"_ar_hand_tracking_provider_query_anchors_at_timestamp","_ar_skeleton_joint_is_tracked","_ar_anchor_get_timestamp"} <= imports
with open(sys.argv[2],"rb") as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as image:
    assert image.find(b"ar_hand_tracking_provider_get_latest_anchors")>=0
print("PASS shared hand sampling bridge in the packaged executable")
root = pathlib.Path(sys.argv[1])
info = plistlib.loads((root/'Info.plist').read_bytes())
stamp=root/'SAOBuild.txt'
if '-metalgpudebug' in (root/'uecommandline.txt').read_text().split():
    import datetime
    digits=stamp.read_text(encoding='ascii')
    assert re.fullmatch('[0-9]{13,}',digits), '版本码应当只包含数字'
    assert digits[:-10] == info['CFBundleVersion'].split('.')[-1].zfill(3), '版本码与实际构建不符'
    datetime.datetime.strptime(digits[-10:],'%y%m%d%H%M')
    print('PASS launch and Link Start build digits',digits,info['CFBundleVersion'])
else:
    assert not stamp.exists(), 'Shipping 应移除开发版本码'
assert set(info['CFBundleLocalizations']) == {'en','zh-Hans','zh-Hant'}
assert info['CFBundleDevelopmentRegion'] == 'en'
assert info['CFBundleIcons']['CFBundlePrimaryIcon']=='AppIcon'
catalog=json.loads(subprocess.check_output(["xcrun","assetutil","--info",str(root/"Assets.car")]))
stacks=[c for c in catalog if c.get("Name")=="AppIcon" and c.get("AssetType")=="SolidImageStack"]
assert len(stacks)==1 and stacks[0]['LayerCount']==3
for name in ('Front','Middle','Back'):
    images=[c for c in catalog if c.get('Name')==f"AppIcon/{name}/Content" and c.get('AssetType')=='Image']
    assert len(images)>=1
    for i in images:
        assert i['Idiom']=='vision' and i["PixelWidth"]==i["PixelHeight"]==1024 and i['Opaque']==(name=='Back')
    print('PASS AppIcon layer',name,'1024x1024', 'opaque' if name=='Back' else 'alpha')
assert any(c.get("Name")=="Crest" and c.get('AssetType')=='Image' for c in catalog)
manifest=pathlib.Path("Saved/StagedBuilds/VisionOS/Manifest_UFSFiles_VisionOS.txt").read_text().lower()
for lang in ('en','zh-Hans','zh-Hant'):
    key='aincrad/content/localization/game/'+lang.lower()+'/game.locres'
    assert key in manifest,key
print('PASS UE Game.locres × 3 and SolidImageStack / 3')

assert info['CFBundleSupportedPlatforms'] == ['XROS'] and info['UIDeviceFamily'] == [7]
assert info['UIApplicationSceneManifest']['UIApplicationSupportsMultipleScenes']
assert 'UISceneConfigurations' not in info['UIApplicationSceneManifest']
import struct
pagefile=root/'Field.regions'
with pagefile.open('rb') as handle:
    magic,version,pages,_,length=struct.unpack('<IIIIQ',handle.read(24))
    assert magic==0x524e4941 and version==1 and 0<pages<250000 and pagefile.stat().st_size==length
print('PASS regional data:',pages,'pages',length,'bytes')

# A replaced executable can still be paired with stale geometry. Check the
# assembled bundle byte for byte against the files used by this build.
import filecmp
for i in range(6):
    name=f'Look{i}.usdz'
    assert filecmp.cmp(root/'Showroom'/name,pathlib.Path('Art/Showroom')/name,shallow=False),name
for locale in ('zh-Hans','zh-Hant','en'):
    table=pathlib.Path(locale+'.lproj')/'Outfits.strings'
    assert filecmp.cmp(root/table,pathlib.Path('Apple/VisionPro/Launch/Fitting')/table,shallow=False),table
    keys = plistlib.loads(subprocess.check_output(['plutil','-convert','xml1','-o','-',str(root/table)]))
    assert {'gm','textBlur','blurMix','depth','guide','bones','direct','entryNote','duration','reach','sensitivity','items','itemContacts','contactNote'} <= keys.keys(),table
print('PASS six fitting models and three language tables')
models=('Grove','Motion','Traveler0Left','Traveler0Right','Traveler1Left','Traveler1Right','AdaFace','AdaHair','SmithHair','Traveler0','Traveler1')
assert {p.stem for p in (root/'People').glob('*.bin')}==set(models)|{'Plants'}, 'Unexpected character resources'
runtime=pathlib.Path('Content/Runtime')
source_assets={'aincrad/'+p.as_posix().lower() for p in runtime.rglob('*.uasset')}
for entry in manifest.splitlines():
    name=entry.partition('\t')[0]
    if name.startswith('aincrad/content/runtime/') and name.endswith('.uasset'):
        assert name in source_assets, 'Retired runtime asset '+name
        assert '/stoneproxy_' not in name, 'Editor-only comparison mesh '+name
print('PASS character inventory and both pairs of fitted hands')
for model in models:
    name=model+'.bin'
    assert filecmp.cmp(root/'People'/name,pathlib.Path('Art/People')/name,shallow=False),name
for source,destination in [('Art/Map/Floor1.heights','Floor1.heights'),
                           ('LocalProof/Stream/Plants.bin','People/Plants.bin'),
                           ('Art/Avatar/FieldSwordsman.bin','FieldSwordsman.bin'),
                           ('LocalProof/Stream/Field.regions','Field.regions')]:
    assert filecmp.cmp(root/destination,source,shallow=False),destination
print('PASS motion, face, eyes, hands, groom, legacy avatar, plant positions and streamed geometry')
for folder,assets in {
        'Atmosphere':('M_HoloGrid',),
        'People':('M_Cloth','M_Cornea','M_Groom','M_Ada'),
        'Landscape':('M_Day','M_Land','M_Grove','T_Grove','T_Stone','T_Relief','T_Surface'),
        'Magic':('M_Ember','M_Eruption','M_Facet','T_Gas','T_Expansion'),
        '':('M_StormSky','M_ShallowWater','T_StormBank')
        }.items():
    for asset in assets:
        key='/'.join(filter(None,['aincrad/content/runtime',folder.lower(),asset.lower()+'.uasset']))
        assert key in manifest,key
print('PASS cooked materials for players, shops, landscape, cloud, combustion, water')

assert (root/'embedded.mobileprovision').is_file() and (root/'uecommandline.txt').is_file()
assert '-metalretainrefs' in (root/'uecommandline.txt').read_text().split()
assert 'r.Mobile.XRMSAAMode=0,r.MSAACount=1,r.Mobile.AntiAliasing=1,rhi.Metal.DisableIOSMemoryless=1' in (root/'uecommandline.txt').read_text()
print('PASS Metal resource lifetime and matched single-sample XR color and depth')
for ext in ['.utoc','.ucas','.pak']:
    assert any(f.stat().st_size > 100 for f in (root/'cookeddata').rglob('*'+ext))
with open(sys.argv[2],'rb') as fd, mmap.mmap(fd.fileno(),0,access=mmap.ACCESS_READ) as b:
    if '-metalgpudebug' in (root/'uecommandline.txt').read_text().split():
        assert b.find('SAO_LENS bounds=2'.encode('utf-16le'))>=0,'构建未包含逐眼复制区域校验，请重新构建 SAO'
        print('PASS optical bounds in Development executable',info['CFBundleVersion'])
        for key in ('SAO_BOUNDARY recovered=', 'SAO_GRIP hand=', 'SAO_UI press=', 'SAO_ENTRY ready=', 'FootEntry'):
            assert b.find(key.encode('utf-16le'))>=0, key
        for marker in (b'SAO.GM.SpatialSettings', b'SAOGripSensitivity', b'SAOTextBlur', b'SAOTextBlurMix', b'SAOGuide', b'SAOBones', b'SAODirect', b'SAOItemContacts',
                       b'sheetRegionFS', b'windowFS', b'sheetFS', b'glass.stereo'):
            assert b.find(marker)>=0,marker
        print('PASS GM, five-finger lever, foot-anchored scene material, mixed compositor and shared glass mesh')
    for text in [b'SAOVisionDelegate',b'launch.gameThread',b'launch.configured',b'launch.entered',b'SAO.OpenImmersive',b'launch.attach first compositor',b'configureImmersiveSpaceInImmersiveStyle:inUpperLimbVisibility:']:
        assert b.find(text)>=0,text
    for text in [b'Unreal SwiftMain Splash Screen!',b'Waiting for configuration...',b'Automatically go in ']:
        assert b.find(text)<0,text
print('PASS visionOS app, configuration, cooked world, native launch markers, no UE sample splash')
PY
