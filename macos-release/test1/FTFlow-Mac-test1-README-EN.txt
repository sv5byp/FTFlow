FTFlow r301 - macOS trial 1

Requirements: macOS 15 (Sequoia) or newer. Use x86_64 for Intel Macs;
use arm64 for Apple Silicon (M1 and later). No Windows/Linux installation changes.
Display: 1440 x 900 or higher, with at least 1440 x 790 usable desktop space.

Open the .dmg and drag FTFlow to Applications. Eject the image, then open FTFlow
from Applications. This trial uses an ad-hoc signature and is NOT
Apple-notarized. macOS may require approval in System Settings > Privacy & Security
after the first attempt to open it. Only approve the exact file from the official FTFlow GitHub release
and verified against its SHA-256. Do not disable system security globally.

On first use monitoring and CAT/PTT are OFF. Set your callsign and locator, then
select the radio audio input/output in Sound Settings. Allow macOS microphone
access when asked. Set the appropriate USB CAT and optional separate keying port
in Interface Control, matching the baud rate in your radio. USB serial drivers
may be required by the radio manufacturer. Do not allow another program to own
the same serial port. Test reception and PTT at low power first.

Personal data is stored in ~/Library/Application Support/FTFlow. Replacing the
application preserves this folder, including settings, F memories and QSO logs.
Copy that folder for your own backups. Do not run FTFlow from the mounted image.
No automatic updater is provided for this macOS trial.

Included: native FT8/FT4/FT2, RTTY, PSK/QPSK, Olivia/Contestia, CW with DeepCW,
maps, spectrum/waterfalls and native audio/CAT/PTT.
JTTY, JS8, WSPR and the external GR_SV1AZL companion are not included in this
first trial; their unavailable choices are disabled. Clock correction remains managed by macOS Date & Time settings.
Physical Mac/radio/USB audio testing is still required; automated tests use
private serial terminals and injected audio callbacks, without on-air operation.

Please report: Mac model/chip, macOS version, radio model, selected audio/CAT
devices, mode tested and any error. Test receive, transmit, log saving, closing
and reopening, and confirm that your settings remain intact.

Source and third-party licence notices are inside the application Resources.
This is a public testing prerelease, not a stable macOS release.

Official trial downloads:
https://github.com/sv5byp/FTFlow/releases/tag/macos-r301-test1

Corresponding source: use the attached per-architecture source-overlay ZIP with
the immutable r301 base:
https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip
Base SHA-256: d2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5
Exact tested build recipes and source commit:
https://github.com/sv5byp/FTFlow/tree/c87f30a6878fe21a8481868cd83b55e8a9d07ff1/macos-port
FTFlow and third-party licence notices are included in the application and source.
