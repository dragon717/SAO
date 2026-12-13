"""Local asset review HTTP service. Start with the launcher at the project root."""
import argparse
import base64
import contextlib
import hashlib
import json
import math
import mimetypes
import os
import re
import shutil
import sqlite3
import subprocess
import tempfile
import threading
import uuid
import webbrowser
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse, unquote

import studio
import packs
from reels import ROOM, valid_source
from catalog import ROOT, DATA, CANDIDATES, MUSIC, discover, godot_binary, source_path, revision, current_revision

HERE = Path(__file__).resolve().parent
WEB = HERE / 'web'
SCENE_FILE = Path(os.environ.get('SAO_GM_SCENE', ROOT / 'art/world/meadow-layout.json'))
CACHE = DATA / 'preview'
WRITE = threading.RLock()
CONVERT = threading.Lock()
ACTIVE = set()
ASSETS = {}


def now():
    return datetime.now(timezone.utc).isoformat(timespec='milliseconds')


def persist(path, data):
    with tempfile.NamedTemporaryFile(dir=str(path.parent), delete=False, mode='w', encoding='utf-8') as f:
        tmp = Path(f.name)
        try:
            json.dump(data, f, ensure_ascii=False, indent=2, allow_nan=False)
            f.write('\n')
            f.flush()
            os.fsync(f.fileno())
        except BaseException:
            tmp.unlink()
            raise
    os.replace(str(tmp), str(path))


def connect():
    return sqlite3.connect(str(DATA / 'ledger.sqlite3'), timeout=8)


def prepare():
    global ASSETS
    CACHE.mkdir(parents=True, exist_ok=True)
    with contextlib.closing(connect()) as db, db:
        db.execute('CREATE TABLE IF NOT EXISTS events (id TEXT PRIMARY KEY, asset TEXT NOT NULL, data TEXT NOT NULL)')
        db.execute('CREATE TABLE IF NOT EXISTS snapshots (note TEXT PRIMARY KEY, jpeg BLOB NOT NULL)')
        db.execute('CREATE INDEX IF NOT EXISTS by_asset ON events(asset)')
        db.execute('CREATE TABLE IF NOT EXISTS decisions (asset TEXT, revision TEXT, status TEXT, PRIMARY KEY(asset,revision))')
        db.execute('CREATE TABLE IF NOT EXISTS choices (target TEXT PRIMARY KEY, candidate TEXT, revision TEXT)')
    ASSETS = catalog()


def catalog():
    assets = discover()
    with contextlib.closing(connect()) as db:
        decisions = {(key, rev): state for key, rev, state in db.execute('SELECT * FROM decisions')}
        for asset in assets.values():
            asset['status'] = decisions.get((asset['id'], asset['revision']), '待审')
        for target, candidate, rev in db.execute('SELECT * FROM choices'):
            if target in assets and candidate in assets and assets[candidate]['revision'] == rev:
                assets[target]['choice'] = candidate
                assets[candidate]['chosen'] = True
    return assets


def decide(body):
    items, status = body.get('items'), body.get('status')
    if not isinstance(items, dict) or not 0 < len(items) <= 500 or status not in ('通过', '退修', '待审', '选用'):
        raise ValueError('请选择资产和审稿状态')
    with WRITE, contextlib.closing(connect()) as db, db:
        db.execute('BEGIN IMMEDIATE')
        assets = discover()
        for key, rev in items.items():
            asset = assets[key]
            if asset['revision'] != rev:
                raise ValueError('资产版本已变化，请刷新后复核')
            if status == '选用':
                if len(items) != 1 or asset.get('target') not in assets:
                    raise ValueError('请在关联正式资源的候选稿上选用')
                db.execute('INSERT OR REPLACE INTO choices VALUES (?,?,?)', (asset['target'], key, rev))
            elif status != '通过':
                db.execute('DELETE FROM choices WHERE candidate=? AND revision=?', (key, rev))
            db.execute('INSERT OR REPLACE INTO decisions VALUES (?,?,?)', (key, rev, '通过' if status == '选用' else status))
            event = entry(asset, 'decision', text=status)
            db.execute('INSERT INTO events VALUES (?,?,?)', (event['id'], key, json.dumps(event, ensure_ascii=False)))
    return {'count':len(items)}


