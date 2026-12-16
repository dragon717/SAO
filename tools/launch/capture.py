"""Read the running desktop viewport, or render a review scene without a foreground window.

The embedded macOS driver in this checkout uses a local editor connection.
This host only drains the editor stream. It never sends input to the game.
"""
import argparse
import os
from pathlib import Path
import socket
import subprocess
import sys
import threading
import time
import uuid

ROOT = Path(__file__).resolve().parents[2]
CAPTURES = ROOT / "build/captures"
DEFAULT = Path.home() / "Library/Application Support/SAO/Godot/4.8-rc1"
BUNDLE = Path(os.environ.get("SAO_GODOT_DIR", DEFAULT)) / "Godot.app/Contents/MacOS/Godot"
ENGINE = Path(os.environ.get("GODOT_BIN") or BUNDLE)

# mode -> game scene, completion signature, fixed simulation sampling rate
MODES = {
    "views": ("tests/meadow_views.gd", "menu.png", 60),
    "orbit": ("tests/orbit.gd", " errors 0", 30),
    "details": ("tests/guest_details.gd", "Guest details verified", 30),
    "portrait": ("tests/portrait.gd", "portrait checks, 0 failed", 60),
    "palm": ("tests/palm_movie.gd", "palm checks, 0 failed", 60),
    "space": ("tests/spring.gd", "spring checks, 0 failed", 60),
    "arrival": ("tests/arrival.gd", "arrival checks, 0 failed", 30),
    "interface": ("tests/glass_controls.gd", "interface checks, 0 failed", 60),
    "pelage": ("tests/coat_orbit.gd", "paired coat frames, 0 failed", 30),
    "swords": ("tests/sword_movie.gd", "sword checks, 0 failed", 60),
    "strength": ("tests/cloudbreak.gd", "cloudbreak checks, 0 failed", 60),
    "kelp": ("tests/kelp.gd", "kelp checks, 0 failed", 30),
    "coast": ("tests/coast.gd", "coast checks, 0 failed", 30),
    "sky": ("tests/sky_movie.gd", "Sky take complete", 30),
    "motion": ("tests/motion.gd", "Motion complete", 30),
    "materials": ("tests/surface_lab.gd", "Surface checks 0 failed", 60),
    "layers": ("tests/render_layers.gd", "Layer checks 0 failed", 60),
    "elements": ("tests/elements.gd", "element checks, 0 failed", 60),
    "coat": ("tests/coat.gd", "coat checks, 0 failed", 60),
    "iris": ("tools/art/bake_iris.gd", "Eye chart ready", 30),
    "survey": ("tools/art/survey_stage.gd", "Set survey finished, 0 errors", 30),
    "doorway": ("tests/doorway.gd", "door checks, 0 failed", 60),
    "fur": ("tools/art/bake_fur.gd", "Coats baked", 60),
    "bake": ("tools/art/bake_meadow.gd", "Meadow bake result 0", 60),
    "aincrad": ("tests/aincrad_views.gd", "Aincrad views complete", 60),
    "aincrad-cost": ("tests/aincrad_cost.gd", "Aincrad load analysis complete", 60),
    "aincrad-frames": ("tests/aincrad_frames.gd", "Aincrad timing complete", 60),
    "aincrad-picture": ("tests/aincrad_picture.gd", "Picture controls complete 0 failures", 60),
    "aincrad-probe": ("tools/art/aincrad/bake_reflection.gd", "Court probe 0", 60),
    "aincrad-match": ("tests/aincrad_match.gd", "Aincrad calibration complete", 60),
    "aincrad-scenery": ("tools/art/aincrad/bake_city.gd", "Aincrad bake ", 60),
    "aincrad-stall": ("tools/art/aincrad/bake_stall.gd", "Stall transport 0", 60),
    "aincrad-clouds": ("tools/art/aincrad/bake_clouds.gd", "Cloud volume 0", 60),
    "aincrad-ground": ("tools/art/aincrad/bake_floor.gd", "Floor bake 0", 60),
}


def live():
    port = int(os.environ.get("SAO_LAUNCH_PORT", "46172"))
    folder = CAPTURES / str(port)
    folder.mkdir(parents=True, exist_ok=True)
    ticket = uuid.uuid4().hex
    request = folder / "request"
    frame = folder / (ticket + ".png")
    with request.open("x", encoding="ascii") as f:
        f.write(ticket)
    try:
        until = time.monotonic() + 8
        while time.monotonic() < until:
            if frame.exists() and not request.exists():
                print(frame)
                return
            time.sleep(.04)
        raise RuntimeError("未收到当前窗口画面。游戏须已通过桌面入口启动。")
    finally:
        if request.exists() and request.read_text(encoding="ascii") == ticket:
            request.unlink()


