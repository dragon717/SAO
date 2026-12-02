"""Launch an isolated Godot desktop instance or deploy it to a paired Vision Pro."""
import contextlib
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import signal
import socket
import subprocess
import sys
import tempfile
import time
import zipfile

PROJECT = Path(__file__).resolve().parents[2]
SUPPORT = Path.home() / "Library/Application Support/SAO"
ENGINE_DIR = Path(os.environ.get("SAO_GODOT_DIR", SUPPORT / "Godot/4.8-rc1")).expanduser()
ENGINE = ENGINE_DIR / "Godot.app/Contents/MacOS/Godot"
CACHE = Path.home() / "Library/Caches/SAO-Godot/4.8-rc1"
HASHES = json.loads(Path(__file__).with_name("release.json").read_text(encoding="utf-8"))


@contextlib.contextmanager
def launch_lock(name):
    CACHE.mkdir(parents=True, exist_ok=True)
    with (CACHE / (name + ".lock")).open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        yield


def download(suffix):
    name = "Godot_v4.8-rc1_" + suffix
    archive = CACHE / name
    expected = HASHES[suffix]

    def matches(path):
        digest = hashlib.sha256()
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        return digest.hexdigest() == expected

    if archive.is_file() and matches(archive):
        return archive
    print("首次启动，正在下载并校验 " + name, flush=True)
    partial = archive.with_name(name + ".part")
    url = "https://github.com/godotengine/godot-builds/releases/download/4.8-rc1/" + name
    subprocess.run(["curl", "-fL", "--retry", "3", "--continue-at", "-", "-o", partial, url], check=True)
    if not matches(partial):
        partial.unlink()
        raise RuntimeError("Godot 下载校验失败，请重新启动。")
    partial.replace(archive)
    return archive


def ensure_engine():
    with launch_lock("engine"):
        if ENGINE.is_file():
            return
        suffix = "macos.arm64.zip" if platform.machine() == "arm64" else "macos.x86_64.zip"
        archive = download(suffix)
        ENGINE_DIR.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=ENGINE_DIR) as folder:
            subprocess.run(["ditto", "-x", "-k", archive, folder], check=True)
            bundle = Path(folder) / "Godot.app"
            if not (bundle / "Contents/MacOS/Godot").is_file():
                raise RuntimeError("压缩包中未找到 Godot.app。")
            bundle.rename(ENGINE_DIR / bundle.name)
        (ENGINE_DIR / "_sc_").touch()


def ensure_vision_template():
    target = ENGINE_DIR / "editor_data/export_templates/4.8.rc1/visionos.zip"
    with launch_lock("templates"):
        if target.is_file():
            return
        archive = download("export_templates.tpz")
        target.parent.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(archive) as source, source.open("templates/visionos.zip") as item:
            with target.with_suffix(".part").open("wb") as dest:
                shutil.copyfileobj(item, dest)
        target.with_suffix(".part").replace(target)


def loopback_available(port):
    with socket.socket() as probe:
        try:
            probe.bind(("127.0.0.1", port))
        except OSError as exc:
            if exc.errno == errno.EADDRINUSE:
                return False
            raise
        return True


def listeners(port):
    result = subprocess.run(["/usr/sbin/lsof", "-nP", "-iTCP:" + str(port), "-sTCP:LISTEN",
                             "-Fpn"], capture_output=True, text=True)
    if result.returncode not in (0, 1) or result.stderr.strip() and not result.stdout:
        raise RuntimeError("无法查询端口占用者：" + result.stderr.strip())
    owners = set()
    pid = None
    for line in result.stdout.splitlines():
        if line.startswith("p"):
            pid = int(line[1:])
        elif line in ("n*:" + str(port), "n127.0.0.1:" + str(port)) and pid is not None:
            owners.add(pid)
    return owners


def release_port(port):
    if loopback_available(port):
        return
    owners = listeners(port)
    if not owners and not loopback_available(port):
        raise RuntimeError(f"端口 {port} 正被占用，当前用户无法识别监听进程。")
    print(f"正在释放端口 {port}，占用进程 {sorted(owners)}。", flush=True)
    for sig, timeout in [(signal.SIGTERM, 3), (signal.SIGKILL, 2)]:
        for pid in owners & listeners(port):
            if pid <= 1 or pid == os.getpid():
                raise RuntimeError(f"无法停止系统进程 {pid}。")
            with contextlib.suppress(ProcessLookupError):
                os.kill(pid, sig)
        until = time.monotonic() + timeout
        while time.monotonic() < until:
            if loopback_available(port):
                return
            time.sleep(.12)
    raise RuntimeError(f"端口 {port} 仍被占用，启动已停止。")


def start_desktop():
    mode = sys.argv[2:]
    if mode not in ([], ["--glass-lab"], ["--sorcery-lab"]):
        raise ValueError("未知的本地试玩入口。")
    port = int(os.environ.get("SAO_LAUNCH_PORT", "46172"))
    if not 1024 <= port <= 65535:
        raise ValueError("SAO_LAUNCH_PORT 需要是 1024 到 65535 的端口号。")
    with launch_lock("desktop"):
        ensure_engine()
        subprocess.run([ENGINE, "--headless", "--path", PROJECT, "--import"], check=True)
        release_port(port)
        logs = Path.home() / "Library/Logs/SAO"
        logs.mkdir(parents=True, exist_ok=True)
        path = logs / "desktop.log"
        with path.open("w", encoding="utf-8") as log:
            proc = subprocess.Popen([ENGINE, "--path", PROJECT, "--", f"--sao-instance-port={port}", *mode],
                                    stdin=subprocess.DEVNULL, stdout=log, stderr=log, start_new_session=True)
        until = time.monotonic() + 90
        while time.monotonic() < until and proc.poll() is None:
            if proc.pid in listeners(port):
                print(f"SAO 已启动，PID {proc.pid}，本机端口 {port}。")
                return
            time.sleep(.2)
        if proc.poll() is None:
            proc.terminate()
        raise RuntimeError(f"游戏未完成启动，请查看 {path}。")


if __name__ == "__main__":
    try:
        {"engine": ensure_engine, "desktop": start_desktop, "template": ensure_vision_template}[sys.argv[1]]()
    except (KeyError, IndexError, OSError, ValueError, RuntimeError, subprocess.SubprocessError, zipfile.BadZipFile) as exc:
        sys.exit(str(exc))
