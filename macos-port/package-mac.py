"""Self-contained macOS trial DMG. No releases or updater writes."""
from pathlib import Path
import os,subprocess,shutil,hashlib,json,plistlib,zipfile,html,tarfile,io,urllib.request,re,struct
arch=os.environ['FTFLOW_ARCH'];name='FTFlow-r301-Mac-test1-'+arch
stage=Path('dmg-stage');assert not stage.exists();stage.mkdir()
app=stage/'FTFlow.app';shutil.copytree('mac-build/bin/FTFlow.app',app,symlinks=True)
res=app/'Contents/Resources';res.mkdir(parents=True,exist_ok=True)
frameworks=app/'Contents/Frameworks';frameworks.mkdir(parents=True,exist_ok=True)
src=Path('source/r301-source');guide=Path('macos-port/README-MAC-TEST.txt').read_text()
def run(*a):
 try:return subprocess.check_output(list(map(str,a)),text=True,stderr=subprocess.STDOUT)
 except subprocess.CalledProcessError as e:
  print(e.output,flush=True);raise
def copy(s,d):d.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(s,d)
run('macdeployqt',app,'-always-overwrite','-verbose=2','-no-strip','-libpath='+os.environ['FTFLOW_MAC_DEPS']+'/lib')
brew_prefix=Path(run('brew','--prefix').strip())
origins={};brew_roots=set()
magic={b'\xcf\xfa\xed\xfe',b'\xce\xfa\xed\xfe',b'\xca\xfe\xba\xbe',b'\xca\xfe\xba\xbf'}
def macho(p):
 if p.is_file() and not p.is_symlink():
  with p.open('rb') as f:header=f.read(256)
  if header[:4] in [b'\xcf\xfa\xed\xfe',b'\xce\xfa\xed\xfe']:return True
  if header[:4] in [b'\xca\xfe\xba\xbe',b'\xca\xfe\xba\xbf']:
   count=struct.unpack_from('>I',header,4)[0];step=32 if header[:4]==b'\xca\xfe\xba\xbf' else 20
   return 1<=count<=8 and len(header)>=8+count*step and all(struct.unpack_from('>I',header,8+i*step)[0] in [0x1000007,0x100000c] for i in range(count))
 return False
def paths(p):
 lines=run('otool','-l',p).splitlines();return [lines[i+2].strip().split('path ',1)[1].split(' (offset',1)[0] for i,l in enumerate(lines) if l.strip()=='cmd LC_RPATH']
def expand(t,p):return t.replace('@loader_path',str(p.parent)).replace('@executable_path',str(app/'Contents/MacOS'))
def system(t):return t.startswith(('/usr/lib/','/System/Library/','/Library/Apple/System/Library/'))
# macdeployqt handles frameworks; close any remaining ordinary dylib dependency.
for iteration in range(8):
 changed=False
 for p in list(app.rglob('*')):
  if not macho(p):continue
  identities=run('otool','-D',p).splitlines()[1:]
  for l in run('otool','-L',p).splitlines()[1:]:
   dep=l.strip().split(' (compatibility',1)[0]
   if dep in identities:continue
   if not dep or system(dep):continue
   candidates=[]
   if dep.startswith('@rpath/'):
    tail=dep[len('@rpath/'):];candidates=[frameworks/tail]+[Path(expand(r,p))/tail for r in paths(p)]+[Path(os.environ['FTFLOW_MAC_DEPS'])/'lib'/tail]
    if p.resolve() in origins:candidates.append(origins[p.resolve()].parent/tail)
    candidates+=sorted((brew_prefix/'opt').glob('*/lib/'+tail))
   else:candidates=[Path(expand(dep,p))]
   resolved=next((x for x in candidates if x.exists()),None)
   if resolved is None:raise RuntimeError(('Unresolved dependency',str(p),dep,list(map(str,candidates))))
   resolved=resolved.resolve()
   if resolved.is_relative_to(app.resolve()):target=resolved
   else:
    assert '.framework/' not in str(resolved),('Unbundled framework',resolved)
    target=frameworks/resolved.name
    if not target.exists():
     copy(resolved,target);origins[target.resolve()]=resolved
     run('install_name_tool','-id','@rpath/'+target.name,target);changed=True
     parts=resolved.parts
     if 'Cellar' in parts:brew_roots.add(Path(*parts[:parts.index('Cellar')+3]))
   relative=target.resolve().relative_to(frameworks.resolve()).as_posix() if target.resolve().is_relative_to(frameworks.resolve()) else None
   if relative:
    new='@executable_path/../Frameworks/'+relative
    if dep!=new:run('install_name_tool','-change',dep,new,p);changed=True
 if not changed:break
