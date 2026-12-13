"""Build, sign, install and relaunch the full-immersion app on a physical Vision Pro."""
import json
import os
import plistlib
import re
import subprocess
import sys
from pathlib import Path
from xml.etree import ElementTree

from mac import PROJECT, SUPPORT, launch_lock

SETTINGS = SUPPORT / "vision-launch.json"
OUTPUT = PROJECT / "build/visionOS-device"


def select_device(devices, preferred=""):
    candidates = [d for d in devices if not d.get("simulator") and
                  d.get("platform") == "com.apple.platform.xros"]
    if preferred:
        candidates = [d for d in candidates if preferred in (d.get("identifier"), d.get("name"))]
    ready = [d for d in candidates if d.get("available") is True]
    if len(ready) == 1:
        return ready[0]
    if len(ready) > 1:
        choices = "\n".join(f"{d['name']}  {d['identifier']}" for d in ready)
        raise RuntimeError("检测到多台 Vision Pro。请用 SAO_VISION_DEVICE 指定设备名称或 UDID。\n" + choices)
    reason = "\n".join((d.get("error") or {}).get("description", "") for d in candidates).strip()
    raise RuntimeError("没有可用的 Vision Pro。请戴上并解锁头显，在同一 Wi-Fi 下打开"
                       "「设置 → 通用 → 远程设备」，完成 Xcode 配对和开发者模式设置。\n"
                       + reason + "\n连接步骤：" + str(PROJECT / "README.md"))


def development_teams():
    # The certificate's organization unit is the Team ID. Its display name can contain a different ID.
    listing = subprocess.run(["security", "find-identity", "-v", "-p", "codesigning"],
                             capture_output=True, text=True, check=True).stdout
    identities = re.findall(r'\b([A-Fa-f0-9]{40})\s+"((?:Apple Development|iPhone Developer):[^"]+)"', listing)
    teams = set()
    for fingerprint, name in identities:
        certs = subprocess.run(["security", "find-certificate", "-a", "-c", name, "-p"],
                               capture_output=True, check=True).stdout
        for pem in re.findall(b"-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----", certs, re.S):
            result = subprocess.run(["openssl", "x509", "-noout", "-subject", "-nameopt", "RFC2253",
                                     "-fingerprint", "-sha1"], input=pem, capture_output=True, check=True)
            details = result.stdout.decode("utf-8", errors="replace")
            match = re.search(r"\bOU=([A-Z0-9]{10})(?:,|$)", details, re.M)
            if match and fingerprint.upper() in details.replace(":", "").upper():
                teams.add(match[1])
    return sorted(teams)


def editor_signing():
    pbx = PROJECT / "build/visionOS/SAOMeadow.xcodeproj/project.pbxproj"
    if not pbx.is_file():
        return {}
    contents = pbx.read_text(encoding="utf-8")
    teams = set(re.findall(r'\bDEVELOPMENT_TEAM = "?([A-Z0-9]{10})"?;', contents))
    bundles = set(re.findall(r'\bPRODUCT_BUNDLE_IDENTIFIER = "?([A-Za-z0-9.-]+)"?;', contents))
    return {"team": next(iter(teams)) if len(teams) == 1 else None,
            "bundle": next(iter(bundles)) if len(bundles) == 1 else None}


def configure_development_project(project_file):
    source = project_file.read_text(encoding="utf-8")
    team = os.environ.get("SAO_TEAM_ID") or editor_signing().get("team")
    if not team:
        eligible = development_teams()
        team = eligible[0] if len(eligible) == 1 else None
    updated = re.sub(r'(CODE_SIGN_IDENTITY = )"Apple Distribution";',
                     r'\1"Apple Development";', source)
    if team and re.fullmatch(r"[A-Z0-9]{10}", team):
        updated = re.sub(r'\b(DevelopmentTeam|DEVELOPMENT_TEAM) = "(?:\$\(SAO_TEAM_ID\))?";',
                         r"\1 = " + team + ";", updated)
    if updated != source:
        temporary = project_file.with_suffix(".sao-pbx-tmp")
        temporary.write_text(updated, encoding="utf-8")
        temporary.replace(project_file)

    # The Godot template's shared scheme can refer to a stale target ID.
    target = re.search(r'^\s*([A-F0-9]{24}) /\* SAOMeadow \*/ = \{\s+isa = PBXNativeTarget;', source, re.M)
    scheme = project_file.parent / "xcshareddata/xcschemes/SAOMeadow.xcscheme"
    tree = ElementTree.parse(scheme)
    references = tree.findall(".//BuildableReference[@BlueprintName='SAOMeadow']")
    if not target or not references:
        raise RuntimeError("无法识别 Godot Xcode 工程的 SAOMeadow 目标或 Scheme。")
    if any(ref.get("BlueprintIdentifier") != target[1] for ref in references):
        for ref in references:
            ref.set("BlueprintIdentifier", target[1])
        temporary = scheme.with_suffix(".sao-scheme-tmp")
        tree.write(temporary, encoding="utf-8", xml_declaration=True)
        temporary.replace(scheme)


