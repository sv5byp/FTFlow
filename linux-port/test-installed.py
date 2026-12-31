"""Exercise the installed app on disposable CI hosts, never real radios."""
from pathlib import Path
import hashlib,json,os,re,shutil,subprocess,tempfile
base=Path.cwd();logs=base/'probe-logs';logs.mkdir(exist_ok=True)
package=next(base.glob('FTFlow-r301-Linux-test4-amd64.deb'))
checks=[]
def check(ok,name):
 checks.append({'name':name,'passed':bool(ok)})
 assert ok,name
def run(args,**kw):return subprocess.run(args,check=True,**kw)
check(os.getuid()!=0,'GUI tests run as an ordinary user')
run(['sudo','apt-get','install','-y',str(package.resolve())])
files=[Path(p) for p in subprocess.check_output(['dpkg','-L','ftflow'],text=True).splitlines() if Path(p).is_file()]
before={str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
check(all(p.stat().st_uid==0 and not os.access(p,os.W_OK) for p in files),'installed files owned by root and not user-writable')
check(Path('/usr/bin/ftflow').is_file(),'launcher installed')
run(['desktop-file-validate','/usr/share/applications/ftflow.desktop'])
check(Path('/usr/lib/ftflow/FTFlow').read_bytes()[:5]==b'\x7fELF\x02','native ELF64 executable')
for p in [Path('/usr/lib/ftflow/FTFlow'),Path('/usr/lib/ftflow/decoders/e04/runtime/libonnxruntime.so.1.20.1')]:
 out=subprocess.check_output(['ldd',str(p)],text=True);check('not found' not in out,'all runtime dependencies found: '+p.name)
testroot=Path(tempfile.mkdtemp(prefix='ftflow-installed-',dir=os.environ['RUNNER_TEMP']))
def launch(profile,tag):
 env=os.environ.copy();env['XDG_DATA_HOME']=str(profile);env['FTFLOW_LINUX_PREVIEW_AUTOCLOSE_MS']='9000'
 env['QT_QPA_PLATFORM']='xcb';env['FTFLOW_TEST_LOG']=str(logs/(tag+'.log'));env['FTFLOW_TEST_SCREEN']=str(logs/(tag+'.png'));env['FTFLOW_TEST_GEOMETRY']=str(logs/(tag+'-geometry.txt'))
 command='openbox --sm-disable >/dev/null 2>&1 & wm=$!; trap "kill $wm 2>/dev/null || true" EXIT; sleep 1; ftflow > "$FTFLOW_TEST_LOG" 2>&1 & app=$!; sleep 6; xdotool search --onlyvisible --pid "$app" | while read wid; do LC_ALL=C xwininfo -id "$wid"; done > "$FTFLOW_TEST_GEOMETRY"; import -window root "$FTFLOW_TEST_SCREEN"; wait "$app"'
 run(['timeout','--kill-after=3s','30s','xvfb-run','-a','-s','-screen 0 1600x1000x24','sh','-c',command],env=env,cwd='/tmp')
 text=(logs/(tag+'.log')).read_text(errors='replace')
 check('No document for' not in text,'installed help resolves: '+tag)
 check('error while loading shared libraries' not in text,'GUI launch and clean exit: '+tag)
 geometry=(logs/(tag+'-geometry.txt')).read_text();windows=[]
 for section in geometry.split('xwininfo: Window id:')[1:]:
  values={}
  for field,label in [('X','Absolute upper-left X'),('Y','Absolute upper-left Y'),('WIDTH','Width'),('HEIGHT','Height')]:
   match=re.search(r'^\s*'+label+r':\s*(-?\d+)',section,re.M)
   if match:values[field]=int(match.group(1))
  if len(values)==4:windows.append(values)
 check(bool(windows),'real window manager exposes visible app: '+tag)
 frame=max(windows,key=lambda x:x['WIDTH']*x['HEIGHT'])
 check(frame['X']>=0 and frame['Y']>=0 and frame['X']+frame['WIDTH']<=1600 and frame['Y']+frame['HEIGHT']<=1000,'whole application is inside the screen: '+tag)
 return profile/'ftflow'
root=launch(testroot/'user1','installed-first-start')
settings=root/'settings/ms_settings'
check(settings.is_file() and (root/'log').is_dir(),'personal settings/log directories created')
check(re.search(r'^mod_identifaer=11\s*$',settings.read_text(),re.M),'first start is FT8')
check(re.search(r'^def_style=1\s*$',(root/'settings/ms_start').read_text(),re.M),'first start uses dark grey style')
check(root.stat().st_mode&0o077==0,'profile directory is private')
check((root/'settings/resources').is_symlink() and (root/'settings/resources/url_help/en/help_en.html').is_file(),'read-only help resources linked')
check(not (Path('/usr/lib/ftflow')/'log').exists(),'no log written into program directory')
# Real setting and QSO formats, using disposable synthetic values only.
mem=root/'settings/ftflow_psk.ini';mem.write_text('[messages]\nF1=CQ TEST <mycall>\nF1_name=Saved test memory\n')
log=root/'log/test-preservation.adi';log.write_text('<ADIF_VER:5>3.1.4<EOH>\n<CALL:5>W1AW<MODE:3>FT8<QSO_DATE:8>20261230<TIME_ON:6>120000<EOR>\n')
preserved={str(p):p.read_bytes() for p in [mem,log,root/'settings/ms_start']}
run(['sudo','dpkg','-i',str(package.resolve())])
check(all(Path(p).read_bytes()==v for p,v in preserved.items()),'reinstall preserves F memory, log and appearance')
launch(testroot/'user1','installed-reopen')
check(all(Path(p).read_bytes()==v for p,v in preserved.items()),'reopening preserves F memory, log and appearance')
# Make a higher-version validation-only copy to exercise a genuine dpkg upgrade.
upgrade=testroot/'upgrade-stage';run(['dpkg-deb','-R',str(package),str(upgrade)])
control=upgrade/'DEBIAN/control';text=control.read_text();control.write_text(re.sub(r'^Version:.*$', 'Version: 2.76.7+r301.linux1~test5',text,flags=re.M))
upgrade_deb=testroot/'upgrade-test-only.deb';run(['dpkg-deb','--build','--root-owner-group','-Zxz',str(upgrade),str(upgrade_deb)])
run(['sudo','dpkg','-i',str(upgrade_deb)])
check(all(Path(p).read_bytes()==v for p,v in preserved.items()),'actual version upgrade preserves user files')
second=launch(testroot/'user2','installed-second-profile')
check(second!=root and not (second/'settings/ftflow_psk.ini').exists() and not (second/'log/test-preservation.adi').exists(),'separate profile starts independently')
check(all(Path(p).read_bytes()==v for p,v in preserved.items()),'second profile cannot overwrite first profile')
check(all(hashlib.sha256(Path(p).read_bytes()).hexdigest()==v for p,v in before.items()),'application did not modify any installed file')
run(['sudo','apt-get','remove','-y','ftflow'])
check(all(Path(p).read_bytes()==v for p,v in preserved.items()),'uninstall keeps personal log/settings')
run(['sudo','dpkg','--purge','ftflow'])
check(all(Path(p).read_bytes()==v for p,v in preserved.items()),'purge keeps personal log/settings')
check(not Path('/usr/bin/ftflow').exists(),'uninstall removes application launcher')
result={'checks':checks,'assertions':len(checks),'failures':0,'os_release':Path('/etc/os-release').read_text(),'physical_devices_used':False}
(logs/'installed-tests.json').write_text(json.dumps(result,indent=2));print(json.dumps(result))
