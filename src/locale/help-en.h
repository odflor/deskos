#define HELP_COMMANDS \
    "Desktop Operating System - CONSOLE AND DRIVES\r\n" \
    "\r\n" \
    "A: to D: select IEC devices 8 to 11. M: selects Expanded Memory.\r\n" \
    "Prefix external commands with the drive, for example A:COMPOSE demo.\r\n" \
    "The prefix selects the executable drive. The active drive stays the same.\r\n" \
    "Use . or .: to refer to the active drive. Example: DIR .\r\n" \
    "F3 recalls the last shell command so you can edit it.\r\n" \
    "\r\n" \
    "CLS clears the screen. VER shows the version.\r\n" \
    "MEM shows the memory map. STATUS shows the last exit code.\r\n" \
    "HELP or the HELP key opens this guide.\r\n" \
    "EXIT closes the shell. Utilities print here. Apps open their own windows.\r\n"

#define HELP_FILES \
    "Desktop Operating System - FILES\r\n" \
    "\r\n" \
    "DIR [drive:][pattern] [/B] [/W] [/P]\r\n" \
    "  /B names only, /W columns, /P pause between pages.\r\n" \
    "COPY [drive:]source [[drive:]destination]\r\n" \
    "  Copies PRG, SEQ and USR. A drive-only destination keeps the name.\r\n" \
    "  Example: COPY *.txt M: copies matching files to M:.\r\n" \
    "  Existing destination files are preserved.\r\n" \
    "REN [drive:]source destination renames files on the same drive.\r\n" \
    "  Example: REN M:*.txt *.bak\r\n" \
    "DEL [drive:]pattern [/P] or ERASE [drive:]pattern [/P]\r\n" \
    "  Shows each filename and result. /P confirms each file.\r\n" \
    "  DEL * and DEL *.* ask for confirmation before deleting matches.\r\n" \
    "CHKDSK drive: checks and repairs IEC disks or M:. Use . for active drive.\r\n" \
    "  IEC DOS validation can discard files that were left open.\r\n" \
    "* matches several characters. ? matches one character.\r\n"

#define HELP_PROGRAMS \
    "Desktop Operating System - PROGRAMS AND BATCH FILES\r\n" \
    "\r\n" \
    "RUN [drive:]name [args] or just type the name.\r\n" \
    "Without an extension, DESK-OS checks .bat, .cmd and .prg in that order.\r\n" \
    "A PRG with the DESK-OS BASIC header runs through BASRUN.\r\n" \
    "BASRUN [drive:]name[.prg] runs compiled BASIC. Esc stops it.\r\n" \
    "\r\n" \
    "Store batch files as SEQ with a .bat extension.\r\n" \
    "Batch commands include ECHO, REM, PAUSE, GOTO, CALL, IF and SHIFT.\r\n" \
    "Use %0 to %9 for arguments and @ to hide a line from the echo.\r\n" \
    "A batch can run a BASIC PRG by name. Enter resumes after BASRUN.\r\n" \
    "\r\n" \
    "RUN128 and RUN64 leave DESK-OS to launch a native PRG.\r\n" \
    "RUN128 [drive:]file [BASIC|decimal address] runs in C128 mode.\r\n" \
    "RUN64  [drive:]file [BASIC|decimal address] runs in C64 mode.\r\n" \
    "Quote native names with spaces, for example RUN64 B:\"my game.prg\".\r\n"

#define HELP_EDIT \
    "Desktop Operating System - EDIT AND FILE DIALOGS\r\n" \
    "\r\n" \
    "EDIT [file] opens a SEQ file. Default extension: .txt. Limit: 31 KiB.\r\n" \
    "F7 opens menus. Use arrows, Enter to choose and Esc to close.\r\n" \
    "F1 Open and F3 Save. File > New clears the editor after confirmation.\r\n" \
    "File > Save as chooses a different name or drive.\r\n" \
    "F2/F4: document start/end. F6/F8: line start/end.\r\n" \
    "Ctrl+U/Ctrl+D: page up/down. Tab inserts four spaces.\r\n" \
    "CLR/HOME goes to the start in EDIT, BASIC and COMPOSE.\r\n" \
    "F5 marks the selection start. Esc clears it.\r\n" \
    "Ctrl+C/Ctrl+X/Ctrl+V: copy, cut and paste. Clipboard: 512 bytes.\r\n" \
    "\r\n" \
    "In file dialogs, F2 changes drive and F1 opens the file list.\r\n" \
    "Enter on an empty name also opens the list. Esc cancels.\r\n" \
    "Save suggests the current filename and drive.\r\n" \
    "Open and Save show a shared multicolor progress bar.\r\n"

