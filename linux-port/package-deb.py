"""Build a Linux test installer. No release/update/Windows operations."""
from pathlib import Path
import hashlib,json,os,shutil,struct,subprocess,urllib.request,zipfile

src=Path('source/r301-source'); stage=Path('deb-stage'); app=stage/'usr/lib/ftflow'
version='2.76.7+r301.linux1~test3'
output=Path('FTFlow-r301-Linux-test3-amd64.deb')
assert not stage.exists(), 'Refuse to overwrite an existing package stage'
app.mkdir(parents=True)
def copy(source,target):
 target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)
copy(Path('linux-build/bin/FTFlowLinuxProbe'),app/'FTFlow')
os.chmod(app/'FTFlow',0o755)
for name in ['model.onnx','model.onnx.json','LICENSE']:
 p=src/'decoders/e04'/name
 if p.is_file():copy(p,app/'decoders/e04'/name)
for name in ['libonnxruntime.so.1.20.1','ONNXRUNTIME-LINUX-LICENSE']:
 copy(src/'decoders/e04/runtime'/name,app/'decoders/e04/runtime'/name)
copy(Path('onnxruntime-linux-x64-1.20.1/ThirdPartyNotices.txt'),app/'decoders/e04/runtime/ONNXRUNTIME-LINUX-ThirdPartyNotices.txt')
for dirname in ['help','third_party/e04']:
 if (src/dirname).is_dir():shutil.copytree(src/dirname,app/dirname)
for p in src.iterdir():
 if p.is_file() and any(x in p.name.upper() for x in ['LICENSE','COPYING','CREDITS']):copy(p,app/p.name)
doc=stage/'usr/share/doc/ftflow';doc.mkdir(parents=True)
base='https://raw.githubusercontent.com/sv5byp/FTFlow/'+os.environ['GITHUB_SHA']+'/linux-port/'
for name in ['overlay-manifest.json','apply-overlay.py','README-LINUX-SETUP.txt','package-deb.py','test-installed.py']:
 (doc/name).write_bytes(urllib.request.urlopen(base+name).read())
manifest=json.loads((doc/'overlay-manifest.json').read_text())
for item in manifest['changes']:
 data=(src/item['path']).read_bytes()
 assert hashlib.sha256(data).hexdigest()==item['sha256'],item['path']
 dest=doc/'source-overlay'/item['path'];dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
(doc/'SOURCE.txt').write_text('FTFlow GPL-3.0-or-later; original third-party notices apply.\nBase source: https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip\nSHA256 d2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5\nLinux overlay commit: '+os.environ['GITHUB_SHA']+'\nApply source-overlay files over that exact base. The overlay manifest checks original and modified hashes.\nBuild with the Linux workflow at that commit; installer recipe included here.\n')
copy(src/'COPYING.txt',doc/'copyright')
# The legacy Help windows expect these URLs. This Linux guide is original text;
# installed resources are read-only and linked into each personal profile.
guide=(doc/'README-LINUX-SETUP.txt').read_text()
import html
page='<!doctype html><html><head><meta charset="utf-8"><title>FTFlow Linux Help</title></head><body><h1>FTFlow Linux</h1><pre style="white-space:pre-wrap">'+html.escape(guide)+'</pre></body></html>'
for rel in ['url_help/en/help_en.html','url_help/ru/help_ru.html','url_proc/hvmsproc_en.html','url_about/about_en.html']:
 p=app/'settings/resources'/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(page)
