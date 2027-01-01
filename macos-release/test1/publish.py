"""Publish the exact reviewed Mac trial; never build or touch another release."""
from pathlib import Path
import argparse,hashlib,json,os,time,urllib.request,urllib.error,urllib.parse,zipfile

REPO='sv5byp/FTFlow'
TAG='macos-r301-test1'
BUILT='c87f30a6878fe21a8481868cd83b55e8a9d07ff1'
RUN=53121212114
digest=lambda data:hashlib.sha256(data).hexdigest()

def validate_files(m,reviewed,release_files):
    assert m['repository']==REPO and m['tag']==TAG and m['built_commit']==BUILT
    assert m['build_run']==RUN and m['prerelease'] and not m['make_latest']
    files={}
    for a in m['assets']:
        name=a['name']
        assert name==Path(name).name and '/' not in name and '\\' not in name and '..' not in name
        assert name not in files and not name.lower().endswith(('.exe','.dll','.bin','.sig','.deb'))
        if a['origin']=='artifact':
            assert a['arch'] in ('arm64','x86_64') and a['input']==name
            p=reviewed/('ftflow-r301-mac-test1-'+a['arch'])/name
        else:
            assert a['origin']=='repository' and a['input']==name
            p=release_files/name
        data=p.read_bytes()
        assert len(data)==a['size'] and digest(data)==a['sha256'],name
        files[name]=data
    for arch in ('x86_64','arm64'):
        name='FTFlow-r301-Mac-test1-'+arch+'.dmg'
        assert files[name][-512:-508]==b'koly',name
        assert files[name+'.sha256'].decode().split()==[digest(files[name]),name]
        name='FTFlow-r301-Mac-test1-'+arch+'-source-overlay.zip'
        assert files[name+'.sha256'].decode().split()==[digest(files[name]),name]
        p=reviewed/('ftflow-r301-mac-test1-'+arch)/name
        with zipfile.ZipFile(p) as z:
            assert z.testzip() is None
            assert all(not n.startswith(('/', '\\')) and '..' not in n.replace('\\','/').split('/') for n in z.namelist())
            source=z.read('SOURCE.txt').decode()
            assert BUILT in source and 'd2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5' in source
    sums=files['SHA256SUMS-Mac-test1.txt'].decode().splitlines()
    expected={name:digest(data) for name,data in files.items() if name!='SHA256SUMS-Mac-test1.txt'}
    assert len(sums)==len(expected)
    assert {line.split()[1]:line.split()[0] for line in sums}==expected
    assert 'README-EL' not in ' '.join(files),'Installation instructions must be English'
    print('Verified exact delivered DMGs, source, checksums and English instructions.',flush=True)
    return files

