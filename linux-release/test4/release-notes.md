## FTFlow for Linux — test release 4

Native **Linux x86_64 installer**, based on FTFlow r301, for colleagues who would like to help test the Linux edition. This is a **pre-release**, separate from the stable Windows release. Windows downloads and automatic updates remain unchanged.

### Install on Ubuntu 22.04 or 24.04

Download **FTFlow-r301-Linux-test4-amd64.deb**, open a terminal in its folder and run:

```sh
sudo apt install ./FTFlow-r301-Linux-test4-amd64.deb
```

Start **FTFlow** from the applications menu, or run `ftflow` as your normal user. The installer adds the application icon and installs the required system libraries. Internet access may be needed for dependencies.

On first use, enter your own callsign and locator, then select your radio's sound input/output and CAT/PTT settings. The initial mode is FT8, with monitoring off and no CAT/PTT port selected. Personal settings and logs are stored in `~/.local/share/ftflow/` (or `$XDG_DATA_HOME/ftflow`). Keep a backup of this folder. Reinstallation, upgrade and removal preserve it.

### What has been checked

- Installation, startup, reinstallation, version upgrade, removal and personal-data preservation on **Ubuntu 22.04 and 24.04**, using the same installer.
- Window placement, separate user profiles, menu/icon installation and read-only program files.
- DeepCW v2 and Linux clock-status checks; native audio and CAT/PTT tests with virtual audio devices and serial ports.

**Real radio/USB hardware testing is still needed.** Please initially check transmission with RF disabled or a dummy load. Report your Linux version, radio model, sound-device names, serial paths, PTT method and exact error message.

This package targets Ubuntu 22.04/24.04 x86_64. Other compatible Debian-based distributions need testing. It is not an ARM, 32-bit, RPM or macOS package. Optional external Windows engines, including GR_SV1AZL and external JS8/WSPR engines, are not included. Time synchronization is managed by Linux. No Linux automatic-update channel has been published.

English and Greek instructions and SHA-256 checksums are attached below.

### Source and licences

The installer includes original licence notices, the Linux changes and the exact ONNX Runtime notices. For corresponding source, apply the attached **FTFlow-r301-Linux-test4-source-overlay.zip** to the [r301 base source](https://github.com/sv5byp/FTFlow/releases/download/r301/FTflow-SV5BYP-r301-source.zip). The base SHA-256 is `d2c51400d28adbc83cf5bb9851c003a6c4e28e944285143731fe2ba115870ea5`.

The [tested Linux build and installation checks](https://github.com/sv5byp/FTFlow/actions/runs/52911680206) and [Linux source/build workflow](https://github.com/sv5byp/FTFlow/tree/36b9e9dd9fd0f7c9b81e3a21d4f78e495b9d92b4/linux-port) are available for review. FTFlow is GPL-3.0-or-later; original third-party licences apply to their components.
