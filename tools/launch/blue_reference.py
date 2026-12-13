"""Serve only the separate, unmodified local reference. No public listener."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import subprocess
import webbrowser

ROOT = Path(__file__).resolve().parents[2] / "参考/beyond-the-blue"


class LocalSource(SimpleHTTPRequestHandler):
    def send_head(self):
        p = Path(self.translate_path(self.path))
        if p == ROOT:
            p = ROOT / "index.html"
        if not p.is_file() or p.resolve() != p or p.relative_to(ROOT).as_posix() not in self.server.allowed:
            self.send_error(404)
            return None
        return super().send_head()


def server():
    if not (ROOT / 'index.html').is_file():
        raise SystemExit("没有找到本地参考，请查看 docs/原野对照/海上列车.md。")
    files = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '-z']).decode('utf8')
    http = ThreadingHTTPServer(('127.0.0.1', 0), partial(LocalSource, directory=str(ROOT)))
    http.allowed = set(files.split('\0'))
    return http


if __name__ == '__main__':
    with server() as http:
        url = 'http://127.0.0.1:%d/' % http.server_port
        print('本地对照 · 向着更远的地方', url, '关闭这个窗口后停止预览。', flush=True)
        webbrowser.open(url)
        try:
            http.serve_forever()
        except KeyboardInterrupt:
            pass
