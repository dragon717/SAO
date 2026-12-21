#!/usr/bin/env python3
"""Build UE Game.locres and Game.locmeta from the same text used by the Apple UI."""
import json, os, subprocess, pathlib
root = pathlib.Path(__file__).resolve().parents[1]
os.chdir(root)
engine = pathlib.Path(os.environ.get("UE_ENGINE_DIR","/Users/Shared/Epic Games/UE_5.9/Engine"))
work = root/"Intermediate"/"SAOLocalization"
source = root/"Apple"/"VisionPro"/"Resources"
work.mkdir(parents=True,exist_ok=True)
cultures = ("en","zh-Hans","zh-Hant")
def save(path, obj):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(obj, ensure_ascii=False, indent=2), encoding="utf-8")
def table(lang):
    data = {}
    for name in ["Localizable","InfoPlist","HUD"]:
        strings = source/(lang+".lproj")/(name+".strings")
        content = json.loads(subprocess.check_output(["/usr/bin/plutil","-convert","json","-o","-",str(strings)]))
        data.update({name+"."+k:v for k,v in content.items()})
    return data
def text(value):
    # FText::Format uses numbered placeholders instead of the NSString %d.
    i = 0
    while "%d" in value:
        value = value.replace("%d","{"+str(i)+"}",1)
        i += 1
    return {"Text":value}
english=table("en")
def group(version,entries):
    return {"FormatVersion":version,"Namespace":"","Subnamespaces":[{"Namespace":"SAO","Children":entries}]}
save(work/"Game.manifest",group(1,[{"Source":text(english[key]),"Keys":[{"Key":key,"Path":"Apple/VisionPro/Resources"}]} for key in sorted(english)]))
for lang in cultures:
    localized = table(lang)
    if localized.keys()!=english.keys():
        raise RuntimeError("inconsistent localization keys: "+lang)
    save(work/lang/"Game.archive",group(2,[{"Key":key,"Source":text(english[key]),"Translation":text(localized[key])} for key in sorted(english)]))
config=work/"CompileGame.ini"
config.write_text(f"""[CommonSettings]
SourcePath={work}
DestinationPath={root}/Content/Localization/Game
ManifestName=Game.manifest
ArchiveName=Game.archive
NativeCulture=en
CulturesToGenerate=en
CulturesToGenerate=zh-Hans
CulturesToGenerate=zh-Hant

[GatherTextStep0]
CommandletClass=GenerateTextLocalizationResource
ResourceName=Game.locres
bValidateFormatPatterns=true
""",encoding="utf-8")
subprocess.run([str(engine/"Binaries/Mac/UnrealEditor-Cmd"),"-run=GatherText","-config="+str(config),"-nullrhi","-unattended","-nosound","-noshadercompile","-NoLiveCoding","-nop4","-NoSplash","-stdout","-FullStdOutLogOutput","-abslog="+str(work/"Gather.log")],check=True)
for lang in cultures:
    path = root/"Content/Localization/Game"/lang/"Game.locres"
    if path.stat().st_size < 1024:
        raise RuntimeError("Empty translation catalog "+lang)
print("SAO | UE localization |",len(english),"keys x",len(cultures),"languages")
