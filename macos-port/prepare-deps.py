from pathlib import Path
import json,hashlib,urllib.request,tarfile,subprocess
dependencies=json.loads(Path('macos-port/dependencies.json').read_text())
print('Pinned dependency manifest:',dependencies)
def get(url,path,sha):
 data=urllib.request.urlopen(url,timeout=120).read();assert hashlib.sha256(data).hexdigest()==sha,(url,'checksum');Path(path).write_bytes(data)
get('https://codeload.github.com/PortAudio/portaudio/tar.gz/refs/tags/v19.7.0','portaudio.tgz','5af29ba58bbdbb7bbcefaaecc77ec8fc413f0db6f4c4e286c40c3e1b83174fa0')
get('https://www.fftw.org/fftw-3.3.10.tar.gz','fftw.tar.gz','56c932549852cddcfafdab3820b0200c7742675be92179e59e6215b340e26467')
get('https://github.com/microsoft/onnxruntime/releases/download/v1.20.1/onnxruntime-osx-universal2-1.20.1.tgz','ort.tgz','da4349e01a7e997f5034563183c7183d069caadc1d95f499b560961787813efd')
with tarfile.open('ort.tgz') as t:t.extractall('.',filter='data')
lib=Path('onnxruntime-osx-universal2-1.20.1/lib/libonnxruntime.1.20.1.dylib')
raw=hashlib.sha256(lib.read_bytes()).hexdigest();assert raw=='b7b762db4fe82fbc681e7c738bc9dfb686f61f7da5d1c903f0bdba1a62641c5c'
subprocess.run(['codesign','--force','--sign','-',str(lib)],check=True)
prepared=hashlib.sha256(lib.read_bytes()).hexdigest()
src=Path('source/r301-source');target=src/'decoders/e04/runtime/libonnxruntime.1.20.1.dylib';target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(lib.read_bytes())
(src/'src/Rtty148/E04/runtime_macos_hash.h').write_text('#pragma once\n#define FTFLOW_MAC_ORT_SHA256 "'+prepared+'"\n')
Path('probe-logs/runtime-provenance.json').write_text(json.dumps({'original_archive_sha256':'da4349e01a7e997f5034563183c7183d069caadc1d95f499b560961787813efd','vendor_library_sha256':raw,'adhoc_prepared_library_sha256':prepared,'version':'1.20.1'},indent=2))