else:raise RuntimeError('Dependency closure did not settle')
copy(src/'settings/database/cty.dat',res/'settings/database/cty.dat')
for n in ['model.onnx','model.onnx.json','LICENSE']:
 p=src/'decoders/e04'/n
 if p.is_file():copy(p,res/'decoders/e04'/n)
ort=src/'decoders/e04/runtime/libonnxruntime.1.20.1.dylib';copy(ort,res/'decoders/e04/runtime'/ort.name)
for n in ['LICENSE','ThirdPartyNotices.txt']:copy(Path('onnxruntime-osx-universal2-1.20.1')/n,res/'third_party/onnxruntime'/n)
for n in ['help','third_party/e04','third_party/boost-mac']:
 if (src/n).is_dir():shutil.copytree(src/n,res/n,dirs_exist_ok=True)
for p in src.iterdir():
 if p.is_file() and any(s in p.name.upper() for s in ['LICENSE','COPYING','CREDITS']):copy(p,res/p.name)
for s in ['portaudio-19.7.0/LICENSE.txt','fftw-3.3.10/COPYING']:
 p=Path(s);assert p.exists(),s;copy(p,res/'third_party'/p.parent.name/p.name)
(res/'third_party/BUILD-SOURCES.txt').write_text('Qt: https://download.qt.io/official_releases/qt/ and https://github.com/qt/qt5\nQt is dynamically linked, LGPL; corresponding Qt licences are bundled in Frameworks.\nPortAudio v19.7.0: https://github.com/PortAudio/portaudio/tree/v19.7.0\nFFTW 3.3.10 GPL: https://www.fftw.org/fftw-3.3.10.tar.gz\nONNX Runtime 1.20.1 MIT: https://github.com/microsoft/onnxruntime/releases/tag/v1.20.1\nOriginal FTFlow and decoder licences remain applicable.\n')
qt=Path(run('qmake','-query','QT_INSTALL_PREFIX').strip())
license_dir=res/'third_party/Qt';license_dir.mkdir(parents=True,exist_ok=True)
licenses=list(qt.glob('LICENSE*'))+list(qt.glob('licenses/*'))
for p in licenses:
 if p.is_file():copy(p,license_dir/p.name)
# Copy baseline LGPL text if SDK/bottle omits its distribution licence text.
for p in src.rglob('*'):
 if p.is_file() and p.name.upper().startswith(('LICENSE.LGPL','LGPL','COPYING.LESSER')):copy(p,license_dir/p.name)
for filename in ['LICENSE.LGPL3','LICENSE.GPL3','LGPL_EXCEPTION.txt']:
 url='https://raw.githubusercontent.com/qt/qtbase/v5.15.2/'+filename
 import urllib.request
 try:(license_dir/filename).write_bytes(urllib.request.urlopen(url,timeout=60).read())
 except Exception:
  if filename!='LGPL_EXCEPTION.txt':raise
page='<!doctype html><meta charset="utf-8"><h1>FTFlow macOS test</h1><pre style="white-space:pre-wrap">'+html.escape(guide)+'</pre>'
for n in ['url_help/en/help_en.html','url_help/ru/help_ru.html','url_proc/hvmsproc_en.html','url_about/about_en.html']:
 p=res/'settings/resources'/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(page)