#define HELP_BASIC \
    "Desktop Operating System - BASIC AND BASRUN\r\n" \
    "\r\n" \
    "BASIC [file.bas] edits SEQ source. Default extension: .bas.\r\n" \
    "Give a new source a name with F3 before compiling.\r\n" \
    "Ctrl+U/Ctrl+D move up/down one page in the source editor.\r\n" \
    "F7 > Run > Compile (Ctrl+B) produces a p-code .prg.\r\n" \
    "F7 > Run > Run (Ctrl+R) compiles, saves the .prg, then runs it.\r\n" \
    "The existing .prg is replaced once the new one has been saved.\r\n" \
    "Errors show a dialog. Closing it moves to the problem line.\r\n" \
    "\r\n" \
    "BASRUN name.prg, RUN name.prg or just name runs the saved program.\r\n" \
    "In BASIC, Esc stops execution. At the end, Enter or Esc returns.\r\n" \
    "BASIC source: 12 KiB and 256 numbered lines. P-code: 8 KiB.\r\n" \
    "Use one statement per line, with ascending line numbers.\r\n" \
    "The editor runs programs with up to seven arrays. BASRUN allows more.\r\n" \
    "Examples: BASIC circuit.bas and BASIC sky-arc.bas.\r\n"

#define HELP_MUSIC \
    "Desktop Operating System - COMPOSE AND PLAY\r\n" \
    "\r\n" \
    "COMPOSE and PLAY run in Bank 1. PLAY loads up to 33 KiB per song.\r\n" \
    "COMPOSE [song.mus] opens a historic SIDPlayer tune on the active drive.\r\n" \
    "It also looks for a matching .str (stereo) and .wds (lyrics).\r\n" \
    "512 editable rows. Longer imports display the beginning of the tune.\r\n" \
    "F7 opens menus. F1 Open, F3 Save, F5 Preview. Esc stops playback.\r\n" \
    "F2/F4 seek the song ends. F6/F8 seek the first/last voice in a row.\r\n" \
    "Ctrl+U/Ctrl+D move back/forward 16 rows across song patterns.\r\n" \
    "Z S X D C V G B H N J M enter notes. < and > change octave.\r\n" \
    "Space cuts a note. DEL clears a cell. +/- changes BPM.\r\n" \
    "Ctrl+I extends a note. Ctrl+K removes empty rows below it.\r\n" \
    "Song menu: order, subtitle, waveform and second SID address.\r\n" \
    "During preview, press 1-6 to toggle voices.\r\n" \
    "\r\n" \
    "PLAY [drive:]song[.mus] [mono|SID address]\r\n" \
    "PLAY shows 3 meters, or 6 with a .str, and lyrics from .wds.\r\n" \
    "Example: PLAY B:canon-in-d D420. Esc or STOP ends playback.\r\n"

#define HELP_MEMORY \
    "Desktop Operating System - EXPANDED MEMORY AND SESSIONS\r\n" \
    "\r\n" \
    "FORMAT M: initializes REU or GeoRAM/NeoRAM. /F allows reformatting.\r\n" \
    "M: selects Expanded Memory. It stores files and .swp sessions.\r\n" \
    "Files use 512-byte blocks on M:.\r\n" \
    "Alt+Tab or Ctrl+Y opens the session menu when M: is mounted.\r\n" \
    "Ctrl+F maximizes/restores, Ctrl+L moves, Ctrl+E resizes, Ctrl+N minimizes.\r\n" \
    "In an open menu, press the key in brackets to choose its item.\r\n" \
    "Select a session with the arrow keys and press Enter to resume it.\r\n" \
    "Session names start with the executable name, for example compose0.\r\n" \
    "Select a window to restore it. Close the active editor with Ctrl+W.\r\n" \
    "Esc returns to the current screen. Close disk channels before switching.\r\n" \
    "If expanded memory survives a reset, sessions can be resumed.\r\n"

#define HELP_NEXT "\r\nEnter: next    Esc: return"
#define HELP_END "\r\nEnter or Esc: return"