launcher=stage/'usr/bin/ftflow';launcher.parent.mkdir(parents=True)
launcher.write_text('#!/bin/sh\nset -eu\nexport FTFLOW_DISABLE_UPDATE_CHECKS=1\nexec /usr/lib/ftflow/FTFlow "$@"\n');os.chmod(launcher,0o755)
desktop=stage/'usr/share/applications/ftflow.desktop';desktop.parent.mkdir(parents=True)
desktop.write_text('[Desktop Entry]\nVersion=1.0\nType=Application\nName=FTFlow\nGenericName=Amateur Radio Digital Communications\nComment=FT8, FT4, FT2 and digital radio modes\nExec=ftflow\nIcon=ftflow\nTerminal=false\nCategories=Network;HamRadio;\nStartupNotify=true\n')
icon=src/'src/pic/ms_ico.png';raw=icon.read_bytes();assert raw[:8]==b'\x89PNG\r\n\x1a\n'
width,height=struct.unpack('>II',raw[16:24]);assert width==height
copy(icon,stage/('usr/share/icons/hicolor/%dx%d/apps/ftflow.png'%(width,height)))
subprocess.run(['desktop-file-validate',str(desktop)],check=True)
# Compute real linked-library dependencies; ONNX is loaded dynamically, so scan it too.
debian=Path('debian');debian.mkdir();(debian/'control').write_text('Source: ftflow\nSection: hamradio\nPriority: optional\nMaintainer: FTFlow <sv5byp@gmail.com>\n\nPackage: ftflow\nArchitecture: amd64\nDescription: FTFlow Linux operator test\n')
deps=subprocess.check_output(['dpkg-shlibdeps','-O','-e'+str(app/'FTFlow'),'-e'+str(app/'decoders/e04/runtime/libonnxruntime.so.1.20.1')],text=True).strip().split('shlibs:Depends=',1)[1]
deps+=', libxkbcommon-x11-0, libxcb-xinerama0'
control=stage/'DEBIAN';control.mkdir()
size=sum(p.stat().st_size for p in (stage/'usr').rglob('*') if p.is_file())//1024
(control/'control').write_text('Package: ftflow\nVersion: '+version+'\nSection: hamradio\nPriority: optional\nArchitecture: amd64\nMaintainer: FTFlow <sv5byp@gmail.com>\nInstalled-Size: '+str(size)+'\nDepends: '+deps+'\nHomepage: https://github.com/sv5byp/FTFlow\nDescription: FTFlow amateur radio digital communications - Linux test\n Native Linux build based on r301, with FT8, FT4, FT2 and additional\n digital modes. Personal settings and logs are kept in the user profile.\n This candidate requires operator testing on real radio equipment.\n')
(control/'md5sums').write_text(''.join(hashlib.md5(p.read_bytes()).hexdigest()+'  '+p.relative_to(stage).as_posix()+'\n' for p in sorted((stage/'usr').rglob('*')) if p.is_file()))
for p in stage.rglob('*'):
 if p.is_dir():os.chmod(p,0o755)
 elif p!=launcher and p!=app/'FTFlow':os.chmod(p,0o644)
subprocess.run(['dpkg-deb','--build','--root-owner-group','-Zxz',str(stage),str(output)],check=True)
digest=hashlib.sha256(output.read_bytes()).hexdigest();Path(str(output)+'.sha256').write_text(digest+'  '+output.name+'\n')
shutil.copy2(doc/'README-LINUX-SETUP.txt','README-LINUX-SETUP.txt')
shutil.copy2(Path(__file__),'installer-recipe.py')
shutil.copy2('test-installed.py','installer-test.py')
with zipfile.ZipFile('FTFlow-r301-Linux-test3-source-overlay.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in sorted(doc.rglob('*')):
  if p.is_file():z.write(p,p.relative_to(doc).as_posix())
metadata={'name':output.name,'version':version,'sha256':digest,'bytes':output.stat().st_size,'commit':os.environ['GITHUB_SHA'],'depends':deps,'profile':'$XDG_DATA_HOME/ftflow or ~/.local/share/ftflow','published_release':False,'physical_hardware_validated':False,'native_binary_sha256':hashlib.sha256((app/'FTFlow').read_bytes()).hexdigest()}
Path('probe-logs/package.json').write_text(json.dumps(metadata,indent=2));print(json.dumps(metadata))
