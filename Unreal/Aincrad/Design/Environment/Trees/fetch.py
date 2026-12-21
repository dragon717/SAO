"""Retrieve the CC0 source data by its pinned official URL. No runtime I/O."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

sources=json.loads(Path(__file__).with_name('sources.json').read_text(encoding="utf8"))

def matches(file, expected):
    return (file.exists() and file.stat().st_size==expected['size'] and
            hashlib.sha256(file.read_bytes()).hexdigest()==expected['sha256'])

for name,data in sources.items():
    assert Path(name).name==name and data['url'].startswith('https://dl.polyhaven.org/')
    path=Path(name)
    if not matches(path,data):
        if '--offline' in sys.argv:
            raise SystemExit('Missing or incorrect geometry / texture: '+name)
        part=path.with_suffix(path.suffix+'.partial')
        subprocess.run(['curl','--fail','--location','--proto','=https','--retry','3',
                        '--max-time','480','--output',str(part),data['url']],check=True)
        if not matches(part,data):raise SystemExit('Incomplete download: '+name)
        part.replace(path)
    print('verified',name)
