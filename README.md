# FTFlow - SV5BYP Edition

Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r256

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r256)

Run Windows-x64-Setup.exe for a normal per-user Windows installation. Close FTFlow and install into its existing folder; settings and logs are retained. Existing signed-updater users can use Help > Check for updates. The installer does not search for or move existing portable folders.

New in r256: Olivia / Contestia with standard RSID, FT spectrum above 2D/3D waterfalls, improved PSK acquisition/AFC, compact shared controls and direct Modes switching. The common F editor presents existing My / His / General tags in three columns. New CW/PSK message examples and their per-key options are available as CW r256 / PSK r256 profiles without replacing personal banks. Sent text is echoed in RX, F definitions can be edited during TX, and window layouts can be resized, saved and reset. Corrected FT4 40m and JS8 160m presets. See release notes for details and validation.

Alerts compare the complete native logbook together with ADIF history, fixing false New/New-on-band notices from incomplete exports. Callsign, DXCC, continent, grid and CQ/ITU criteria retain current-mode and band scope. Includes startup/control fixes, mode selection during reception, saved resizable operating panes and combined Now / Queue. Hover help waits three stationary seconds, stays up to ten seconds, and hides on any pointer movement. Recorded voices Dimitris/Dikaia use a selected PC output separate from radio audio.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY, PSK31/PSK63, Olivia/Contestia, manual JS8 and WSPR. Message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW choices are CW_GR and original DeepCW v2. The supplied independent CW_GR engine retains its original CWDXCall/SV1AZL source attribution. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox. PACTOR is excluded.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.
