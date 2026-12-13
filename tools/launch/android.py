"""Launch one approved Quest or PICO and keep export-only use available."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

from mac import PROJECT, ENGINE_DIR, launch_lock

SDK = Path(os.environ.get("SAO_ANDROID_SDK", ENGINE_DIR / "editor_data/android-sdk")).expanduser()
PACKAGE = "org.aincrad.windwardmeadow"
TARGETS = {"meta": "Meta Quest", "pico": "Pico"}


def adb_tool():
    sdk_tool = SDK / "platform-tools/adb"
    path = str(sdk_tool) if sdk_tool.is_file() else shutil.which("adb")
    if not path:
        raise RuntimeError("没有找到 Android SDK 的 adb。请设置 SAO_ANDROID_SDK。")
    return path


def read(*args):
    return subprocess.check_output(list(args), timeout=14, encoding="utf-8", errors="replace").strip()


def family(label):
    label = label.casefold()
    if "pico" in label:
        return "pico"
    if "oculus" in label or "quest" in label:
        return "meta"
    return ""


def headset(adb, requested, serial):
    devices = []
    for line in read(adb, "devices").splitlines()[1:]:
        words = line.split()
        if len(words) != 2 or words[1] != "device":
            continue
        item = words[0]
        if serial and serial != item:
            continue
        label = " ".join(read(adb, "-s", item, "shell", "getprop", key) for key in
                         ["ro.product.manufacturer", "ro.product.brand", "ro.product.model"])
        target = family(label)
        if target and (not requested or target == requested):
            devices.append((item, target, label))
    if not devices:
        raise RuntimeError("未识别到已授权的 Quest 或 PICO。请连接头显并在设备上允许 USB 调试。仅构建可加 --build-only。")
    if len(devices) > 1:
        raise RuntimeError("有多台符合条件的头显，请用 SAO_ANDROID_DEVICE 指定 adb 序列号。")
    return devices[0]


def build(target):
    exports = [TARGETS[target]] if target else list(TARGETS.values())
    subprocess.run([PROJECT / "tools/launch/export_android.zsh"] + exports, check=True, cwd=PROJECT)


def launch():
    parser = argparse.ArgumentParser(description="启动风见原野 Android XR VR")
    parser.add_argument("--target", choices=list(TARGETS))
    parser.add_argument("--device", default=os.environ.get("SAO_ANDROID_DEVICE", ""))
    only = parser.add_mutually_exclusive_group()
    only.add_argument("--check", action="store_true", help="只检查连接，不安装")
    only.add_argument("--build-only", action="store_true", help="只导出 APK，默认导出 Quest 和 PICO")
    args = parser.parse_args()
    if args.check:
        print("已识别 " + headset(adb_tool(), args.target, args.device)[2])
        return
    with launch_lock("android-device"):
        if args.build_only:
            build(args.target)
            return
        adb = adb_tool()
        serial, target, device = headset(adb, args.target, args.device)
        print("正在为 " + device + " 构建 " + TARGETS[target], flush=True)
        build(target)
        apk = PROJECT / "build" / "Android" / target / "SAOMeadow.apk"
        if not apk.is_file():
            raise RuntimeError("导出没有生成 APK。")
        # Only address the same authorized physical headset after the build.
        headset(adb, target, serial)
        command = [adb, "-s", serial]
        subprocess.run(command + ["install", "-r", str(apk)], check=True)
        activity = read(*command, "shell", "cmd", "package", "resolve-activity", "--brief",
                        "-a", "android.intent.action.MAIN", "-p", PACKAGE).splitlines()[-1:]
        if not activity or not re.fullmatch(re.escape(PACKAGE)+r'/[.A-Za-z0-9_$]+', activity[0]):
            raise RuntimeError("已安装，但没有解析到应用入口。请在头显应用库中打开「风见原野」。")
        result = read(*command, "shell", "am", "start", "-W", "-n", activity[0])
        if not re.search(r"(?im)^Status:\s*ok\s*$", result):
            raise RuntimeError("未收到头显启动成功的回执。\n" + result)
        print("已在 " + device + " 启动风见原野。")


if __name__ == "__main__":
    try:
        launch()
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
