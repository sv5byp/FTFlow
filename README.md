# FTFlow — SV5BYP Edition

Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r220

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r220)

Run the Windows-x64-Setup.exe for a normal per-user Windows installation. Existing signed-updater users can use Help > Check for updates. Settings and logs are retained. The installer does not search for or move existing portable folders.

New in r220: FT2 has the same five offline maps, layers, zoom, grayline and separate map window as FT4/FT8. Callsigns are restored on both 2D and 3D waterfalls in FT8/FT4/FT2. Addressed callers have bounded queue priority without interrupting active QSOs.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY and manual JS8. New message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW choices include independent CWDXCall by SV1AZL, original DeepCW v2 and DeepCW VE3NEA. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox. PACTOR is excluded.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.
