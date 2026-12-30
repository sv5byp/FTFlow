FTFlow Linux preview 01 - BASE r301 - FOR OPERATOR TESTING ONLY

This is a separate experimental Linux build, not a public release or a Windows
update. Tested build target: Ubuntu 22.04 x86_64. Other distributions need testing.
No Windows program, settings or auto-update channel is installed or modified.

RUN
Extract the archive into a writable folder in your home directory. Keep the
whole extracted folder together, including decoders/e04. Run:
  ./start-FTFlow.sh

System runtime dependencies on Ubuntu 22.04 (install manually if absent):
  sudo apt install libqt5widgets5 libqt5network5 libqt5websockets5 libqt5multimedia5 libasound2 libpulse0 libfftw3-double3 libqt5gui5 libxkbcommon-x11-0 libxcb-xinerama0
The package uses system Qt libraries. It is not a self-contained AppImage.
Do not run FTFlow as root. Settings and logs are stored only inside this separate
preview folder; keep that folder if you want to retain Linux settings.

AUDIO
Open Sound Settings and select the actual radio USB input AND output. The new
mode windows support native PulseAudio (including PipeWire's PulseAudio server)
or ALSA devices. Device choices use the existing selectors. The selected output
is never silently replaced by another device if it is missing.
Use the radio's DATA-U/DIGU setup for FT8/FT4/FT2, RTTY, PSK, Olivia/Contestia and
Audio CW. Stop TX cancels the queued software audio and releases the PTT route.

CAT / PTT
Use Interface Control with the existing direct radio profile. On Linux the USB
ports are typically /dev/ttyUSB0, /dev/ttyUSB1, or /dev/ttyACM0. Check the actual
ports assigned to CAT and to the PTT/keying lines; do not assume port numbering.
Close other programs using the same port. Linux denies access without the proper
device permission. On Ubuntu serial users normally belong to the dialout group:
  sudo usermod -aG dialout "$USER"
Log out and back in after a group change. Do not solve permissions by running the
program as root or making every device world-writable.
Select CAT PTT, or a supported unused DTR/RTS line, as appropriate for your cable.
Port and modem-line failures are reported instead of pretending keying succeeded.

RADIO CW
Use DeepCW v2. Select Radio CW and complete the existing keying configuration.
The radio must report CW through CAT before software keying can start. Leaving
Radio CW requires the existing DATA-U/DIGU confirmation. Do not use RTS for keying
when RTS/CTS flow control owns it. Linux USB driver timing and physical keying
have not yet been verified on an operator's radio; first check with RF disabled
or a dummy load. A USB driver can change modem-line state briefly when opened.

SCOPE AND LIMITS
CI uses virtual PulseAudio sinks/monitor capture, ALSA null PCM and private PTYs,
plus injected modem-line control; these are not physical-radio acceptance tests.
FT8/FT4/FT2 retain the existing Linux audio/serial paths. New sound output covers
the RTTY/PSK/Olivia/Contestia/Audio-CW worker. DeepCW uses native Linux ORT 1.20.1.
Optional Windows external engines/integrations are not included; GR_SV1AZL,
JS8/WSPR external engines still need Linux work. Use supported modes for this
first preview. The Linux clock menu reads OS sync status; the OS manages time
correction. No independent time-offset measurement or Linux updater is included.

Report Linux version, radio model, selected audio names, serial paths, PTT method,
and the exact error text. Preview logs/settings are separate from Windows.
Source and original licenses are included/referenced in SOURCE.txt and source-overlay.
