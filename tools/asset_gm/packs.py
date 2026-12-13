"""Review ordinary, self-contained artist archives in memory.

Only selected GLB data is written, into a fresh, random candidate directory.
No archives, scripts, paths inside the package or external glTF buffers are
ever executed or installed. macOS supplies libarchive, ZIP is portable.
"""
import ctypes as C
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import re
import stat
import struct
import sys
import tempfile
import uuid
import zipfile

from catalog import CANDIDATES, DATA

MAX_FILE = 48 * 1024 * 1024
MAX_TOTAL = 128 * 1024 * 1024
MAX_ENTRIES = 768


def allowed(name, size):
    name = name.replace('\\','/')
    path = PurePosixPath(name)
    if path.is_absolute() or '..' in path.parts or re.search(r'[\x00-\x1f:]',name):
        raise ValueError('包内包含不安全的路径')
    if not path.name or any(p.startswith('.') or p=='__MACOSX' for p in path.parts):return False
    if path.suffix.lower()!='.glb':return False
    if not 20<=size<=MAX_FILE or len(path.name.encode('utf-8'))>220:raise ValueError('模型超过限制或文件名过长')
    return True


def archive_files(raw, lib):
    ptr=C.c_void_p
    def proc(name, result, *arguments):
        fn=getattr(lib,'archive_'+name)
        fn.restype=result
        fn.argtypes=arguments
        return fn
    create=proc('read_new',ptr)
    clear=proc('read_free',C.c_int,ptr)
    start=proc('read_open_memory',C.c_int,ptr,ptr,C.c_size_t)
    advance=proc('read_next_header',C.c_int,ptr,C.POINTER(ptr))
    read_data=proc('read_data',C.c_ssize_t,ptr,ptr,C.c_size_t)
    name=proc('entry_pathname_utf8',C.c_char_p,ptr)
    size=proc('entry_size',C.c_int64,ptr)
    kind=proc('entry_filetype',C.c_uint,ptr)
    hard=proc('entry_hardlink',C.c_char_p,ptr)
    lock=proc('entry_is_encrypted',C.c_int,ptr)
    arc=create()
    if not arc:raise ValueError('无法打开素材包')
    try:
        for fmt in ['format_zip','format_tar','format_7zip','filter_gzip','filter_xz']:
            proc('read_support_'+fmt,C.c_int,ptr)(arc)
        if start(arc,raw,len(raw))!=0:raise ValueError('仅支持普通 ZIP、TAR、7z 格式的美术素材包')
        total=0
        item=ptr()
        for i in range(MAX_ENTRIES+1):
            code=advance(arc,C.byref(item))
            if code==1:return
            if code<0:raise ValueError('素材包头或文件名无效')
            if i==MAX_ENTRIES:raise ValueError('素材包条目过多')
            if not stat.S_ISREG(kind(item)) or hard(item):continue
            if lock(item)>0:raise ValueError('不支持加密素材包')
            label=(name(item) or b'').decode('utf8')
            length=size(item)
            if length<0: raise ValueError('包内文件缺少长度')
            total+=length
            if total>MAX_TOTAL:raise ValueError('素材包展开后超过 128 MB')
            if not allowed(label,length): continue
            content=bytearray(length)
            block=(C.c_char*length).from_buffer(content)
            cursor=0
            while cursor<length:
                n=read_data(arc,C.byref(block,cursor),length-cursor)
                if n<=0:raise ValueError('包内模型数据不完整')
                cursor+=n
            yield label,bytes(content)
    finally: clear(arc)


def zip_files(raw):
    try:
        with zipfile.ZipFile(io.BytesIO(raw)) as archive:
            entries=archive.infolist()
            if len(entries)>MAX_ENTRIES or sum(x.file_size for x in entries)>MAX_TOTAL:
                raise ValueError('包内条目过多或超过 128 MB')
            for item in entries:
                if item.is_dir() or stat.S_ISLNK(item.external_attr>>16):continue
                if item.flag_bits & 1: raise ValueError('不支持加密素材包')
                if allowed(item.filename,item.file_size):yield item.filename,archive.read(item)
    except (zipfile.BadZipFile,NotImplementedError) as e:
        raise ValueError('请选择普通 ZIP 素材包') from e


def inspect_model(data):
    if data[:8]!=b'glTF\x02\x00\x00\x00' or data[16:20]!=b'JSON' or int.from_bytes(data[8:12],'little')!=len(data):
        raise ValueError('包中存在无效的 GLB')
    end=20+struct.unpack_from('<I',data,12)[0]
    if end>min(len(data),8*1024*1024):raise ValueError('模型数据长度不正确')
    meta=json.loads(data[20:end])
    if not isinstance(meta,dict) or not isinstance(meta.get('asset'),dict) or not meta.get('nodes'):
        raise ValueError('找不到模型节点')
    if any(x.get('uri') for k in ['buffers','images'] for x in meta.get(k,[])):
        raise ValueError('请把外部贴图和缓冲区一同嵌入 GLB')
    try:
        joints=set(j for skin in meta.get('skins',[]) for j in skin['joints'])
        actions=[m.get('name') or '动作 %d'%(i+1) for i,m in enumerate(meta.get('animations',[]))]
    except (KeyError,AttributeError,TypeError) as e:
        raise ValueError('无法读取骨架和动作') from e
    return dict(skeleton=len(joints),clips=actions,meshes=len(meta.get('meshes',[])))


def scan(raw):
    library=None
    if sys.platform=='darwin':
        try:library=C.CDLL('/usr/lib/libarchive.dylib')
        except OSError:pass
    source=archive_files(raw,library) if library else zip_files(raw)
    files=[]
    seen=set()
    for name,content in source:
        digest=hashlib.sha256(content).hexdigest()
        if digest in seen: continue
        seen.add(digest)
        if len(files)>=64:raise ValueError('一次最多审看 64 个模型')
        files.append((dict(path=name,hash=digest,size=len(content),**inspect_model(content)),content))
    if not files:raise ValueError("没有可导入的独立 GLB 素材")
    return files,'libarchive' if library else 'ZIP'


def import_models(files,selection,origin,license_text,persist):
    selected=set(selection)
    if not selected or len(selected)>28 or not selected.issubset({i['hash'] for i,b in files}):
        raise ValueError('先选 1 至 28 个列出的项目')
    created=[]
    CANDIDATES.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory(dir=str(DATA)) as folder:
        stage=Path(folder)
        for info,content in files:
            if info['hash'] not in selected:continue
            uid=uuid.uuid4().hex
            place=stage/uid
            place.mkdir()
            name=PurePosixPath(info['path'].replace('\\','/')).name
            (place/name).write_bytes(content)
            persist(place/'card.json',dict(file=name,group='art',target='',source=origin+' · '+info['path'],
                                           license=license_text,sha256=info['hash']))
            created.append(uid)
        for uid in created:(stage/uid).rename(CANDIDATES/uid)
    return ['candidate/'+uid for uid in created]
