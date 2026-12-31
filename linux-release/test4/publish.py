"""Publish the exact reviewed Linux package as a separate non-Latest prerelease."""
from pathlib import Path
import hashlib,json,os,time,urllib.request,urllib.error,urllib.parse,zipfile

repo='sv5byp/FTFlow';tag='linux-r301-test4';built='36b9e9dd9fd0f7c9b81e3a21d4f78e495b9d92b4'
root=Path('publication');root.mkdir(exist_ok=True)
manifest=json.loads(Path('manifest.json').read_text())
assert manifest['repository']==repo and manifest['tag']==tag and manifest['built_commit']==built
assert os.environ['GITHUB_REPOSITORY']==repo and os.environ['GITHUB_REF']=='refs/heads/linux-port-r301'
token=os.environ['GH_TOKEN'];api_root='https://api.github.com/repos/'+repo
digest=lambda b:hashlib.sha256(b).hexdigest()
def api(method,path,body=None,raw=False):
 data=body if raw else (json.dumps(body).encode() if body is not None else None)
 url=path if path.startswith('https://uploads.github.com/') else api_root+path
 req=urllib.request.Request(url,data=data,method=method,headers={'Authorization':'Bearer '+token,'Accept':'application/vnd.github+json','X-GitHub-Api-Version':'2022-11-28','User-Agent':'FTFlow-Linux-reviewed-publication','Content-Type':'application/octet-stream' if raw else 'application/json'})
 with urllib.request.urlopen(req,timeout=180) as response:return json.load(response)
def optional(path):
 try:return api('GET',path)
 except urllib.error.HTTPError as e:
  if e.code==404:return None
  raise
def windows_snapshot():
 main=api('GET','/git/ref/heads/main')['object']['sha'];release=api('GET','/releases/latest')
 return {'main_sha':main,'release_id':release['id'],'tag':release['tag_name'],'assets':[{k:a[k] for k in ('id','name','size','updated_at','digest')} for a in release['assets']]}
before=windows_snapshot();assert before==manifest['windows_unchanged'],before
run=api('GET','/actions/runs/52911680206');assert run['head_sha']==built and run['status']=='completed' and run['conclusion']=='success'
jobs=api('GET','/actions/runs/52911680206/jobs')['jobs'];assert len(jobs)==2 and all(j['conclusion']=='success' for j in jobs)
files={}
for asset in manifest['assets']:
 name=asset['name'];assert '/' not in name and '\\' not in name and '..' not in name
 assert not name.lower().endswith(('.exe','.dll','.bin','.sig'))
 p=(Path('reviewed') if asset['origin']=='artifact' else Path('release-files'))/asset['input']
 data=p.read_bytes();assert len(data)==asset['size'] and digest(data)==asset['sha256'],name
 files[name]=data
assert files['FTFlow-r301-Linux-test4-amd64.deb'].startswith(b'!<arch>\n')
assert files['FTFlow-r301-Linux-test4-amd64.deb.sha256'].decode().split()[0]==manifest['assets'][0]['sha256']
with zipfile.ZipFile('reviewed/FTFlow-r301-Linux-test4-source-overlay.zip') as archive:assert archive.testzip() is None
print('Verified exact reviewed installer, source overlay and Linux-only asset list.')
release=optional('/releases/tags/'+tag)
if release is not None:
 assert release['prerelease'] and release['target_commitish']==built and release['name']==manifest['title']
else:
 assert optional('/git/ref/tags/'+tag) is None,'Tag exists without a matching reviewed release'
 release=api('POST','/releases',{'tag_name':tag,'target_commitish':built,'name':manifest['title'],'body':Path('release-files/release-notes.md').read_text(),'draft':True,'prerelease':True,'make_latest':'false','generate_release_notes':False})
release_id=release['id'];assert isinstance(release_id,int)
(root/'release-created.json').write_text(json.dumps({'id':release_id,'tag':tag,'draft':release['draft']},indent=2))
current={a['name']:a for a in release['assets']};assert set(current).issubset(files),'Unexpected existing release assets'
expected={a['name']:a for a in manifest['assets']}
for name,data in files.items():
 if name in current:
  a=current[name];assert a['size']==len(data) and a.get('digest')=='sha256:'+digest(data),name
  continue
 assert release['draft'],'Never add assets to an already published partial release'
 url='https://uploads.github.com/repos/'+repo+'/releases/'+str(release_id)+'/assets?name='+urllib.parse.quote(name,safe='')
 a=api('POST',url,data,True);assert a['name']==name and a['size']==len(data) and a.get('digest')=='sha256:'+digest(data),name
 print('Uploaded verified Linux asset:',name)
release=api('GET','/releases/'+str(release_id))
assert set(a['name'] for a in release['assets'])==set(files)
for a in release['assets']:
 e=expected[a['name']];assert a['size']==e['size'] and a.get('digest')=='sha256:'+e['sha256']
assert windows_snapshot()==before,'Windows state changed before Linux publication; leave draft for review'
if release['draft']:
 release=api('PATCH','/releases/'+str(release_id),{'draft':False,'prerelease':True,'make_latest':'false'})
assert not release['draft'] and release['prerelease']
ref=api('GET','/git/ref/tags/'+tag);assert ref['object']['type']=='commit' and ref['object']['sha']==built
public=[]
for a in release['assets']:
 name=a['name'];expected_url='https://github.com/'+repo+'/releases/download/'+tag+'/'+urllib.parse.quote(name,safe='')
 assert a['browser_download_url']==expected_url
 e=expected[name]
 for attempt in range(5):
  try:
   req=urllib.request.Request(expected_url,headers={'User-Agent':'FTFlow-Linux-public-download-verification'})
   with urllib.request.urlopen(req,timeout=180) as response:data=response.read(e['size']+1)
   assert len(data)==e['size'] and digest(data)==e['sha256'],name
   break
  except urllib.error.HTTPError as error:
   if error.code not in (404,429,500,502,503,504) or attempt==4:raise
   time.sleep(2**attempt)
 public.append({'id':a['id'],'name':name,'size':e['size'],'sha256':e['sha256'],'url':expected_url,'public_download_verified':True})
after=windows_snapshot();assert after==before
report={'status':'PUBLISHED_PUBLICLY_VERIFIED','tag':tag,'release_id':release_id,'url':release['html_url'],'prerelease':True,'latest_stable':after['tag'],'built_commit':built,'publication_commit':os.environ['GITHUB_SHA'],'assets':public,'windows_before':before,'windows_after':after,'installer_rebuilt':False,'windows_modified':False,'hardware_validated':False,'tested_build_run':52911680206}
(root/'publication-result.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