def normalize_release(r):
    return {'id':r['id'],'tag':r['tag_name'],'draft':r['draft'],'prerelease':r['prerelease'],
            'target_commitish':r['target_commitish'],'name':r['name'],'created_at':r['created_at'],
            'published_at':r['published_at'],'body':r['body'],
            'assets':[{k:a[k] for k in ('id','name','size','updated_at','digest')} for a in r['assets']]}

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--verify-only',action='store_true')
    p.add_argument('--reviewed-root',default='reviewed')
    p.add_argument('--release-files',default='release-files')
    p.add_argument('--manifest',default='manifest.json')
    args=p.parse_args()
    m=json.loads(Path(args.manifest).read_text(encoding='utf-8'))
    files=validate_files(m,Path(args.reviewed_root),Path(args.release_files))
    if args.verify_only:return
    assert os.environ['GITHUB_REPOSITORY']==REPO
    assert os.environ['GITHUB_REF']=='refs/heads/macos-port-r301'
    token=os.environ['GH_TOKEN']
    root=Path('publication');root.mkdir(exist_ok=True)
    api_root='https://api.github.com/repos/'+REPO

    def api(method,path,body=None,raw=False):
        data=body if raw else (json.dumps(body).encode() if body is not None else None)
        url=path if path.startswith('https://uploads.github.com/') else api_root+path
        req=urllib.request.Request(url,data=data,method=method,headers={
            'Authorization':'Bearer '+token,'Accept':'application/vnd.github+json',
            'X-GitHub-Api-Version':'2022-11-28','User-Agent':'FTFlow-reviewed-Mac-publication',
            'Content-Type':'application/octet-stream' if raw else 'application/json'})
        with urllib.request.urlopen(req,timeout=180) as response:return json.load(response)

    def optional(path):
        try:return api('GET',path)
        except urllib.error.HTTPError as error:
            if error.code==404:return None
            raise

    def protected_snapshot():
        releases=api('GET','/releases?per_page=100')
        assert len(releases)<100,'Pagination must be reviewed before publishing'
        return {'main_sha':api('GET','/git/ref/heads/main')['object']['sha'],
                'linux_sha':api('GET','/git/ref/heads/linux-port-r301')['object']['sha'],
                'releases':sorted([normalize_release(r) for r in releases if r['tag_name']!=TAG],key=lambda r:r['id'])}

    before=protected_snapshot()
    assert before==m['protected_before'],'Windows/Linux or an existing release changed; stop'
    latest=api('GET','/releases/latest')
    assert latest['id']==m['latest_stable']['id'] and latest['tag_name']==m['latest_stable']['tag']
    run=api('GET','/actions/runs/'+str(RUN))
    assert run['head_sha']==BUILT and run['status']=='completed' and run['conclusion']=='success'
    jobs=api('GET','/actions/runs/'+str(RUN)+'/jobs')['jobs']
    assert len(jobs)==2 and all(j['conclusion']=='success' for j in jobs)
    artifacts=api('GET','/actions/runs/'+str(RUN)+'/artifacts?per_page=100')['artifacts']
    for expected in m['artifacts']:
        a=next(a for a in artifacts if a['id']==expected['id'])
        assert not a['expired'] and all(a[k]==expected[k] for k in ('id','name','digest','size_in_bytes'))
        assert a['workflow_run']['head_sha']==BUILT
    notes=Path(args.release_files,'release-notes.md').read_bytes()
    assert digest(notes)==m['release_notes_sha256']
    notes=notes.decode()
    release=optional('/releases/tags/'+TAG)
    if release is None:
        assert optional('/git/ref/tags/'+TAG) is None,'Tag exists without matching release'
        release=api('POST','/releases',{'tag_name':TAG,'target_commitish':BUILT,'name':m['title'],
                    'body':notes,'draft':True,'prerelease':True,'make_latest':'false','generate_release_notes':False})
    else:
        assert release['prerelease'] and release['target_commitish']==BUILT
        assert release['name']==m['title'] and release['body']==notes
    rid=release['id']
    (root/'release-created.json').write_text(json.dumps({'id':rid,'tag':TAG,'draft':release['draft']},indent=2))
    current={a['name']:a for a in release['assets']}
    assert set(current).issubset(files),'Unexpected existing Mac assets'
    for name,data in files.items():
        if name in current:
            a=current[name]
            assert a['size']==len(data) and a.get('digest')=='sha256:'+digest(data),name
            continue
        assert release['draft'],'Never add files to an already published partial release'
        url='https://uploads.github.com/repos/'+REPO+'/releases/'+str(rid)+'/assets?name='+urllib.parse.quote(name,safe='')
        a=api('POST',url,data,True)
        assert a['name']==name and a['size']==len(data) and a.get('digest')=='sha256:'+digest(data),name
        print('Uploaded exact Mac asset:',name,flush=True)
    release=api('GET','/releases/'+str(rid))
    assert set(a['name'] for a in release['assets'])==set(files)
    for a in release['assets']:
        assert a['size']==len(files[a['name']]) and a.get('digest')=='sha256:'+digest(files[a['name']])
    assert protected_snapshot()==before,'Other release changed; leave Mac draft for review'
    if release['draft']:
        release=api('PATCH','/releases/'+str(rid),{'draft':False,'prerelease':True,'make_latest':'false'})
    assert not release['draft'] and release['prerelease']
    ref=api('GET','/git/ref/tags/'+TAG)
    assert ref['object']['type']=='commit' and ref['object']['sha']==BUILT
    public=[]
    for a in release['assets']:
        name=a['name'];url='https://github.com/'+REPO+'/releases/download/'+TAG+'/'+urllib.parse.quote(name,safe='')
        assert a['browser_download_url']==url
        for attempt in range(5):
            try:
                req=urllib.request.Request(url,headers={'User-Agent':'FTFlow-Mac-public-download-verification'})
                with urllib.request.urlopen(req,timeout=180) as response:data=response.read(len(files[name])+1)
                assert len(data)==len(files[name]) and digest(data)==digest(files[name]),name
                break
            except urllib.error.HTTPError as error:
                if error.code not in (404,429,500,502,503,504) or attempt==4:raise
                time.sleep(2**attempt)
        public.append({'id':a['id'],'name':name,'size':len(data),'sha256':digest(data),'url':url,'public_download_verified':True})
    after=protected_snapshot();assert after==before
    latest=api('GET','/releases/latest');assert latest['id']==m['latest_stable']['id']
    result={'status':'PUBLISHED_PUBLICLY_VERIFIED','tag':TAG,'release_id':rid,'url':release['html_url'],
            'prerelease':True,'latest_stable':latest['tag_name'],'built_commit':BUILT,
            'publication_commit':os.environ['GITHUB_SHA'],'assets':public,'protected_before':before,'protected_after':after,
            'installer_rebuilt':False,'windows_modified':False,'linux_modified':False,
            'hardware_validated':False,'tested_build_run':RUN,'installation_instructions_language':'English',
            'signing':'ad-hoc; not Apple notarized'}
    (root/'publication-result.json').write_text(json.dumps(result,indent=2))
    print(json.dumps({k:v for k,v in result.items() if k not in ('protected_before','protected_after')},indent=2),flush=True)

if __name__=='__main__':main()