iconset=Path('FTFlow.iconset');iconset.mkdir()
for size in [16,32,128,256,512]:
 for scale in [1,2]:
  run('sips','-z',size*scale,size*scale,src/'src/pic/ms_ico.png','--out',iconset/('icon_'+str(size)+'x'+str(size)+('@2x' if scale==2 else '')+'.png'))
run('iconutil','-c','icns',iconset,'-o',res/'FTFlow.icns')
(res/'README-MAC-TEST.txt').write_text(guide)
# Preserve notices and exact Homebrew formula/source metadata for transitive
# dynamically linked libraries. Never ship a dependency without its notices.
for p in app.rglob('*.dylib'):
 if p.name.startswith(('libfftw3','libportaudio')):continue
 for original in (brew_prefix/'opt').glob('*/lib/'+p.name):
  parts=original.resolve().parts
  if 'Cellar' in parts:brew_roots.add(Path(*parts[:parts.index('Cellar')+3]))
notice_audit=[]
for root in sorted(brew_roots):
 formula=root.parent.name;dest=res/'third_party/homebrew'/formula
 for base in [root,root/'share/doc'/formula,root/'share/doc',root/'share/licenses']:
  if not base.exists():continue
  for p in base.rglob('*'):
   if p.is_file() and any(word in p.name.upper() for word in ['LICENSE','LICENCE','COPYING','COPYRIGHT','AUTHORS','NOTICE','FTL.TXT','GPL']):copy(p,dest/p.relative_to(root))
 metadata=json.loads(run('brew','info','--json=v2',formula))
 dest.mkdir(parents=True,exist_ok=True);(dest/'formula-and-sources.json').write_text(json.dumps(metadata,indent=2))
 recipe=root/'.brew'/(formula+'.rb')
 if recipe.is_file():copy(recipe,dest/recipe.name)
 def is_notice(n):return any(word in Path(n).name.upper() for word in ['LICENSE','LICENCE','COPYING','COPYRIGHT','NOTICE','FTL.TXT','GPL'])
 notices=[p.relative_to(dest).as_posix() for p in dest.rglob('*') if p.is_file() and is_notice(p.name)]
 if not notices:
  upstream=metadata['formulae'][0]['urls']['stable'];url=upstream['url'];expected=upstream['checksum']
  if recipe.is_file():
   pinned=re.search(r'^\s*url\s+"([^"\n]+)".*?^\s*sha256\s+"([a-f0-9]{64})"',recipe.read_text(),re.M|re.S)
   if pinned:url,expected=pinned.groups()
  (dest/'notice-source.json').write_text(json.dumps({'url':url,'sha256':expected,'installed_version':root.name},indent=2))
  assert url.startswith('https://') and len(expected)==64,('Unpinned source archive',formula)
  with urllib.request.urlopen(url,timeout=120) as response:data=response.read(200*1024*1024+1)
  assert len(data)<=200*1024*1024 and hashlib.sha256(data).hexdigest()==expected,(formula,'source archive checksum')
  files=[]
  if zipfile.is_zipfile(io.BytesIO(data)):
   with zipfile.ZipFile(io.BytesIO(data)) as archive:
    files=[(i.filename,archive.read(i)) for i in archive.infolist() if not i.is_dir() and i.file_size<5*1024*1024 and is_notice(i.filename)]
  else:
   with tarfile.open(fileobj=io.BytesIO(data),mode='r:*') as archive:
    files=[(i.name,archive.extractfile(i).read()) for i in archive.getmembers() if i.isfile() and i.size<5*1024*1024 and is_notice(i.name)]
  for filename,content in files:
   relative=Path(filename);assert not relative.is_absolute() and '..' not in relative.parts
   target=dest/'upstream-source-notices'/relative;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(content)
  notices=[p.relative_to(dest).as_posix() for p in dest.rglob('*') if p.is_file() and is_notice(p.name)]
 if not notices:raise RuntimeError(('Bundled dependency has no distributed licence text',formula,str(root)))
 notice_audit.append({'formula':formula,'version':root.name,'notices':notices})
