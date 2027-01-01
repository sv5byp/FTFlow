Native FTFlow trial for **Intel Macs (x86_64)** and **Apple Silicon (arm64, M1 and later)**.

## Requirements and installation

- **macOS 15 Sequoia or newer**, with a display of at least **1440 x 900** (1440 x 790 usable desktop).
- Choose the `.dmg` matching your Mac. Open it, drag **FTFlow** into **Applications**, eject the image, then start FTFlow from Applications.
- Read **FTFlow-Mac-test1-README-EN.txt** below for the full English installation and radio setup instructions.
- These trial applications are ad-hoc signed and **not Apple-notarized**. If macOS blocks first launch, follow the English guide to approve the verified download in Privacy & Security. Keep system protection enabled.

## Included in this trial

Native FT8, FT4, FT2, RTTY, classical PSK/QPSK, Olivia/Contestia and CW with DeepCW; maps, spectrum, waterfalls, native audio and serial CAT/PTT. Personal settings, message memories and logs are stored separately from the app and retained when replacing it.

JTTY, JS8, WSPR and the external GR_SV1AZL companion are not included. Clock correction is managed by macOS. This trial has no automatic updater.

Both architectures passed native build, interface, installed-app, profile persistence, synthetic decoder and virtual audio/serial tests. **Testing with real Mac/radio/USB audio hardware is still required.** Please report your Mac model/chip, macOS version, radio model, mode tested and any errors.

This separate prerelease contains the exact previously reviewed installers, without rebuilding. **Windows and Linux releases and their update channels remain unchanged.**

## Source and licences

The paired source-overlay ZIPs below apply to the immutable [r301 source ZIP](https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip) (SHA-256 `d2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5`).

Exact tested source/build recipes: commit [`c87f30a6878fe21a8481868cd83b55e8a9d07ff1`](https://github.com/sv5byp/FTFlow/tree/c87f30a6878fe21a8481868cd83b55e8a9d07ff1), `macos-port/build.sh` and `.github/workflows/macos-probe.yml`. FTFlow source and third-party licence notices are included in the application Resources and source packages. `SHA256SUMS-Mac-test1.txt` covers every attached installer, source and guide.