def signing_settings():
    saved = json.loads(SETTINGS.read_text(encoding="utf-8")) if SETTINGS.is_file() else {}
    editor = editor_signing()
    team = os.environ.get("SAO_TEAM_ID") or editor.get("team") or saved.get("team")
    if not team:
        known = development_teams()
        if len(known) == 1:
            team = known[0]
        elif sys.stdin.isatty():
            if known:
                print("可用的开发团队：" + "、".join(known))
            team = input("首次签名，请输入 Xcode 开发团队的 10 位 Team ID：").strip()
    if not isinstance(team, str) or not re.fullmatch(r"[A-Z0-9]{10}", team):
        raise RuntimeError("请在 Xcode 的 Apple Accounts 中登录开发账号，并设置 SAO_TEAM_ID。")
    bundle = os.environ.get("SAO_BUNDLE_ID") or editor.get("bundle") or (saved.get("bundle") if saved.get("team") == team else None)
    bundle = bundle or ("local.sao." + team.lower() + ".windwardmeadow")
    if not re.fullmatch(r"[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)+", bundle):
        raise ValueError("SAO_BUNDLE_ID 的格式无效。")
    return team, bundle


def check_full_vr(plist, bundle):
    scene = plist.get("UIApplicationSceneManifest", {})
    spaces = scene.get("UISceneConfigurations", {}).get("UISceneSessionRoleImmersiveSpaceApplication", [])
    if (plist.get("CFBundleIdentifier") != bundle or
        scene.get("UIApplicationPreferredDefaultSceneSessionRole") != "CPSceneSessionRoleImmersiveSpaceApplication" or
        not any(s.get("UISceneInitialImmersionStyle") == "UIImmersionStyleFull" for s in spaces)):
        raise RuntimeError("生成的应用与签名标识或全沉浸 VR 配置不匹配。")


def launch(build_only=False):
    with launch_lock("vision-device"):
        listing = subprocess.check_output(["xcrun", "xcdevice", "list", "--timeout", "8"], text=True)
        device = select_device(json.loads(listing), os.environ.get("SAO_VISION_DEVICE", ""))
        udid = device["identifier"]
        team, bundle = signing_settings()
        print(f"目标头显 {device['name']}，正在构建全沉浸 VR 应用。", flush=True)
        subprocess.run([PROJECT / "tools/launch/export_vision.zsh", "--device-project"], check=True)
        subprocess.run(["xcodebuild", "-project", OUTPUT / "SAOMeadow.xcodeproj", "-scheme", "SAOMeadow",
                        "-destination", "id=" + udid, "-configuration", "Debug", "-derivedDataPath",
                        OUTPUT / "DerivedData", "-allowProvisioningUpdates", "-allowProvisioningDeviceRegistration",
                        "CODE_SIGN_STYLE=Automatic", "DEVELOPMENT_TEAM=" + team,
                        "PRODUCT_BUNDLE_IDENTIFIER=" + bundle, "build"], check=True)
        app = OUTPUT / "DerivedData/Build/Products/Debug-xros/SAOMeadow.app"
        with (app / "Info.plist").open("rb") as file:
            check_full_vr(plistlib.load(file), bundle)
        subprocess.run(["codesign", "--verify", "--strict", app], check=True)
        if build_only:
            print("签名与全沉浸配置通过，真机包：" + str(app))
            return
        subprocess.run(["xcrun", "devicectl", "device", "install", "app", "--device", udid, app], check=True)
        subprocess.run(["xcrun", "devicectl", "device", "process", "launch", "--device", udid,
                        "--terminate-existing", bundle], check=True)
        SUPPORT.mkdir(parents=True, exist_ok=True)
        temporary = SETTINGS.with_suffix(".tmp")
        temporary.write_text(json.dumps({"team": team, "bundle": bundle}, indent=2) + "\n", encoding="utf-8")
        temporary.replace(SETTINGS)
        print("已启动 Vision Pro 全沉浸 VR。")


if __name__ == "__main__":
    try:
        if sys.argv[1:2] == ["--configure-project"]:
            configure_development_project(Path(sys.argv[2]))
        else:
            launch(build_only=sys.argv[1:] == ["--build-only"])
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
        sys.exit(str(exc))