def events(key=None):
    with contextlib.closing(connect()) as db:
        query = db.execute('SELECT data FROM events WHERE asset=? ORDER BY rowid', (key,)) if key else db.execute('SELECT data FROM events ORDER BY rowid')
        items = [json.loads(row[0]) for row in query]
    return sorted(items, key=lambda r: r['at'], reverse=True)


def entry(asset, kind, **props):
    return dict(id=uuid.uuid4().hex, asset=asset['id'], name=asset['name'], revision=asset['revision'],
                at=now(), kind=kind, **props)


def record(event, snapshot=None):
    with contextlib.closing(connect()) as db, db:
        if snapshot:
            event['snapshot']=True
            db.execute('INSERT INTO snapshots VALUES (?,?)', (event['id'], snapshot))
        db.execute('INSERT INTO events VALUES (?,?,?)', (event['id'], event['asset'], json.dumps(event, ensure_ascii=False)))
    return event


def screenshot(note):
    with contextlib.closing(connect()) as db:
        row=db.execute('SELECT jpeg FROM snapshots WHERE note=?',(note,)).fetchone()
    if not row: raise KeyError('snapshot')
    return row[0]


def supplied_snapshot(body):
    if not body.get('snapshot'):
        return None
    image=base64.b64decode(body['snapshot'],validate=True)
    if len(image)>240000 or image[:3]!=b'\xff\xd8\xff':
        raise ValueError('无效的预览截图')
    return image


def coords(value):
    if not isinstance(value, list) or len(value) != 3 or any(type(x) not in (int, float) or not math.isfinite(x) or abs(x)>10000 for x in value):
        raise ValueError('坐标必须为 -10000 至 10000 的有限数值')
    return value


def words(value):
    if not isinstance(value, str) or not 0 < len(value.strip()) <= 5000:
        raise ValueError('请填写 1 至 5000 字')
    return value.strip()


def parent_note(note_id, asset):
    with contextlib.closing(connect()) as db:
        row = db.execute('SELECT data FROM events WHERE id=? AND asset=?', (note_id, asset['id'])).fetchone()
    if row:
        note = json.loads(row[0])
        if note['kind'] == 'note':
            return note
    raise ValueError('对应的修改注释不存在')


def scene_layout():
    return json.loads(SCENE_FILE.read_text(encoding='utf-8'))


def save_scene(body):
    updates=body.get('changes')
    if not isinstance(updates,dict) or not updates or len(updates)>100:
        raise ValueError('请选择要保存的场景实例')
    # Multiple GM ports share the same authoring ledger and serialize scene writes.
    with WRITE, contextlib.closing(connect()) as db, db:
        db.execute('BEGIN IMMEDIATE')
        instances=scene_layout()
        for key,change in updates.items():
            if key not in instances or not isinstance(change,dict):
                raise ValueError('场景实例不存在')
            if coords(change.get('previous'))!=instances[key]['position']:
                raise ValueError(instances[key]['name']+' 已被另一页面修改，请重新加载场景')
            instances[key]['position']=coords(change.get('position'))
        persist(SCENE_FILE,instances)
        return instances


