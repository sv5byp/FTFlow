from pathlib import Path
import subprocess,os,json,hashlib,shutil,tempfile,plistlib
arch=os.environ['FTFLOW_ARCH'];name='FTFlow-r301-Mac-test1-'+arch;log=Path('probe-logs');checks=[];display_limits=[]
def check(yes,label):
 print(('PASS ' if yes else 'FAIL ')+label,flush=True);checks.append({'check':label,'pass':bool(yes)});assert yes,label
def run(*a):return subprocess.check_output(list(map(str,a)),text=True,stderr=subprocess.STDOUT)
def treehash(root):return {p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in root.rglob('*') if p.is_file() and not p.is_symlink()}
work=Path(tempfile.mkdtemp(prefix='ftflow-installed-',dir=os.environ['RUNNER_TEMP']));mount=work/'mount';mount.mkdir();installed=work/'Applications';installed.mkdir()
run('hdiutil','attach','-nobrowse','-readonly','-mountpoint',mount,name+'.dmg')
try:
 check((mount/'FTFlow.app/Contents/MacOS/FTFlow').exists(),'mounted image contains the application')
 check((mount/'Applications').is_symlink(),'drag-to-Applications shortcut exists')
 shutil.copytree(mount/'FTFlow.app',installed/'FTFlow.app',symlinks=True)
 check(treehash(mount/'FTFlow.app')==treehash(installed/'FTFlow.app'),'installed bundle bytes equal mounted image')
finally:run('hdiutil','detach',mount)
app=installed/'FTFlow.app';exe=app/'Contents/MacOS/FTFlow';before=treehash(app)
check('valid' in run('codesign','--verify','--deep','--strict','--verbose=2',app).lower(),'installed signature verifies')
info=plistlib.loads((app/'Contents/Info.plist').read_bytes());check(info['CFBundleIdentifier']=='org.sv5byp.ftflow' and info['LSMinimumSystemVersion']=='15.0','native FTFlow identity and minimum macOS')
with (log/'installed-deepcw.log').open('wb') as out:
 model_test=subprocess.run([str(Path('smoke-build/MacPortSmoke').resolve()),str((app/'Contents/Resources/decoders/e04').resolve())],stdout=out,stderr=subprocess.STDOUT,timeout=120)
check(model_test.returncode==0,'installed model and signed ONNX runtime decode native synthetic CW')
profile=work/'profile';second=work/'second-profile'
def start(root,tag,mode="FT8"):
 env=os.environ.copy();env.update(FTFLOW_MAC_TEST_DATA_ROOT=str(root),FTFLOW_MAC_TEST_AUTOCLOSE_MS='25000',FTFLOW_MAC_TEST_SCREENSHOT=str((log/(tag+'.png')).resolve()),FTFLOW_DISABLE_UPDATE_CHECKS='1',FTFLOW_MAC_TEST_MODE=mode)
 with (log/(tag+'.log')).open('wb') as out:p=subprocess.run([str(exe.resolve())],env=env,stdout=out,stderr=subprocess.STDOUT,timeout=50)
 check(p.returncode==0,tag+' Cocoa GUI starts and exits normally')
 check((log/(tag+'.png')).stat().st_size>10000,tag+' real application window screenshot captured')
 check((root/'settings/ms_settings').is_file(),tag+' personal settings created outside bundle')
 state=json.loads((log/(tag+'.png.json')).read_text());check(state['visible'] and state['selected_mode']==mode,tag+' expected FT mode visible')
 if state['within_screen']:check(True,tag+' complete application frame fits native screen')
 elif state['screen_width']<1440 or state['screen_height']<790:
  check(state['frame_width']<=1440 and state['frame_height']<=790,tag+' complete rendered frame fits documented minimum desktop; CI display is smaller')
  display_limits.append({'run':tag,'frame':state['frame'],'screen':state['screen'],'whole_frame_on_native_display_verified':False})
 else:check(False,tag+' complete application frame fits native screen')
 check(state['countries']>200 and 'United States' in state['us_lookup'],tag+' country database and station lookup work')
 if mode=="RTTY":check(0<=state['body_gap']<=8 and state['send_stop_visible'],tag+' production mode workspace has no empty band and keeps Send/Stop visible')
start(profile,'installed-first-start')
memory=profile/'settings/ftflow_psk.ini';memory.write_text('[messages]\nF1=CQ TEST <mycall>\nF1_name=Saved Mac memory\n');adif=profile/'log/test-contact.adi';adif.write_text('<CALL:5>TEST1<MODE:3>FT8<QSO_DATE:8>20261231<EOR>\n');saved={str(p.relative_to(profile)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [memory,adif]}
start(profile,'installed-reopen')
check(all(hashlib.sha256((profile/p).read_bytes()).hexdigest()==sha for p,sha in saved.items()),'QSO record and F-memory survive restart')
shutil.rmtree(app);shutil.copytree(Path('dmg-stage/FTFlow.app'),app,symlinks=True);start(profile,'installed-replacement')
check(all(hashlib.sha256((profile/p).read_bytes()).hexdigest()==sha for p,sha in saved.items()),'QSO record and F-memory survive app replacement')
start(second,'installed-second-profile');start(second,'installed-ft4','FT4');start(second,'installed-ft2','FT2');start(profile,'installed-rtty','RTTY');check(not (second/'log/test-contact.adi').exists(),'separate personal profiles remain independent')
check(treehash(app)==before,'GUI and upgrades do not modify the installed bundle')
shutil.rmtree(app);check(all((profile/p).exists() for p in saved),'removing application preserves personal data')
(log/'installed-tests.json').write_text(json.dumps({'arch':arch,'checks':checks,'display_limits':display_limits,'hardware_tested':False},indent=2));print('Installed macOS checks passed:',len(checks))