Path('probe-logs/dependency-notices.json').write_text(json.dumps(notice_audit,indent=2))
provenance=json.loads(Path('probe-logs/runtime-provenance.json').read_text())
copy(Path('probe-logs/runtime-provenance.json'),res/'third_party/onnxruntime/runtime-provenance.json')
manifest=json.loads(Path('macos-port/overlay-manifest.json').read_text())
source=Path(name+'-source-overlay.zip')
with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED) as z:
 for p in sorted(Path('macos-port').rglob('*')):
  if p.is_file():z.write(p,p.as_posix())
 z.write(src/'src/Rtty148/E04/runtime_macos_hash.h','generated/runtime_macos_hash.h')
 z.writestr('SOURCE.txt','Base: https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip\nSHA256 d2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5\nOverlay commit '+os.environ['GITHUB_SHA']+'\nRebuild instructions: macos-port/build.sh and macos-probe workflow at this commit. Generated runtime hash captures the ad-hoc-signed vendor library; original archive and library pins are in prepare-deps.py.\n')
copy(source,res/'source'/source.name)
for p in app.rglob('*'):
 if macho(p):
  arches=run('lipo','-archs',p).strip().split();assert arch in arches,(str(p),arches)
  if p!=res/'decoders/e04/runtime'/ort.name:
   own=run('otool','-D',p).splitlines()[1:]
   if any(x.startswith('/') and not system(x) for x in own):run('install_name_tool','-id','@loader_path/'+p.name,p)
# Sign leaf objects before frameworks and the outer application. Signing its
# main executable first makes codesign validate still-unsigned nested plug-ins.
for p in sorted(app.rglob('*'),key=lambda p:-len(p.parts)):
 if macho(p) and p!=res/'decoders/e04/runtime'/ort.name and p!=app/'Contents/MacOS/FTFlow':run('codesign','--force','--sign','-',p)
for p in sorted(app.rglob('*.framework'),key=lambda p:-len(p.parts)):run('codesign','--force','--sign','-',p)
run('codesign','--force','--sign','-',app)
run('codesign','--verify','--deep','--strict','--verbose=2',app)
assert hashlib.sha256((res/'decoders/e04/runtime'/ort.name).read_bytes()).hexdigest()==provenance['adhoc_prepared_library_sha256']
audit=[]
for p in app.rglob('*'):
 if macho(p):
  deps=run('otool','-L',p);assert '/opt/homebrew/' not in deps and '/usr/local/' not in deps and os.environ['RUNNER_TEMP'] not in deps,(p,deps);audit.append({'file':p.relative_to(app).as_posix(),'architectures':run('lipo','-archs',p).strip(),'dependencies':deps})
Path('probe-logs/macho-audit.json').write_text(json.dumps(audit,indent=2))
os.symlink('/Applications',stage/'Applications');(stage/'READ-ME-FIRST.txt').write_text(guide)
dmg=Path(name+'.dmg');run('hdiutil','create','-volname','FTFlow '+arch+' test','-srcfolder',stage,'-ov','-format','UDZO','-fs','HFS+',dmg);run('hdiutil','verify',dmg)
run('ditto','-c','-k','--sequesterRsrc','--keepParent',app,name+'-app.zip')
for p in [dmg,source,Path(name+'-app.zip')]:Path(str(p)+'.sha256').write_text(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n')
Path('README-MAC-TEST.txt').write_text(guide)
Path('probe-logs/package.json').write_text(json.dumps({'commit':os.environ['GITHUB_SHA'],'arch':arch,'minimum_macos':'15.0','dmg':dmg.name,'sha256':hashlib.sha256(dmg.read_bytes()).hexdigest(),'bytes':dmg.stat().st_size,'signed':'ad-hoc, not notarized','physical_devices_tested':False,'macho_files':len(audit)},indent=2))
print('Created self-contained test DMG:',dmg)
