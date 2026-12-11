# FTFlow - SV5BYP Edition


## Latest: r276

Classical BPSK/QPSK modes, readable receive text, PSK Autostop and date/time/SNR/IMD message fields. Existing user memories and settings are preserved. The experimental third CW decoder and model are not included. See the [release notes](https://github.com/sv5byp/FTFlow/releases/tag/r276) for supported variants and details.


Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r276

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r276)

Run Windows-x64-Setup.exe for a normal per-user Windows installation. Close FTFlow and install into its existing folder; settings and logs are retained. Existing signed-updater users can use Help > Check for updates. The installer does not search for or move existing portable folders.

New in r276: classical BPSK/QPSK variants, PSK Autostop, readable uncertain receive characters, local/UTC date/time and valid BPSK31 SNR/idle IMD message fields, neutral factory PSK templates and a New PSK modes welcome. Existing saved memories and options are not replaced. DeepCW v2 is the standard CW decoder. Install Setup for the complete feature set; the legacy automatic program update does not include the new PACTOR companion. PACTOR runtime does not support Windows 7. See release notes for details.

Includes the previous Olivia / Contestia and PSK improvements, standard RSID, direct Modes switching, live message editing, saved window layouts and the three-column My / His / General memory editor. Existing personal message banks are retained; optional CW r256 / PSK r256 example profiles keep their original names.

Alerts compare the complete native logbook together with ADIF history, fixing false New/New-on-band notices from incomplete exports. Callsign, DXCC, continent, grid and CQ/ITU criteria retain current-mode and band scope. Includes startup/control fixes, mode selection during reception, saved resizable operating panes and combined Now / Queue. Hover help waits three stationary seconds, stays up to ten seconds, and hides on any pointer movement. Recorded voices Dimitris/Dikaia use a selected PC output separate from radio audio.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY, classical BPSK/QPSK, Olivia/Contestia, manual JS8, WSPR and experimental PACTOR-I RX. Message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW uses original DeepCW v2 as its standard decoder. The supplied independent CW_GR engine retains its original CWDXCall/SV1AZL source attribution. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox. PACTOR-I is receive-only; its external runtime is supplied by Setup.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.

