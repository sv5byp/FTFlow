"""Apply the exact-commit macOS overlay only to checksum-verified r301 files."""
import hashlib,json,os,pathlib,urllib.request
root=pathlib.Path('source/r301-source').resolve()
ref=os.environ['GITHUB_SHA']
base='https://raw.githubusercontent.com/sv5byp/FTFlow/'+ref+'/macos-port/'
raw=urllib.request.urlopen(base+'overlay-manifest.json').read()
manifest=json.loads(raw)
pathlib.Path('macos-port/overlay-manifest.json').write_bytes(raw)
staged=[]
for item in manifest['changes']:
    name=item['path']; target=(root/name).resolve()
    assert target.is_relative_to(root) and '\\' not in name
    old=hashlib.sha256(target.read_bytes()).hexdigest() if target.exists() else None
    assert old==item['base_sha256'],('Unexpected baseline',name,old)
    data=urllib.request.urlopen(base+'overlay/'+name).read()
    assert hashlib.sha256(data).hexdigest()==item['sha256'],('Bad overlay digest',name)
    retained=pathlib.Path('macos-port/overlay')/name
    retained.parent.mkdir(parents=True,exist_ok=True);retained.write_bytes(data)
    staged.append((target,data))
for target,data in staged:
    target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
pathlib.Path('probe-logs/applied-overlay.json').write_text(json.dumps({'commit':ref,'manifest':manifest},indent=2))
print('Applied',len(staged),'verified macOS overlay files at',ref)