def drain(listener):
    try:
        conn, _ = listener.accept()
        with conn:
            while conn.recv(65536):
                pass
    except OSError:
        pass


def render(options):
    if sys.platform != "darwin" or not ENGINE.is_file():
        raise RuntimeError("后台 Metal 取景需要本项目的 macOS Godot 4.8。")
    folder = Path(options.out).resolve() if options.out else CAPTURES / time.strftime("%Y%m%d-%H%M%S")
    folder.mkdir(exist_ok=True, parents=True)
    script, expected, fps = MODES[options.mode]
    env = dict(os.environ, SAO_SHOTS=str(folder), SAO_FRAMES=str(options.frames),
               SAO_SUBJECTS=options.subjects)
    if options.mode == "aincrad-frames":
        if options.movie:
            raise ValueError("计时不能同时写入录像。")
        env["SAO_FRAME_MODE"] = options.upscale or "native"
        env["SAO_FRAME_SCALE"] = str(options.scale if options.scale is not None else 1.0)
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        port = listener.getsockname()[1]
        threading.Thread(target=drain, args=(listener,), daemon=True).start()
        method = "mobile" if options.mobile or options.mode in ("space","arrival") else "forward_plus"
        # This backend renders into a CAMetalLayer. Its required nonzero window
        # token is local to the capture host, not another application's window.
        command = [str(ENGINE), "--embedded", "--editor-pid", str(os.getpid()), "--wid", "1",
                   "--remote-debug", "tcp://127.0.0.1:"+str(port), "--path", str(ROOT),
                   "--audio-driver", "Dummy", "--rendering-driver", "metal", "--rendering-method", method,
                   "--fixed-fps", str(fps),
                   "--resolution", "1280x720", "--script", script, "--quit-after", str(17000 if options.mode=="elements" else 1800+options.frames*14),
                   "--", "--review"]
        if options.mode in ("elements","materials","layers","aincrad-frames") or (options.mode=="portrait" and "perf" in options.subjects):
            command.insert(1, "--disable-vsync")
        if options.movie:
            command[1:1]=["--write-movie", str(folder / (options.mode+".avi"))]
        if (options.full_hd or options.qhd) and options.movie:
            raise ValueError("录像沿用项目分辨率，高清参数仅用于取景。")
        if options.qhd:
            command[command.index("1280x720")]="2560x1440"
        elif options.full_hd:
            command[command.index("1280x720")]="1920x1080"
        if sys.platform == "darwin":
            command[:0] = ["/usr/bin/arch","-arm64","-x86_64"]
        result = subprocess.run(command, cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                encoding="utf-8", timeout=720)
    print(result.stdout)
    if result.returncode or "ERROR:" in result.stdout or "FAIL  " in result.stdout or expected not in result.stdout:
        raise RuntimeError("取景未通过校验，见上方日志。")
    print(folder)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("mode", choices=["live", *MODES])
    cli.add_argument("--movie", action="store_true", help="Record the game mix and submitted frames with Godot Movie Maker")
    cli.add_argument("--mobile", action="store_true")
    resolution = cli.add_mutually_exclusive_group()
    resolution.add_argument("--full-hd", action="store_true")
    resolution.add_argument("--qhd", action="store_true")
    cli.add_argument("--upscale", choices=["bilinear", "spatial", "temporal"],
                     help="aincrad-frames only. Temporal runs without MSAA.")
    cli.add_argument("--scale", type=float, help="Internal 3D scale for --upscale, e.g. 0.75")
    cli.add_argument("--out")
    cli.add_argument("--frames", type=int, default=180)
    cli.add_argument("--subjects", default="")
    args = cli.parse_args()
    if args.upscale or args.scale is not None:
        if args.mode != "aincrad-frames" or not args.upscale or args.scale is None or not 0 < args.scale < 1:
            cli.error("仅 aincrad-frames 可配对使用 --upscale 和 --scale，比例必须在 0 和 1 之间。")
        if args.mobile and args.upscale == "temporal":
            cli.error("时间超分测试只在 Forward+ 运行。")
    try:
        live() if args.mode == "live" else render(args)
    except (OSError, ValueError, subprocess.SubprocessError, RuntimeError) as error:
        sys.exit(str(error))
