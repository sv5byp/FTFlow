"""Create a local-test archive only. Never publish or modify a release."""
from pathlib import Path
import os,shutil,hashlib,json,tarfile,subprocess
source=Path('source/r301-source');root=Path('linux-preview/FTFlow-Linux-preview-01');root.mkdir(parents=True,exist_ok=True)
shutil.copy2('linux-build/bin/FTFlowLinuxProbe',root/'FTFlow')
for name in ['model.onnx','model.onnx.json','LICENSE']:
 p=source/'decoders/e04'/name
 if p.is_file():dest=root/'decoders/e04'/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
runtime=root/'decoders/e04/runtime';runtime.mkdir(parents=True,exist_ok=True)
for name in ['libonnxruntime.so.1.20.1','ONNXRUNTIME-LINUX-LICENSE']:
 shutil.copy2(source/'decoders/e04/runtime'/name,runtime/name)
for dirname in ['help','third_party/e04']:
 p=source/dirname
 if p.is_dir():shutil.copytree(p,root/dirname,dirs_exist_ok=True)
for p in source.iterdir():
 if p.is_file() and any(word in p.name.upper() for word in ['LICENSE','COPYING','CREDITS']):shutil.copy2(p,root/p.name)
for name in ['settings','log']: (root/name).mkdir(exist_ok=True)
base='https://raw.githubusercontent.com/sv5byp/FTFlow/'+os.environ['GITHUB_SHA']+'/linux-port/'
import urllib.request
for name in ['overlay-manifest.json','apply-overlay.py','README-LINUX-PREVIEW.txt']:
 data=urllib.request.urlopen(base+name).read();(root/name).write_bytes(data)
manifest=json.loads((root/'overlay-manifest.json').read_text())
for item in manifest['changes']:
 dest=root/'source-overlay'/item['path'];dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes((source/item['path']).read_bytes())
(root/'SOURCE.txt').write_text('Base source: https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip\nSHA256 d2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5\nLinux overlay commit: '+os.environ['GITHUB_SHA']+'\nThe full modified overlay is in source-overlay; replace the listed source files over the base archive.\nGPL-3.0-or-later; original third-party notices apply.\n')
(root/'start-FTFlow.sh').write_text('''#!/bin/sh
set -eu
appdir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ "$(uname -m)" != x86_64 ]; then echo "This preview requires Linux x86_64." >&2; exit 1; fi
if [ ! -w "$appdir" ]; then echo "Extract this preview into a writable folder in your home directory." >&2; exit 1; fi
cd "$appdir"
export FTFLOW_DISABLE_UPDATE_CHECKS=1
exec "$appdir/FTFlow" "$@"
''')
os.chmod(root/'start-FTFlow.sh',0o755);os.chmod(root/'FTFlow',0o755)
(root/'BUILD.json').write_text(json.dumps({'preview':'Linux preview 01','base':'r301','commit':os.environ['GITHUB_SHA'],'target':'Ubuntu 22.04 x86_64','published':False,'hardware_validated':False,'runtime_dependencies':'System Qt5/ALSA/PulseAudio/FFTW; see README','clock':'Read-only system time status'},indent=2))
hashes=[]
for p in sorted(root.rglob('*')):
 if p.is_file():hashes.append(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.relative_to(root).as_posix())
(root/'SHA256SUMS').write_text('\n'.join(hashes)+'\n')
archive=Path('FTFlow-r301-linux-x86_64-preview-01.tar.gz')
with tarfile.open(archive,'w:gz') as t:t.add(root,arcname=root.name)
digest=hashlib.sha256(archive.read_bytes()).hexdigest();Path(str(archive)+'.sha256').write_text(digest+'  '+archive.name+'\n')
Path('probe-logs/package.json').write_text(json.dumps({'name':archive.name,'sha256':digest,'bytes':archive.stat().st_size,'commit':os.environ['GITHUB_SHA']},indent=2))
print('Created local-test Linux archive:',archive,digest,archive.stat().st_size)
