# FTFlow - SV5BYP Edition

## Latest: r292

Radio CW provides optional USB DTR/RTS keying. Direct serial CAT on FTDX10, FT-710 and IC-7300 automatically selects the remembered CW/CW-R mode when entering Radio CW, and restores digital USB when leaving for an audio mode or selecting Audio CW. Transmission waits for CAT confirmation. Configure the radio USB keying line and break-in manually. Audio CW remains the default; receive decoders, other modes, settings and contacts are retained. Physical-radio validation is pending; native CW and automatic CW transitions are optional trial features. See the [release notes](https://github.com/sv5byp/FTFlow/releases/tag/r292).

Use Help > Check for updates for the signed automatic update, or download Setup. The existing updater format and security protections are unchanged.

Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r292

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r292)

Close FTFlow and run Windows-x64-Setup.exe into its existing folder. Saved settings and logs are retained. Existing users can use Help > Check for updates; the automatic-update channel now offers r292. The installer does not search for or move existing portable folders.

This version refines RTTY AFC and exchange recognition, and permits idle FT Auto Call sequence changes when Now and Queue are empty. DeepCW v2 remains the default; GR_SV1AZL is also available without an activation code. The full operating-system matrix has not been tested.

Includes the previous Olivia / Contestia and PSK improvements, standard RSID, direct Modes switching, live message editing, saved window layouts and the three-column My / His / General memory editor. Existing personal message banks are retained; optional CW r256 / PSK r256 example profiles keep their original names.

Alerts compare the complete native logbook together with ADIF history, fixing false New/New-on-band notices from incomplete exports. Callsign, DXCC, continent, grid and CQ/ITU criteria retain current-mode and band scope. Includes startup/control fixes, mode selection during reception, saved resizable operating panes and combined Now / Queue. Hover help waits three stationary seconds, stays up to ten seconds, and hides on any pointer movement. Recorded voices Dimitris/Dikaia use a selected PC output separate from radio audio.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY, classical BPSK/QPSK, Olivia/Contestia, manual JS8, WSPR. Message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW uses original DeepCW v2 as its standard decoder. The supplied independent GR_SV1AZL engine retains its original CWDXCall/SV1AZL source attribution. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.