def ai_review(asset, note):
    binary = shutil.which('codex')
    if not binary:
        return record(entry(asset,'error',note=note['id'],text='找不到本机 Codex CLI，可复制任务后回填处理结果'))
    with WRITE:
        if note['id'] in ACTIVE:
            raise ValueError('这条注释正在评审')
        ACTIVE.add(note['id'])
    try:
        with tempfile.TemporaryDirectory() as td:
            output = Path(td) / 'result.txt'
            prompt = ('你是刀剑神域 · 风见原野的资产审稿助手。根据下方审稿记录，给出简短、可执行的中文修改建议和验收方式。'
                      '这次只评审，不修改文件，不声称已修改。材料未展示的效果标明需复核。无需调用工具。\n' +
                      json.dumps({'asset':asset, 'review':note}, ensure_ascii=False))
            args = [binary, 'exec', '--ephemeral', '--skip-git-repo-check', '--sandbox', 'read-only',
                    '--cd', td, '-o', str(output)]
            if note.get('snapshot'):
                image=Path(td)/'preview.jpg'
                image.write_bytes(screenshot(note['id']))
                args.extend(['--image',str(image)])
            elif asset['kind']=='image' and Path(asset['path']).suffix.lower() in {'.jpg','.jpeg','.png','.webp'}:
                args.extend(['--image', str(source_path(asset))])
            args.append('-')
            try:
                proc = subprocess.run(args, input=prompt.encode('utf-8'), stdout=subprocess.DEVNULL,
                                      stderr=subprocess.PIPE, timeout=180, cwd=td)
                if proc.returncode or not output.exists():
                    raise ValueError('本机 Codex 未返回结果，请检查 CLI 登录和网络后重试')
                result = output.read_text(encoding='utf-8').strip()
                if not result: raise ValueError('本机 Codex 返回空结果')
            except (OSError, subprocess.TimeoutExpired, ValueError) as err:
                msg = str(err) if isinstance(err, ValueError) else '本机 Codex 调用超时或启动失败'
                return record(entry(asset, 'error', note=note['id'], text=msg))
            return record(entry(asset, 'review', note=note['id'], text=result[:15000], source='Codex CLI'))
    finally:
        with WRITE:
            ACTIVE.discard(note['id'])


def rendered_preview(asset):
    ext = '.wav' if 'slot' in asset else '.glb'
    script = HERE / 'export_preview.gd'
    key = (asset['id'], asset['revision'], revision(script))
    target = CACHE / (hashlib.sha256(repr(key).encode()).hexdigest() + ext)
    with CONVERT:
        if not target.exists():
            engine = godot_binary()
            if not engine:
                raise ValueError('预览运行时资产需要项目 Godot，请先启动一次桌面游戏或设置 GODOT_BIN')
            with tempfile.TemporaryDirectory(dir=str(CACHE)) as folder:
                draft = Path(folder) / ('preview' + ext)
                proc = subprocess.run([engine, '--headless', '--path', str(ROOT), '--script', str(script),
                                       '--', asset['id'], str(draft)], stdout=subprocess.PIPE,
                                      stderr=subprocess.STDOUT, timeout=35)
                if proc.returncode or not draft.exists():
                    raise ValueError('Godot 未能生成预览，请检查项目引擎与资源导入')
                os.replace(str(draft), str(target))
    return target


def build_label():
    version = re.search(r'config/version="([^"]+)"', (ROOT/'project.godot').read_text(encoding='utf-8'))
    label = 'SAO ' + (version.group(1) if version else '')
    try:
        head = subprocess.check_output(['git','rev-parse','--short','HEAD'], cwd=str(ROOT), stderr=subprocess.DEVNULL)
        dirty = subprocess.check_output(['git','status','--porcelain'], cwd=str(ROOT), stderr=subprocess.DEVNULL)
        return label + ' · ' + head.decode('ascii').strip() + (' · 工作区有改动' if dirty else '')
    except (OSError, subprocess.SubprocessError):
        return label


