#!/bin/bash
set -euo pipefail
trap 'status=$?; if [[ $status != 0 ]]; then for log in probe-logs/smoke-build.log probe-logs/smoke-test.log probe-logs/build.log probe-logs/mac-io-test.log; do if [[ -f "$log" ]]; then echo "Failure context: $log"; tail -n 35 "$log"; fi; done; fi; exit $status' EXIT
export MACOSX_DEPLOYMENT_TARGET=15.0
export FTFLOW_MAC_DEPS="$RUNNER_TEMP/ftflow-mac-deps"
export CCACHE_DIR="$RUNNER_TEMP/ftflow-mac-ccache"
mkdir -p "$FTFLOW_MAC_DEPS" probe-logs source mac-build
python3 macos-port/configure-display.py
FTFLOW_CXX='clang++'
if ! command -v ccache >/dev/null 2>&1; then
  curl -fL --retry 3 --max-time 180 -o ccache-darwin.tgz 'https://github.com/ccache/ccache/releases/download/v4.10.2/ccache-4.10.2-darwin.tar.gz'
  printf '%s  %s\n' 'd90514fff15943a8607e84e3f42d45f823915a92f99984f3fc88202f6295d1e8' ccache-darwin.tgz | shasum -a 256 -c -
  tar -xzf ccache-darwin.tgz
  export PATH="$PWD/ccache-4.10.2-darwin:$PATH"
fi
if command -v ccache >/dev/null 2>&1; then
  ccache --max-size=400M
  FTFLOW_CXX='ccache clang++'
fi
if [[ "$FTFLOW_ARCH" = x86_64 ]]; then
  python3 -m venv "$RUNNER_TEMP/aqt-env"
  "$RUNNER_TEMP/aqt-env/bin/pip" install aqtinstall==3.3.0
  "$RUNNER_TEMP/aqt-env/bin/python" -m aqt install-qt mac desktop 5.15.2 clang_64 --outputdir "$RUNNER_TEMP/ftflow-qt"
  export PATH="$RUNNER_TEMP/ftflow-qt/5.15.2/clang_64/bin:$PATH"
else
  brew install qt@5
  export PATH="$(brew --prefix qt@5)/bin:$PATH"
fi
qmake -v > probe-logs/toolchain.txt
clang++ --version >> probe-logs/toolchain.txt
sw_vers >> probe-logs/toolchain.txt
uname -m >> probe-logs/toolchain.txt
curl -fL --retry 3 --max-time 900 -o r301-source.zip 'https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip'
printf '%s  %s\n' 'd2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5' r301-source.zip | shasum -a 256 -c -
python3 - <<'PY'
from pathlib import Path
import zipfile
root=Path('source').resolve()
with zipfile.ZipFile('r301-source.zip') as z:
 for i in z.infolist():assert (root/i.filename).resolve().is_relative_to(root)
 z.extractall(root)
PY
python3 macos-port/apply-overlay.py
python3 macos-port/prepare-deps.py
tar -xzf portaudio.tgz
cmake -S portaudio-19.7.0 -B pa-build -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_INSTALL_PREFIX="$FTFLOW_MAC_DEPS" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$FTFLOW_ARCH" -DPA_BUILD_SHARED=ON -DPA_BUILD_STATIC=OFF -DPA_BUILD_EXAMPLES=OFF -DPA_BUILD_TESTS=OFF
cmake --build pa-build --parallel 3
cmake --install pa-build
tar -xzf fftw.tar.gz
(cd fftw-3.3.10; ./configure --prefix="$FTFLOW_MAC_DEPS" --enable-shared --disable-static --disable-fortran --disable-mpi > ../probe-logs/fftw-configure.log; make -j3 > ../probe-logs/fftw-build.log; make install > ../probe-logs/fftw-install.log)
mkdir smoke-build
(cd smoke-build; qmake ../source/r301-source/test_support/mac_port_smoke.pro; make -j3 > ../probe-logs/smoke-build.log 2>&1; ./MacPortSmoke ../source/r301-source/decoders/e04 > ../probe-logs/smoke-test.log 2>&1)
(cd mac-build; qmake ../source/r301-source/MSHV_macOS.pro "QMAKE_CXX=$FTFLOW_CXX" 2>&1 | tee ../probe-logs/qmake.log; make -k -j3 2>&1 | tee ../probe-logs/build.log; make mac-io-check 2>&1 | tee ../probe-logs/mac-io-test.log)
python3 macos-port/package-mac.py
python3 macos-port/test-installed.py
