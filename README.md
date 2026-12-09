# FTFlow - SV5BYP Edition

Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r258

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r258)

Run Windows-x64-Setup.exe for a normal per-user Windows installation. Close FTFlow and install into its existing folder; settings and logs are retained. Existing signed-updater users can use Help > Check for updates. The installer does not search for or move existing portable folders.

New in r258: fixed oversized blank bands above Receive and Transmit, with compact captions and thin draggable dividers. improved 3D Surface lighting, a calmer noise floor and depth fading, with the Classic style unchanged. A stronger, colourful FT spectrum above both 2D and 3D waterfalls retains smooth peak shape. Compact CW/RTTY/PSK/Olivia windows keep Send, Stop TX and F keys visible; QSO details can be hidden and restored. Audio TX/RX frequencies have clear decimal display and share one control group. Clean mode-window titles and updated Help are included. Alerts announce qualifying callsigns on sightings 1, 3 and 5, then at most once per ten minutes for each callsign, band and mode.

Includes the previous Olivia / Contestia and PSK improvements, standard RSID, direct Modes switching, live message editing, saved window layouts and the three-column My / His / General memory editor. Existing personal message banks are retained; optional CW r256 / PSK r256 example profiles keep their original names.

Alerts compare the complete native logbook together with ADIF history, fixing false New/New-on-band notices from incomplete exports. Callsign, DXCC, continent, grid and CQ/ITU criteria retain current-mode and band scope. Includes startup/control fixes, mode selection during reception, saved resizable operating panes and combined Now / Queue. Hover help waits three stationary seconds, stays up to ten seconds, and hides on any pointer movement. Recorded voices Dimitris/Dikaia use a selected PC output separate from radio audio.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY, PSK31/PSK63, Olivia/Contestia, manual JS8 and WSPR. Message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW choices are CW_GR and original DeepCW v2. The supplied independent CW_GR engine retains its original CWDXCall/SV1AZL source attribution. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox. PACTOR is excluded.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.
