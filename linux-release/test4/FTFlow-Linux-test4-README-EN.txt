FTFlow Linux - r301 test 4 - Ubuntu / Debian x86_64 installer

INSTALL
Use 64-bit Ubuntu 22.04 or 24.04. This .deb is also intended for compatible
Debian-based systems, which still need operator testing. It is not a Windows
installer and does not support ARM or 32-bit Linux.
Open the .deb with your Software Installer. Alternatively open a terminal in
the downloaded file's folder and run:
  sudo apt install ./FTFlow-r301-Linux-test4-amd64.deb
APT installs the required system libraries. An internet connection may be needed
for dependencies. Start FTFlow from the Applications menu or run: ftflow
Run it as your normal user. Do not start the application with sudo.

FIRST START AND DATA
The first launch starts in FT8 on 20m, with monitoring off and no CAT/PTT port
selected. Enter your own station details, then select audio and radio settings.
Personal settings, F memories and QSO logs are kept in ~/.local/share/ftflow/
(or $XDG_DATA_HOME/ftflow when that variable is set). Back up this whole folder.
No Windows settings are imported or changed. Existing Linux settings are kept.
Reinstall/upgrade does not overwrite your personal profile. Uninstalling with
  sudo apt remove ftflow
leaves this profile and its logs available. Close FTFlow before upgrading.

AUDIO
Open Sound Settings and choose the actual radio USB input AND output. The new
mode windows support native PulseAudio (including PipeWire's PulseAudio server)
or ALSA devices. A missing selected device is reported, not silently replaced.
Use the radio's DATA-U/DIGU setup for FT8/FT4/FT2, RTTY, PSK and Audio CW.
Stop TX cancels software audio and releases the configured PTT route.

CAT / PTT
Use Interface Control and your radio's direct profile. USB serial ports are
typically /dev/ttyUSB0, /dev/ttyUSB1 or /dev/ttyACM0. Check the actual CAT and
PTT/keying ports; do not assume port numbering. Close competing radio programs.
On Ubuntu, serial device access usually requires membership in dialout:
  sudo usermod -aG dialout "$USER"
Log out and back in after a group change. The installer does not change groups
or device permissions. Select CAT PTT or a suitable unused DTR/RTS line for
your cable. Do not enable RTS keying while RTS/CTS flow control owns the line.

RADIO CW
Use DeepCW v2. Select Radio CW and complete the existing keying configuration.
Software keying requires fresh CAT confirmation that the radio is in CW mode.
Leaving Radio CW retains the existing confirmed return to DATA-U/DIGU. Consult
the included Radio CW help for the IC-7300 and Yaesu examples. Linux driver and
USB timing still require tests on real equipment, initially with RF disabled
or a dummy load. A USB driver can briefly change modem lines when opening.

FEATURES AND TEST LIMITS
FT8/FT4/FT2, maps, spectrum/waterfalls, display choices, filters and Scheduler
use the existing Linux application code. New-mode audio/CAT/PTT and DeepCW v2
use native Linux libraries. Automated checks use virtual audio and serial
devices; they are not real-radio acceptance tests. Optional external Windows
engines, including GR_SV1AZL and external JS8/WSPR engines, are not included.
Linux time synchronization is managed by the operating system; FTFlow displays
its status. No Linux automatic-update channel has been published.

REPORTING
Please report your Linux version, radio model, selected sound device names,
serial paths, PTT method and exact error text. Source-overlay and licence files
are installed in /usr/share/doc/ftflow/. The exact base source URL and SHA256
are in SOURCE.txt. This is a separate Linux test release, not a stable release.
The stable Windows edition is unchanged.
