# FTFlow — SV5BYP Edition

Windows x64 amateur-radio software continuing the full FTFlow line, based on MSHV.

## Download r226

[Windows Setup, corresponding source and checksums](https://github.com/sv5byp/FTFlow/releases/tag/r226)

Run the Windows-x64-Setup.exe for a normal per-user Windows installation. Existing signed-updater users can use Help > Check for updates. Settings and logs are retained. The installer does not search for or move existing portable folders.

New in r226: more space on both sides of the central Auto CQ/Auto Call/PTT group, with unchanged button sizes and internal spacing. Readable written Alerts retain all twelve criteria and give callsign announcements more room, with smaller labels and no routine status/count row. Hover explanations appear after two seconds, stay visible while hovered, and switch immediately between help targets. Stored-message buttons preview their saved text. Alerts include New/New on band criteria, custom patterns and call-first messages. Recorded voices Dimitris/Dikaia use an explicitly selected PC output separate from radio audio. Only CQ/73 restricts announcements to CQ/73/RR73 when enabled, or all received stations when disabled. ADIF comparisons always use the current FT8/FT4/FT2 mode. The Alerts tab turns green when a rule is active. Previous FT2 maps, waterfall callsigns and addressed-caller queue reserve are retained.

Modes: FT8/FT4/FT2, RTTY, CW, JTTY and manual JS8. New message command `<logQso>` stores the contact when playback reaches it and transmission ends; the command is never transmitted. CW/RTTY default reports are 599. The remote Call turns yellow for a previous QSO on the same band and in the same mode; historical Name/QTH/Locator are recalled from that mode across bands.

CW choices include independent CWDXCall by SV1AZL, original DeepCW v2 and DeepCW VE3NEA. Original archives, attribution and compatibility notes are included. Publication permission for the supplied CWDXCall code was confirmed by the operator. JS8 has five selectable speeds, one active receive speed, without automatic heartbeat, relay or inbox. PACTOR is excluded.

Optional saved clock correction defaults OFF. Validation uses synthetic/file input and fake audio/PTT; no physical-radio decoding superiority is claimed. Original MSHV/GPL credits, decoder/runtime licences and corresponding source are included.
