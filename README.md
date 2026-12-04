# FTFlow — SV5BYP Edition

Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r232

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r232)

Run the Windows-x64-Setup.exe for a normal per-user Windows installation. Existing signed-updater users can use Help > Check for updates. Settings and logs are retained. The installer does not search for or move existing portable folders.

New in r232: Alerts use the complete native logbook together with ADIF history, fixing false New/New-on-band notices caused by incomplete ADIF exports. Callsign, DXCC, continent, grid and CQ/ITU criteria retain their current-mode and band scope. History loads in the background and is revalidated when either file changes. Unavailable or incomplete history cannot fabricate New alerts. Includes the recent first-startup waterfall/control fix, safe mode selection during reception, saved resizable operating panes, combined Queue/Now, and improved message handling. Hover help appears after three stationary seconds for five seconds. Recorded voices Dimitris/Dikaia use a selected PC output separate from radio audio.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY and manual JS8. New message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW choices include CWTest, original DeepCW v2 and DeepCW VE3NEA. The supplied independent CWTest engine retains its original CWDXCall/SV1AZL source attribution. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox. PACTOR is excluded.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.