class Handler(BaseHTTPRequestHandler):
    def send_data(self, body, mime='application/json; charset=utf-8', code=200, extra=()):
        self.send_response(code)
        self.send_header('Content-Type', mime)
        self.send_header('Content-Length', str(len(body)))
        self.send_header('X-Content-Type-Options', 'nosniff')
        if mime.startswith('application/json'):
            self.send_header('Cache-Control', 'no-store')
        for k,v in extra: self.send_header(k,v)
        self.end_headers()
        if self.command!='HEAD':self.wfile.write(body)

    def answer(self, data, code=200):
        self.send_data(json.dumps(data, ensure_ascii=False, allow_nan=False).encode('utf-8'), code=code)

    def media(self, file):
        size = file.stat().st_size
        mime = {'.js':'text/javascript; charset=utf-8', '.gd':'text/plain; charset=utf-8', '.html':'text/html; charset=utf-8', '.txt':'text/plain; charset=utf-8', '.md':'text/plain; charset=utf-8', '.glb':'model/gltf-binary', '.wav':'audio/wav', '.ogg':'audio/ogg', '.gdshader':'text/plain; charset=utf-8', '.tres':'text/plain; charset=utf-8', '.tscn':'text/plain; charset=utf-8', '.gdshaderinc':'text/plain; charset=utf-8'}.get(file.suffix.lower()) or mimetypes.guess_type(str(file))[0] or 'application/octet-stream'
        first, last = 0, size-1
        request_range = self.headers.get('Range')
        if request_range:
            match = re.fullmatch(r'bytes=(\d*)-(\d*)', request_range)
            if match and any(match.groups()):
                a,b = match.groups()
                first = int(a) if a else max(0,size-int(b))
                last = min(int(b),size-1) if a and b else size-1
            else: first = size
            if not 0 <= first <= last < size:
                return self.send_data(b'', code=416, extra=[('Content-Range','bytes */%d'%size)])
        self.send_response(206 if request_range else 200)
        self.send_header('Content-Type', mime)
        self.send_header('X-Content-Type-Options','nosniff')
        self.send_header('Content-Length', str(last-first+1))
        self.send_header('Accept-Ranges','bytes')
        self.send_header('Content-Security-Policy', "default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data: blob:; connect-src 'self' data: blob:; media-src 'self' blob:; object-src 'none'; frame-ancestors 'none'")
        if file.suffix.lower() in ('.html','.js','.css'): self.send_header('Cache-Control','no-cache')
        if request_range: self.send_header('Content-Range', 'bytes %d-%d/%d'%(first,last,size))
        self.end_headers()
        if self.command=='HEAD':return
        with file.open('rb') as f:
            f.seek(first)
            remaining = last-first+1
            while remaining:
                chunk = f.read(min(128*1024,remaining))
                if not chunk: break
                self.wfile.write(chunk)
                remaining -= len(chunk)

    def dispatch(self, post):
        global ASSETS
        port = self.server.server_address[1]
        allowed_hosts = {'localhost:%d'%port, '127.0.0.1:%d'%port}
        host = self.headers.get('Host')
        if host not in allowed_hosts or (post and self.headers.get('Origin') not in (None, 'http://'+host)):
            return self.answer({'error':'仅接受本机同源请求'},403)
        url = urlparse(self.path)
        q = parse_qs(url.query)
        key = q.get('id', [''])[0]
        if not post:
            if url.path == '/api/identity': return self.answer({'project':'sao-asset-gm','root':str(ROOT),'build':build_label(),'screening':True})
            if url.path == '/api/studio/info': return self.answer(studio.info(key))
            if url.path == '/api/studio/job': return self.answer(studio.job(key))
            if url.path == '/api/studio/take':
                studio.receipt(key)
                return self.media(studio.token_dir(key)/'take.mp4')
            if url.path == '/screening':
                return self.send_data(b'',code=302,extra=[('Location','/screening/')])
            if url.path.startswith('/screening/'):
                rel=unquote(url.path[len('/screening/'):]) or 'index.html'
                file=valid_source(ROOM,rel)
                if not file or file.suffix.lower() not in ('.js','.css','.html','.jpg','.png','.webp','.mp4','.webm','.txt','.csv','.md'):raise KeyError('file')
                return self.media(file)
            if unquote(url.path).startswith('/参考/'):
                relative=unquote(url.path)[1:]
                if not any(a['path']==relative and a['role']=='参考原片' for a in ASSETS.values()):raise KeyError('file')
                file=valid_source(ROOT/'参考',relative[3:])
                if not file:raise KeyError('file')
                return self.media(file)
            if url.path=='/README.md':return self.media(ROOT/'README.md')
            if url.path == '/api/scene': return self.answer(scene_layout())
            if url.path == '/api/catalog':
                with WRITE: ASSETS = catalog()
                return self.answer(list(ASSETS.values()))
            if url.path == '/api/history':
                return self.answer(events(key or None))
            if url.path == '/api/note':
                with contextlib.closing(connect()) as db:
                    row=db.execute('SELECT data FROM events WHERE id=?',(key,)).fetchone()
                if not row: raise KeyError('note')
                return self.answer(json.loads(row[0]))
            if url.path == '/api/snapshot':
                return self.send_data(screenshot(key), 'image/jpeg')
            if url.path == '/api/media':
                asset = ASSETS[key]
                if 'slot' in asset or key.startswith('equipment/'):
                    return self.media(rendered_preview(asset))
                return self.media(source_path(asset))
            file = WEB / ('index.html' if url.path=='/' else unquote(url.path[1:]))
            if WEB in file.resolve().parents and file.is_file(): return self.media(file)
            return self.answer({'error':'页面不存在'},404)
        length = int(self.headers.get('Content-Length', '0'))
        if url.path in ('/api/packs/scan','/api/packs/import'):
            if self.headers.get_content_type()!='application/octet-stream' or not 0<length<=64*1024*1024:
                raise ValueError('素材包需在 64 MB 以内')
            raw=self.rfile.read(length)
            if len(raw)!=length:raise ValueError('上传不完整')
            models,reader=packs.scan(raw)
            if url.path.endswith('/scan'):
                return self.answer(dict(reader=reader,files=[k for k,b in models]))
            with WRITE:
                new=packs.import_models(models,q.get('select',[]),words(q.get('source',[''])[0]),
                                        words(q.get('license',[''])[0]),persist)
                ASSETS=catalog()
            return self.answer(dict(assets=new))
        if url.path == '/api/import':
            if self.headers.get_content_type()!='application/octet-stream' or not 0<length<=64*1024*1024:
                raise ValueError('请选择 64 MB 以内的资产文件')
            name = q.get('name',[''])[0]
            group = q.get('group',[''])[0]
            formats = {'sound':MUSIC, 'music':MUSIC, 'art':{'.png','.jpg','.jpeg','.webp','.glb'}, 'motion':{'.mp4','.webm','.glb'}}
            if group not in formats or not name or name.startswith('.') or re.search(r'[/\\:\x00-\x1f]',name) or len(name)>150 or Path(name).suffix.lower() not in formats[group]:
                raise ValueError('文件格式与所选分类不符')
            raw = self.rfile.read(length)
            ext = Path(name).suffix.lower()
            valid = {'.glb':raw[:8]==b'glTF\x02\x00\x00\x00' and len(raw)>=20 and int.from_bytes(raw[8:12],'little')==len(raw) and raw[16:20]==b'JSON',
                     '.jpg':raw[:3]==b'\xff\xd8\xff', '.jpeg':raw[:3]==b'\xff\xd8\xff', '.png':raw[:8]==b'\x89PNG\r\n\x1a\n',
                     '.webp':raw[:4]==b'RIFF' and raw[8:12]==b'WEBP', '.mp4':raw[4:8]==b'ftyp', '.webm':raw[:4]==b'\x1aE\xdf\xa3',
                     '.wav':raw[:4]==b'RIFF' and raw[8:12]==b'WAVE', '.ogg':raw[:4]==b'OggS',
                     '.mp3':raw[:3]==b'ID3' or (len(raw)>2 and raw[0]==255 and raw[1]&224==224)}
            if len(raw)!=length or not valid[ext]: raise ValueError('文件内容与格式不符')
            target = q.get('target', [''])[0]
            source = words(q.get('source',['来源待补'])[0])
            license_text = words(q.get('license',['授权待核实'])[0])
            if target and (target not in ASSETS or ASSETS[target]['role'] != '项目资源'):
                raise ValueError('关联的项目资源已不存在')
            if ext == '.glb':
                size = int.from_bytes(raw[12:16], 'little')
                if size > 8*1024*1024:
                    raise ValueError('模型元数据过大')
                metadata = json.loads(raw[20:20+size])
                if not isinstance(metadata, dict) or not isinstance(metadata.get('asset'), dict):
                    raise ValueError('无效的 GLB 模型')
                if group == 'motion' and not metadata.get('animations'):
                    raise ValueError('该模型没有内嵌动画，可选美术分类')
            with WRITE:
                CANDIDATES.mkdir(parents=True, exist_ok=True)
                key = uuid.uuid4().hex
                with tempfile.TemporaryDirectory(dir=str(DATA)) as temporary:
                    staged = Path(temporary) / 'candidate'
                    staged.mkdir()
                    (staged / name).write_bytes(raw)
                    persist(staged / 'card.json', dict(file=name, group=group, source=source,
                                                      license=license_text, target=target))
                    staged.replace(CANDIDATES / key)
                ASSETS = catalog()
            return self.answer({'id':'candidate/'+key})
        if self.headers.get_content_type()!='application/json' or not 0<length<400000:
            raise ValueError('需要有效的 JSON 请求')
        body = json.loads(self.rfile.read(length).decode('utf-8'))
        if not isinstance(body, dict): raise ValueError('无效记录')
        if url.path == '/api/studio/render':return self.answer(studio.render(body),202)
        if url.path == '/api/studio/apply':return self.answer(studio.apply(body))
        if url.path == '/api/studio/play':return self.answer(studio.launch(body.get('name')))
        if url.path == '/api/scene': return self.answer(save_scene(body))
        if url.path == '/api/decision': return self.answer(decide(body))
        if url.path not in ('/api/note','/api/review','/api/result'): return self.answer({'error':'操作不存在'},404)
        a = ASSETS[body['asset']]
        if url.path == '/api/note':
            if body.get('revision') != current_revision(a):
                raise ValueError('资产版本已变化，请刷新后重新记录')
            context = body.get('context', {})
            if not isinstance(context, dict): raise ValueError('无效的复现信息')
            context = {k: words(v) for k,v in context.items() if k in ('build','scene','device','steps','expected','moment') and v}
            t = body.get('time')
            if t is not None and (type(t) not in (float,int) or not math.isfinite(t) or t<0):
                raise ValueError('无效的时间点')
            view=body.get('view')
            if view is not None:
                if not isinstance(view,dict): raise ValueError('无效的预览视角')
                surface=view.get('surface', 'material')
                if surface not in ('material','clay','wire'):raise ValueError('无效的模型检查模式')
                view={'eye':coords(view.get('eye')), 'target':coords(view.get('target')), 'surface':surface}
            shot=studio.annotate(body,ASSETS) if 'shot' in body else None
            if shot:
                t=shot['sourceTime'] if a['id'].startswith('reel/') else None
                context['moment']='%s · F%d · %.3f 秒'%(shot['beat'],shot['frame'],shot['sourceTime'])
                context['scene']=shot['title']+' · '+shot['role']+' · '+shot['version']
            note=entry(a,'note',text=words(body.get('text')),time=t,view=view,context=context,path=a['path'])
            if shot:note['shot']=shot
            return self.answer(record(note,supplied_snapshot(body)))
        if url.path in ('/api/result','/api/review'):
            note = parent_note(body['note'], a)
            if url.path == '/api/review': return self.answer(ai_review(a,note))
            source='Codex' if body.get('source')=='Codex' else '人工回填'
            return self.answer(record(entry(a, 'result', note=note['id'], text=words(body.get('text')), source=source),
                                      supplied_snapshot(body)))
        self.answer({'error':'操作不存在'},404)

    def run(self, post):
        try: self.dispatch(post)
        except (BrokenPipeError, ConnectionResetError): pass
        except KeyError: self.answer({'error':'找不到该资产或缺少字段'},404)
        except (ValueError, TypeError, subprocess.TimeoutExpired) as err: self.answer({'error':str(err)},400)
        except Exception as err:
            print(repr(err), flush=True)
            self.answer({'error':'无法读取或保存，请查看启动窗口'},500)

    def do_HEAD(self): self.run(False)
    def do_GET(self): self.run(False)
    def do_POST(self): self.run(True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--port', type=int, default=46173)
    parser.add_argument('--open', action='store_true')
    args = parser.parse_args()
    prepare()
    with ThreadingHTTPServer(('127.0.0.1',args.port), Handler) as http:
        url = 'http://127.0.0.1:%d/screening/' % args.port
        print('刀剑神域 · 风见原野 · 资产 GM  '+url, flush=True)
        if args.open: webbrowser.open(url)
        http.serve_forever()


if __name__=='__main__': main()
