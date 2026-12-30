FTFlow Linux branch adaptation, based on immutable published r301

Branch: linux-port-r301. No release/update/Windows publication is authorized.
The branch uses a small checked overlay over the SHA-256 verified public source
archive, avoiding a checkout of the multi-gigabyte repository history.

DeepCW e04:
- Native Linux x64 ONNX Runtime 1.20.1, dynamically loaded through the existing
  C API v20 and worker; no alternative decoder or preprocessing implementation.
- Original model, FFT, spectrogram, normalization, inference and stitching math.
- Windows DLL path, hash, wide-character model path and original clock/dialog
  implementations remain in the Windows preprocessor branches.
- Linux library and archive hashes are pinned in CI and the library hash is
  checked at decoder load. Model hash validation is retained.
- ORT archive: https://github.com/microsoft/onnxruntime/releases/download/v1.20.1/onnxruntime-linux-x64-1.20.1.tgz
- Archive SHA256: 67db4dc1561f1e3fd42e619575c82c601ef89849afc7ea85a003abbac1a1a105
- libonnxruntime.so.1.20.1 SHA256: a5faaf78a37590d3fe640f887620e74f6022d34550172b91ad2131bf0ad77d64
- Unchanged e04 model SHA256: cd5ee38106348ad86a8f2d40ef1ce7dccea0d7f7fbfd0f2dee0fd1a8a28773ae

Linux clock:
- An asynchronous, bounded timedatectl status query replaces Windows helper
  invocation in the Linux clock menu and installation diagnostics only.
- Fixed command: timedatectl show --property=NTP
  --property=NTPSynchronized --property=CanNTP
- Maximum response 4096 bytes; five-second deadline; explicit failed/malformed/
  incomplete/duplicate status handling; no shell, sudo, system-clock setter,
  service changes, authorization, timer-driven correction or Windows EXE call.
- Clock correction remains managed by Linux system settings. This is a read-only
  status implementation, NOT a port of Windows automatic/manual correction.
- A system-reported synchronized state is NOT an independent offset measurement
  or a guaranteed sub-100ms accuracy check.
- Reference: https://www.freedesktop.org/software/systemd/man/251/timedatectl.html

Verification:
- The Linux qmake target now includes the existing shared Scheduler source/header
  and current map, seasonal, alert and flag resources previously listed only in
  the Windows target. Scheduler source/behavior is not edited.
- Native Linux C++11/-pedantic-errors smoke target exercises real ONNX inference,
  synthetic CW at 15/20/25/30 WPM, checksum rejection, Qt menu/diagnostics and
  asynchronous clock success/failure/timeout paths using temporary fake programs.
- No physical radio/audio/serial/PTT device, system clock or installed program
  settings are used by tests. Synthetic CW is not off-air/hardware validation.
- Full application compile follows the smoke test in the same Ubuntu 22.04 job.
- Logs are CI artifacts, not a Linux release or installer. Other Windows-only
  mode transports and integration/packaging still require Linux work and testing.

Do not rerun prepare-source.py or prepare-port.py over this already modified
Linux development copy. Original r301 and all older frozen Windows sources are
immutable. Backup schedules and local WSL installation are outside this task.
