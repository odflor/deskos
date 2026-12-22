# DESK-OS Developer Guidelines

## Approved desktop architecture

These decisions take precedence over the 0.5 prototype and historical plans below. Implementation is in transition. FoxPro for DOS is the primary interaction reference, alongside GEOS 128, classic Macintosh and Norton Desktop.

### Execution and storage

- Kernel and desktop share one resident Bank 0 program with small accessories. Only one Bank 1 CMDP runs at a time. Ordinary applications cooperate through events and access hardware and I/O through the ABI. This is a programming contract. No preemptive multitasking.
- A REU or GeoRAM with at least 512 KiB (524,288 bytes) is mandatory. Without suitable memory, stop at a permanent color-changing requirements notice. The desktop requires M: for files and swap. On an incompatible signature, version or capacity, warn about losing files and sessions. Only Y authorizes formatting. N or Esc stops startup without formatting. Read errors stop startup without offering a format. Verify the mount before continuing.
- Save each instance's execution context, declared memory, geometry, scroll offset and visual backing in expanded memory. A full 78 × 21 character and attribute copy takes 3,276 bytes. Repaint exposed inactive areas from that copy.
- Selecting another CMDP by pointer, Alt+Tab or session swaps the current application out and restores the target. Report progress in the status line. Block switching with open IEC or M: files. Cancel and notify on insufficient space, preserving the active instance. After reboot offer compatible saved sessions only in Windows for manual recovery.
- SHELL is a CMDP application. Suspend it when launching another application in a new window and return to it when the child exits. Utilities are shell-only external commands. They share the shell console and have no separate window or bars. Filter them out of Applications and Windows by CMDP header, regardless of filename. Closing the last application leaves the desktop active.

### Windows and input

- On the 80 × 25 VDC screen the active CMDP or desktop owns both the top menu and bottom status line. The kernel owns Desktop, the hamburger and Windows. Status is informational only, without task buttons. The 80 × 23 workspace fits a maximized 78 × 21 client area matching the virtual surface. Embed scrollbars in the borders.
- Allow overlapping windows inside the workspace. The desktop never scrolls. Support close, minimize, maximize, restore, move and resize. Applications set size limits and resize permission. Show outlines while dragging, then repair affected regions and request a redraw even after a move.
- Clip and scroll fixed content such as COMPOSE. EDIT and BASIC adapt to the viewport. Events cover input, menus, focus, resizing, scrolling, repaint, resume and close.
- Minimized windows disappear but remain listed in Windows. Clicking the background focuses the desktop with windows visible. Return to desktop suspends the active program and hides windows. Restore only the last active one unless a specific session is selected.
- All functions work by keyboard. Optionally select mouse on port 1 or joystick on port 2 in Control Panel. No right-click action or context menus for now. Configurable text backgrounds and themes with an icon-free desktop.

### Menus, applications and files

- The hamburger contains Calculator, Notes, .mus player, future text chat, Puzzle, Calendar, Shell, Control Panel and Return to desktop. Small Bank 0 accessories stay on top when unfocused without swapping. Provide a global text clipboard.
- Power off is the last System menu entry. Block shutdown with open files. List suspended sessions and allow cancellation with N or Esc. After confirmation, or immediately without suspended sessions, halt with the safe power-off message. EXIT closes only the shell.
- Calendar, Shell, Control Panel and file manager are Bank 1 CMDPs. Open Control Panel (`control.cmd`) from Desktop, Applications or Shell. The Desktop shortcut resumes a suspended instance or loads it from A:. Save as default stores the input mode in `A:control.cfg` for the next boot. All CMDPs allow multiple instances. Only hamburger shortcuts reuse an existing instance. Windows selects a specific instance. Shortcut selection among multiple matches remains open.
- Desktop launching is menu based. Scan the active drive for CMDPs on drive change and rebuild Applications without a persistent registry. Account for media replacement on the same IEC device. Fixed associations are .TXT → EDIT, .BAS → BASIC, .MUS → music playback and .CMD → loader. Deletion is permanent, without trash.
- Accept Commodore filenames up to 16 PETSCII bytes including spaces and device-valid special characters. Quote names containing spaces in commands and strip syntax quotes. Preserve $5F (left arrow). Distinguish literals from patterns and disk commands.
- Bank 1 games use full screen, direct hardware access and custom glyphs. No window snapshot, suspension or swap. Pause music on entry. Require ABI return to the desktop with original fonts and environment restored. Fix or exclude noncompliant games.

### ABI transition

Desktop protocol revision 1 extends ABI 1 over the existing gateway and mailbox. See the [C contract](../src/kernel/desktop-abi.h). Check KRNL_DESKTOP_QUERY before use. Available today are clipped maximized output, status spans, keyboard polling and the existing 512-byte PETSCII clipboard. Inactive windows retain their visible contents on M:. The pointer supports a mouse or joystick. Exclusive game mode remains pending. Boot opens the resident desktop. F7 or Return opens Desktop. SHELL.CMD loads in Bank 1 with a maximized view, per-instance visual backing and batch frames. A mounted M: enables suspension, child launch and return to the shell. EDIT and BASIC request centered 70 × 18 frames (68 × 16 client area). COMPOSE starts maximized with a 70 × 18 restore size. Windows offers Maximize/Restore (Ctrl+F), Move (Ctrl+L), Resize (Ctrl+E) and Minimize (Ctrl+N). A nonselectable divider separates actions from sessions when both appear. Ctrl+Z is reserved for Undo. Arrow keys adjust the outline, Enter applies and Esc cancels. Geometry and scroll offsets persist through suspension. KRNL_WINDOW_SET accepts client dimensions, limits and a normal, maximized or minimized initial state. KRNL_WINDOW_INFO returns the viewport and its origin. Content must fit within 79 × 21 cells. Two side borders on an 80-column display leave 78 × 21 usable cells. SHELL and its utilities reserve $B000–$BFFF in Bank 1 for their shared console.

The desktop bar shows Desktop, Applications, Windows and Help. Help is always the last menu on the desktop and in CMDPs. Separate menu titles with two spaces and align F7 Menu to the right. The desktop and all CMDPs share Help → About DESK-OS, with the system version and the credit “Made by Crazy Retro Boy”. In CMDPs use [=] alone in place of Desktop. Keep Windows accessible even when empty. Show F7 Menu as the only shortcut on the top bar. Keep keyboard shortcuts out of the status bar. Utilities keep the shell menu and status bars. Left and Right cycle through menus. Up and Down select entries across page boundaries. Windows lists windows and sessions. Highlight titles in the bar without repeating them inside drop-downs. Applications appears only on the active desktop. Scan .cmd and BASIC .prg files only at desktop startup and when the active drive changes. Reuse the list across pages, menu visits and returns from applications. Show up to 16 entries per page. A–D and M change drives. After replacing a disk in the same drive, select another drive and switch back. F5 has no desktop binding. Close the directory before launch and validate the header at load time. Keep the previous screen visible while loading and report progress and errors on the status line.

## Historical 0.5 prototype reference

[Lineamientos en español](lineamientos-desk-os-es.md) · [English README](../README.md)

This document records the project's decisions, current interfaces, and proposed next steps. The shell identifies itself as **DESK-OS 0.5**. Use the source code as the reference for the current implementation.

## Design and follow-up work

### Real C128 validation

DESK-OS ran successfully on a real C128 with a 1541 Ultimate II+ emulating a 1571. That completes the 1571 configuration test. Address keyboard mapping issues as they are reproduced. Swap works on real hardware. Measuring and reviewing REU swap performance remains future work.

### Private M: volume and Bank 1 sessions

The kernel opens a centered session menu with Alt+Tab from the shell or the main keyboard loop in EDIT or COMPOSE. Ctrl+Y is an alternative in VICE. The menu lists suspended sessions and offers **Shell** from either application. Esc returns to the active context. The swap starts when you select a destination.

Canceling the session menu with Esc preserves the command line and cursor position in the shell. Resume the session in Windows and close the active window with [X] or Ctrl+W.

- Suspension requires compatible expanded memory with `M:` mounted. The kernel displays the reason if the volume is unavailable.
- The session manager shows progress and transfers data through the detected driver. Each `.swp` uses as many 512-byte blocks as it needs. The manager frees them after a successful resume. If saving fails, the current application can continue.
- A snapshot records the declared RAM size, that many bytes from `$1000` in Bank 1, and the execution context. The context includes the cc65 zero page, CPU stack, MMU map, and application drive. The manager verifies the CRC before restoring. EDIT redraws the screen after resuming.
- The loader closes its file before starting the CMDP. Session switching is blocked while an `M:` file is open or an IEC disk channel remains in the KERNAL logical file table.
- `EXIT` closes the shell. Power off lists suspended sessions and requests confirmation. N or Esc cancels.
- If expanded memory retains the volume across a restart, boot announces snapshots with a matching ABI, context size, language, and build identifier. Resume also checks the CRC and context. Swap has been tested on real hardware. Session recovery after restart was verified on a real C128 using the 1541 Ultimate II+ with REU persistence enabled. NeoRAM Remix uses the GeoRAM driver.

## Platform and boot

- Build for the Commodore 128 in native mode with cc65 (`-t c128`). The shell uses C, and application startups use ca65. The 80-column VDC console uses cc65 and KERNAL routines for screen, keyboard, and disk access.
- `build.ps1` uses `c1541` to package `boot`, `kernel`, `shell`, `ramprobe`, `reu.drv`, `geo.drv`, `hello.cmd`, `mem.cmd`, `copy.cmd`, `chkdsk.cmd`, `help.cmd`, `run128.cmd`, `run64.cmd`, `control.cmd`, `edit.cmd`, `compose.cmd`, and `play.cmd` into `build/desk-os.d71` for a 1571 at device 8. `tools/make-boot-sector.ps1` installs and reserves track 1, sector 0. The sector loads `BOOT` through the KERNAL and jumps to `$B380`. `BOOT` displays a centered cyan logo in PETSCII half-block characters and a centered 46-character bar on line 22 with eight colors moving in runs of three characters in this order: white, light gray, dark gray, light blue, dark blue, light red, dark red, and yellow. It loads `KERNEL` at `$1400`. The kernel calls the loader to read the initial `SHELL` while the bar continues to move. This sequence bypasses BASIC 7.0.
- The MMU exposes RAM at `$4000–$BFFF` and keeps the KERNAL, screen editor, and I/O visible. DESK-OS selects the VDC, disables the 40-column display, and enables 2 MHz mode.
- The launchers use two 1571 drives and a second SID at `$D420`. `run-vice` disables both expansions. The `-reu` and `-georam` variants enable the corresponding expansion. `boot.cmd` uses the normal launcher.

On Windows, run `build.cmd`, `run-vice.cmd`, `download-changes.cmd`, and `upload-changes.cmd` from PowerShell. Each launcher invokes its companion script with `-NoProfile -ExecutionPolicy Bypass` for that process.

## Shell and disks

| Input | Current behavior |
| --- | --- |
| `A:`, `B:`, `C:`, `D:` | Select IEC devices 8, 9, 10, and 11. The shell starts at `DESK-OS A:>`. |
| `DIR [drive:][pattern] [/B] [/W] [/P]` | Lists another drive without selecting it. `/B` shows names, `/W` uses columns, and `/P` pauses between pages. The detailed IEC and M: listings share columns for blocks, right-aligned KiB in parentheses, file type, and name. IEC uses 254 payload bytes per block. M: shows allocated 512-byte blocks and the actual file size in KiB. |
| `RUN name` or `name` | Resolves a bare name as `.bat`, then `.cmd`, then `.prg` on the selected drive. A PRG with the DESK-OS BASIC header runs through BASRUN. The argument tail is preserved. |
| `[drive:]name[.cmd\|.prg]` | Built-in commands take priority. A drive prefix selects the executable's drive while keeping the active drive. |
| `HELP` or the HELP key | Loads `help.cmd` from device 8. Its pages cover commands, files, programs and batches, EDIT, BASIC and BASRUN, COMPOSE and PLAY, and M: sessions. |
| F3 | Recalls the last line submitted at the shell prompt for editing before pressing Enter. The line is retained when returning from an application. |
| `VER` | Shows the system version. |
| `CLS` | Clears the screen and returns to the prompt at the top left. |
| `EXIT` | Lists suspended sessions and asks for confirmation when needed, then indicates that the machine can be switched off. |
| `M:` | Selects the mounted expanded-memory volume. |
| `FORMAT M: [/F]` | Initializes the volume after confirmation. `/F` allows reformatting a mounted volume, clearing its files and sessions. |
| `COPY source [destination]` | Copies PRG, SEQ, and USR files. Omitted drives default to the active drive. A drive-only destination keeps the source name. Existing destination files are preserved. |
| `CHKDSK drive:` | Bank 1 disk maintenance. Accepts `A:` through `D:`, mounted `M:`, and `.` or `.:` for the active drive. Returns an error if it cannot complete the check or finds a remaining read error. |
| `REN source destination` | Renames within the same drive. Example `REN M:*.txt *.bak`. |
| `DEL [drive:]pattern [/P]` | Deletes matches. `ERASE` is an alias. `/P` confirms each file. Bare `*` and `*.*` prompt for overall confirmation. |
| `STATUS` | Shows the last CMDP exit code. |

`.` means the active drive where a drive-only path is accepted. For example, `dir .` lists it and `copy b:tune.mus .` copies the file there under the same name. Use `.:name` for a file or pattern on the active drive.

File patterns accept `*` and `?`. COPY, REN, and DEL collect matching names and close the directory channel before operating on them. Command names are ASCII case-insensitive. Return to the prompt after each operation, including disk and format errors. Preserve PETSCII filenames on output and use `\r\n` for console line endings.

## Memory architecture and kernel services

The **kernel resides in Bank 0** and loads the independent `shell` binary from device 8. The shell reads commands and requests services through ABI 1. It submits a launch request and returns control before the kernel starts a CMDP. The kernel retains the active drive and last exit code.

Each CMDP runs in Bank 1. The shell loads at startup and stays resident in Bank 0. M: capacity is shared by files and sessions.

Development uses ABI 1. Rebuild the kernel, shell, and CMDPs together whenever the interface changes. Applications statically link the TUI modules they need from `src/lib/`. The library's code and data load and swap with the CMDP. Menus read their definitions directly from Bank 1. The library returns the selected index or zero on cancellation. Each group must fit on screen.

The kernel retains console primitives and its own session selector. Alt+Tab works from the shell and from CMDPs that use the keyboard service, including those without a TUI.

### Bank 1 and the TUI API

| Range | Use |
| --- | --- |
| `$0000–$0FFF` | Temporary common RAM during loading and execution. The gateway begins at `$0E00`, and the mailbox begins at `$0F70`. DESK-OS saves and restores the sprite area used by the gateway. |
| `$1000–$BFFF` | 44 KiB CMDP window including stack and working data. |

ABI 1 uses a common mailbox with a 128-byte buffer. The gateway saves cc65 zero page, switches to Bank 0, and runs services on the kernel C stack with IRQs enabled. It restores the CMDP context and MMU map on return. The ABI provides console primitives, keyboard, files, directories, expanded memory, arguments, and shell requests.

The palette in `src/kernel/deskosk-abi.h` uses cyan on black and yellow for menus and dialogs. F7 opens the File, Edit, and Help menus. HELP or **Help → Help** opens the shortcut guide in a yellow popup. All programs use the shared kernel dialog for **Help → About DESK-OS**.

`VER` shows the boot logo alongside the version, host, CPU, VDC and VRAM, M: capacity, and active drive. The palette sits below the system details, and the shell returns to cyan afterward. The version and logo are defined in `src/runtime/deskos-branding.h`.

Close a windowed CMDP with **[X]**. **Ctrl+W** activates the same button. Omit Close and Exit from application menus. Ask for confirmation when changes are unsaved.

Menus display their options in a yellow frame. Dialogs have a yellow frame and a full-width reverse-video title on the first interior row. Leave at least one space between the title text and each side border. Interactive dialogs show their keys in a normal-video footer with a blank row above it.

EDIT uses F1/F3 for open/save, F2/F4 for document start/end, F6/F8 for screen line start/end, and Ctrl+U/Ctrl+D for page up/down. Tab inserts four spaces. F5 sets the selection mark. Text between the mark and the cursor appears in reverse video, and the highlight updates as the cursor moves. Esc clears the selection. Ctrl+C, Ctrl+X, and Ctrl+V use a 512-byte clipboard. EDIT holds up to 28 KiB of text. Menu entries show their keyboard shortcuts. Copy, Cut, and Paste display `Ctrl+C`, `Ctrl+X`, and `Ctrl+V` in both languages. Two PETSCII rules joined to the side borders delimit those options in the Edit menu. Save as is available from the File menu.

### Multichannel disk API

IEC and `M:` share two concurrent channels. Each channel tracks its drive, mode, and position. EDIT uses the ABI mailbox. COPY uses the resident file routines to keep source and destination open at the same time.

`CHKDSK` sends native `VALIDATE` to IEC disks to rebuild the BAM and reserves track 1, sector 0 again if it contains a C128 autoboot sector. DOS may discard files that were left open. The command then reads PRG, SEQ, and USR files with DESK-OS names and compares their lengths with the directory block counts. Other files receive native DOS validation only.

On mounted `M:`, `CHKDSK` checks directory entries and FAT chains. It breaks cycles, trims excess chains, reclaims orphaned blocks, and preserves the reachable prefix of a damaged file. When files share a block, the first entry in directory order keeps it. Invalid or duplicate names receive a free `lost-N.chk` name. The kernel discards its cached chain cursor and allocation hint after maintenance. A volume whose header cannot be mounted is outside this repair path.

| Operation | Inputs | Result |
| --- | --- | --- |
| `KRNL_DISK_READ_OPEN`, `KRNL_DISK_WRITE_OPEN` | Drive in `y` (0 for `M:`, 8–11 for IEC), PRG/SEQ/USR type in `style`, NUL-terminated name in `data`. | `x` returns channel 1 or 2. On failure, `x` is zero and `result` holds the error. |
| `KRNL_DISK_READ` | Handle in `x`, byte count in `count` (up to 128). | Bytes in `data`, number read in `result`, zero at EOF, or `KRNL_DISK_ERROR` on failure. |
| `KRNL_DISK_WRITE` | Handle in `x`, length in `count`, bytes in `data`. | `result` is zero if all bytes were written. |
| `KRNL_DISK_CLOSE` | Handle in `x`. Set `count = 0` to commit a write or a nonzero value to abort. | Releases the channel. An aborted `M:` write stays unpublished. IEC may leave a partial file for the caller to clean up. |

Session switching requires all application handles and KERNAL IEC disk channels to be closed.

### File dialogs

Filenames are case-sensitive. DESK-OS generates lowercase names and keeps the case typed by the operator. Names can contain up to 16 PETSCII characters, using letters, digits, hyphens, underscores, and one optional period with text on each side. Spaces and quotes are rejected. The first space after a program name separates it from its arguments. The loader appends lowercase `.cmd` if needed.

Enter in an empty filename field opens the active drive's picker with the relevant type. Up and Down move through the list, Enter selects, and Esc cancels from the name field, picker, or confirmation dialog. Enter accepts a typed or suggested name. EDIT uses the TUI library picker with the SEQ filter and asks before replacing an existing file whose name differs from the current document.

EDIT reads CR, LF, and CRLF and saves PETSCII SEQ with CR line endings. The 28 KiB document limit applies after newline normalization. EDIT suggests the current name on save and appends `.txt` to extensionless arguments and manually entered names. Explicit extensions and names chosen in the picker are preserved. When replacing a file, EDIT writes and closes `deskos-edit.tmp`, keeps the original as `deskos-edit.bak` during the rename, and removes the backup after success. The destination needs free space for the temporary file. EDIT redraws changed characters and avoids traversing the whole visible document when an edit preserves line wrapping.

## External applications

### Execution and memory

`src/deskos.c` keeps shell state while RUN lends RAM to a CMDP. The loader checks the header, reads the payload at its link address, closes the channel, and calls the entry point. The kernel waits for the CMDP and invokes the shell again on return. Each executable has fixed internal addresses and is linked for its load address.

### SID music and karaoke

`COMPOSE` runs in Bank 1 and `PLAY` also runs in Bank 1. Both link the same playback engine and use the kernel ABI for display, keyboard, and file services. `KRNL_KEY_POLL` reads a pending key without blocking during playback. The engine times rows against the VIC raster and adjusts for PAL or NTSC. Mono uses `$D400`. Stereo requires selecting the second SID address and assigns three tracks to each chip.

COMPOSE writes historical PRG files. `.mus` and `.str` each store three voices with a load address, voice lengths, and SIDPlayer commands. `.wds` holds PETSCII lyrics synchronized by commands in `.mus`. Historical import adapts notes to the tracker grid. COMPOSE has 512 editable rows and a 12.75 KiB source buffer shared by the three files. When a tune exceeds the grid, it imports the first 512 rows and F5 plays the original until the grid is edited. PLAY accepts up to 33 KiB. The decoder implements part of the historical instruction set, and grid import simplifies the sound. Audio equivalence with Enhanced Sidplayer and graphical WDS frames remain pending.

F7 opens the COMPOSE menus. Equivalent actions use EDIT's shortcuts and the status bar shows the filename and messages. PLAY draws voice activity bars with a distinct color for each voice and a karaoke line. PLAY keeps its code, playback state and song buffer in its Bank 1 CMDP window. Its CMDP header sets bit `$04` so the kernel preserves the console output on return. See the [COMPOSE and PLAY manual](compose-play.md).

VICE tests covered grid import, saving the `.mus`/`.str`/`.wds` set, playback of the export, and the meters and lyrics with two SIDs.

### BASIC compiler and runner

A prefix such as `A:` in `A:COMPOSE song` selects the executable's drive and preserves the active drive for its arguments. `RUN` recognizes the complete p-code header and delegates execution to `BASRUN` on the system disk. `RUN name` tries `.cmd` first and can fall back to `.prg`.

`BASIC` builds from the EDIT source with a 9 KiB source buffer. The compiler reads the editor's gap buffer directly and resolves branch labels before publishing the generated program. Sources are SEQ files with extension `.bas`. The output is a PRG file with a load word, versioned p-code header and bytecode. `BASRUN` loads up to 8 KiB and executes the bytecode with its own operand and return stacks. Both commands run separately in Bank 1 and access the resident console, keyboard and disk services through the kernel ABI.

`BASIC` can also run the current buffer from its Run menu after compiling it and publishing the PRG. The editor and `BASRUN` share the p-code machine. Inside the editor, compilation and execution reuse the same bank 1 workspace for branch labels and up to seven arrays. The source buffer stays in place so execution can return to the current edit. The release disks include the original game sources `circuit.bas` and `sky-arc.bas`. See the [BASIC manual](basic.md).

### Batch files and native execution

The shell runs SEQ files with a `.bat` extension. It supports `ECHO`, `@`, `REM`, `GOTO`, `IF [NOT]` with `ERRORLEVEL`, `EXIST`, or string comparison, `CALL`, `SHIFT`, `PAUSE`, and `%0` through `%9`. The kernel preserves batch state while the shell yields control. Lines may contain up to 79 characters, with up to three active batch files. The input channel closes before each command runs. VICE verified alternating Bank 0 and Bank 1 CMDPs, checking their exit codes, and returning from `CALL` in both languages. `FOR`, pipes, and redirection remain to be implemented.

`RUN128` and `RUN64` validate the PRG on IEC drives A: through D: and use the `EXIT` session check. `RUN128` restores the native C128 environment with BASIC 7 and a 1 MHz clock. `RUN64` uses the KERNAL mode switch, initializes the C64 environment, and starts BASIC V2 or hands control to machine code. Both accept an optional `BASIC` argument or a decimal entry address. By default, load addresses `$1C01` and `$0801` are treated as BASIC in their respective modes. VICE verified BASIC, machine code from IEC unit 9, and cancellation with a suspended session for both commands. The user confirmed that `RUN64` works as intended on a real C128. Real hardware testing of `RUN128` remains pending.

Only `RUN128` and `RUN64` use CBM DOS literal filename rules for native PRGs. They accept spaces and other valid PETSCII characters, up to 16 characters. Quotes delimit the filename and the drive prefix stays outside, as in `RUN64 B:"my game!.prg"`. The parser rejects `"`, `*`, `?`, `:`, and `,`, as well as a leading `$` because it requests the directory. A `$` within the filename is allowed. `RUN`, direct CMDP invocation, the editor, and all other commands follow the general DESK-OS filename rules. End-to-end launching with these filenames remains unverified for both commands.

Selecting a shell from a boot configuration file remains a possible extension. `src/apps/hello.c` demonstrates the ABI argument and exit-code flow.

The shell startup in `src/runtime/deskos-app-crt0.s` selects the Bank 0 cc65 memory map, saves cc65 zero page, initializes BSS and the C stack, and calls `main`. On exit it restores zero page, the CPU stack pointer, `INIT_STATUS`, and the MMU map, writes `STATUS`, and returns with RTS. The kernel keeps the exit code for the shell. The contract is cooperative native execution.

### Bank 0 memory map

BOOT runs `ramprobe` at the shell address. The probe checks REU and GeoRAM and restores the expansion bytes it uses. BOOT loads the matching driver into `$1300–$13FF`. MEM shows the 256-byte reservation even without an expansion. The shell then takes over the probe's memory. GeoRAM transfers use the window at `$DE00` with selectors at `$DFFE` and `$DFFF`.

| Range | Use |
| --- | --- |
| `$0002–$001B` | cc65 zero page. |
| `$0400–$05F6` | Common-area backup in VIC-II memory. |
| `$1300–$13FF` | Window for the optional M: driver. |
| `$1400` through the end of BSS | Resident kernel. |
| After BSS | 17 KiB shell, 80-byte command history, and kernel C stack, in that order. |
| After the stack through `$BFFF` | One contiguous unassigned RAM range, including the space released by BOOT. |

The build reads kernel linker labels to place the probe and shell and generate the MEM map. For each CMDP, `__APP_STACK_TOP__` determines the RAM reservation within Bank 1's `$1000–$BFFF` window.

MEM separates the banks with a rule and reports Bank 0 common RAM separately from the Bank 1 total. When the screen fills, Enter continues and Esc returns to the shell. VICE verified that the free range ends at `$BFFF` in both editions. Color RAM is reported separately.

### M: volume format

At startup, DESK-OS reports VDC VRAM and expanded-memory capacity. `M:` uses format v3, with a directory, allocation table, and chained 512-byte blocks. Files and snapshots share that space. A file can hold up to 65,535 bytes. DIR reports file sizes and allocated/free totals. A 128 KiB REU provides 126.5 KiB usable, and a 16 MiB REU provides 16,312 KiB. Use `FORMAT M:` to initialize a volume with the previous format.

### CMDP v1 header

The 16-byte header is followed by the raw executable. Two-byte fields are little-endian. Compare the magic as fixed bytes because C128 cc65 character literals may use PETSCII. Package filenames in lowercase and preserve the case supplied to RUN.

| Hex offset | Field | Current behavior |
| --- | --- | --- |
| `00–03` | Magic | Bytes `43 4D 44 50` (`CMDP`). |
| `04` | Format version | `01`. |
| `05` | Bank and console | `02` application, `06` application retaining output, `0A` shell utility. All run in Bank 1. |
| `06–07` | Load address | `$1000` in Bank 1. |
| `08–09` | Entry offset | Added to the load address. The packer writes zero. The loader requires it to be within the payload. |
| `0A–0B` | On-disk payload size | Number of bytes to load. |
| `0C` | Required ABI | `01` in both banks. |
| `0D–0E` | Total RAM size | Contiguous bytes from the load address for code, data, BSS, stack, and workspace. Must cover the payload and fit the 44 KiB Bank 1 window. |
| `0F` | CMDP language | `0` neutral, `1` English. The loader accepts the active language and neutral CMDPs. |

The default C stack uses `$0400` bytes within the declared window. Swap records and restores the declared Bank 1 range. Rebuild executables with older headers. Snapshots from the previous swap format are incompatible.

## Repository reference material

- `examples/` contains standalone C programs and VDC PRGs. `lorem128` and `vdc_real_40_columns` experiment with 40-column VDC output. `spotlight128` scrolls a 40-column view. `vdc_blink`, `vdc_blink2`, and `vdc_random_art` use attributes and VRAM. `mandala128` generates text patterns. Batch files build individual examples.
- [`examples/example.c`](../examples/example.c) demonstrates the 80-column console. Build it with `cl65 -t c128 -O -o example-vdc.prg examples/example.c`.
- The directory also holds PRGs, disk images, and archives, including [`KeystoneKapers.prg`](../examples/KeystoneKapers.prg). `examples/c128 bootsect.7z` contains a 256-byte boot-sector sample. DESK-OS generates its own boot sector.
- `examples/crazy-lander/`, `examples/lander-c128/`, and `examples/quad/` build independently. `examples/common/` contains shared VDC text routines. DESK-OS itself builds from `src/`.
- [LICENSE](../LICENSE) contains the GNU GPL v3 license. Git ignores `build/` and `.o` files. The scripts require local `main` and synchronize exclusively with `origin/main`. `download-changes.cmd` fetches and rebases. `upload-changes.cmd "Message"` stages all changes, commits if needed and pushes without force.

## Development history

1. Commits `3c6e15a` and `aa08ad1` established D64 boot, 80-column VDC output, and external CMDPs. `92c5b9b` consolidated the sources.
2. The original design kept the kernel and shell in Bank 0 and ran one CMDP at a time. Both banks shared the kernel API.
3. VICE exposed a CMDP window overlapping the shell's C stack and an initial stack reservation under ROM. The stacks moved to separate ranges in visible RAM.
4. MEM began reporting inclusive addresses, segment sizes, assigned space, and free RAM using the BOOT linker map.
5. DIR began showing the disk name, ID, and DOS type. VICE showed `"desk-os" co 2a` and the file list.
6. The early Bank 0 CMDP window grew to 24 KiB (`$5000–$AFFF`), with stacks at `$B000–$B7FF` and `$B800–$BFFF`. HELLO and MEM returned to the prompt in VICE. That build had 36.44 KiB assigned and 4.70 KiB available for growth (`$3D32–$4FFF`).
7. EDIT became the first Bank 1 CMDP using the MMU gateway and resident TUI. In VICE, it opened a 33,792-byte SEQ, appended a character, and saved a verified 33,793-byte copy. Exit returned to the shell.
8. EDIT adopted the BASIC 7.0 VDC colors, single-line borders, dropdown menus, and the filename in the status bar. Replacement saves gained temporary and backup files, and editing drew fewer characters per update.
9. EDIT expanded to 80 columns and 21 visible rows. Long lines wrap on screen without adding line breaks to the file.
10. F7 opened the menu. File → New and window close began asking for confirmation when a document had unsaved changes.
11. The shell gained direct invocation by filename, with or without `.cmd`. Built-in commands retained priority.
12. The kernel gained a reusable picker. EDIT opens the SEQ picker with Enter in an empty filename field.
13. VICE verified 1571 D71 autoboot, the 2 MHz VDC prompt, HELLO, MEM, EDIT, and the EXIT message. MEM began reporting both banks. DIR gained KiB per file and used/free totals. Launch and completion notices were removed.
14. The shell moved to a separate ABI 1 binary. CMDP memory windows were unified and v1 gained a RAM-size field. VICE verified swap and recovery of unsaved text using the declared range.
15. M: switched to 512-byte blocks. VICE verified ten files and a session on a 128 KiB REU, usable space on a 16 MiB REU, and block reclamation with DEL.
16. COPY, REN, DEL, and DIR gained patterns and options. VICE verified editing and navigation shortcuts, clipboard operations, Help and About dialogs, and all three HELP pages.

17. The Spanish edition was retired. Only the guidelines are translated.

18. The Bank 1 window grew to 44 KiB and the Bank 0 window to 17.25 KiB, with a page-aligned start at `$7300`. VICE verified opening and resuming a 31 KiB document, the new Bank 0 map in MEM, and reverse-video selection in EDIT.

18. `BOOT`, `KERNEL`, and `SHELL` became separate files. VICE verified the logo, progress animation through shell loading, and probing of IEC devices 8–11. Startup shows 16 or 64 KB of VRAM and reports REU capacity in KB below 1 MB or in MB from 1 MB upward. VICE also verified matching `DIR` column alignment for IEC and M:.

## DESK-OS languages

- DESK-OS ships in English only. Only the developer guidelines are maintained in both English and Spanish.
- Write the interface, help, README and manuals in English. The text catalogs are `src/locale/en.h` and `src/locale/help-en.h`.
- Run `build.cmd` to create `build/desk-os.d71` and `build/music.d71`.
- The loader accepts English and language-neutral CMDP programs.

## Documentation workflow and continuing on another machine

Keep both versions of the guidelines in sync. Record decisions, verified results and the next step.

On another machine, clone the repository or update `main` with `git pull --ff-only origin main`. Open the project and read `doc/lineamientos-desk-os-es.md` or its English translation to pick up the work. Build outputs live in `build/` and are regenerated locally.

```powershell
.\build.ps1
.\run-vice.ps1
```

Adjust the tool paths to match the installation. Check the build with `DIR`, `HELP`, `MEM`, and `BASIC circuit.bas`. Compile the example, exit BASIC, and run `circuit` from the prompt or from a SEQ batch file. Try `PLAY B:canon-in-d D420` with the music disk mounted on B:. Type filenames as listed by the drive. PRG execution also matches shifted and unshifted PETSCII letters.

## Release status, December 7, 2026

- BASIC and BASRUN run in Bank 1. BASIC shares EDIT's source editor and writes versioned p-code in PRG files. In the **Run** menu, Compile and Run use the same publication flow. BASIC replaces an existing PRG after writing the new version and positions the cursor on a compilation error after the dialog closes. The system disks carry the original examples `circuit.bas` and `sky-arc.bas`.
- The shell resolves bare names as `.bat`, `.cmd`, and `.prg`. An executable prefix such as `A:COMPOSE` preserves the active drive, and BASIC PRGs are delegated to BASRUN. RUN128 and RUN64 still launch native programs. DEL reports each matching filename and result. The mounted M: label is **Expanded Memory**.
- HELP has seven topic pages. PLAY moved to Bank 1 with a 33 KiB song buffer and preserves the display on return. VICE verified mono and stereo displays, BASIC compilation and launching, batch continuation, drive prefixes, wildcard deletion, and HELP navigation.
- Outstanding work includes real C128 testing of RUN128, end-to-end verification of quoted native filenames, comparison of SID timing and modulation with historical players, and cross-bank resource lending.

## Prototype versioning

DESK-OS components are maintained as a matched set for each version. DESK-OS does not support backward compatibility between component versions. The ABI, CMDP headers, drivers, and internal formats, including swap sessions, may change without compatibility layers or migration paths.

To run, adapt, or reference a component from an earlier version, use the corresponding release and its source code. [DESK-OS releases on GitHub](https://github.com/odflor/deskos/releases)

**DESK-OS 0.5** is a prototype. The prototype version applies to the following components as a set.

- The DESK-OS kernel.
- The ABI between the kernel and applications.
- The M: disk format.
- CMDP executable headers.
- Headers of compiled DESK-OS BASIC programs.

ABI and format version numbers follow their own contracts.

## DESK-OS 0.5 and remaining work

- Version 0.5 includes CHKDSK for IEC and M:, optional REU and GeoRAM drivers, and the three VICE launchers. DESK-OS boots without loading an expansion driver when no supported hardware responds.
- VICE verified the driver selected by each launcher, M: formatting, a file round trip checked by hash, and CHKDSK on both emulated expansions. The physical NeoRAM Remix test remains open.
- GeoRAM launchers default to 4 MiB and REU launchers default to 16 MiB. Both mount the music disk in B: and enable the second SID at `$D420`.
- VICE verified F7 and Alt+Tab recovery of an unsaved document with the statically linked TUI.
- CLR/HOME goes to the start in EDIT, BASIC and COMPOSE. Ctrl+U and Ctrl+D appear in all three menus. COMPOSE pages across patterns. In EDIT and BASIC, Mark F5 heads the Copy, Cut and Paste group.
- In BASIC, Ctrl+R compiles, saves and immediately runs the generated PRG. Ctrl+B still confirms a successful build. `PRINT` returns to column 0 on the next row. A final semicolon leaves the cursor in place for the next print.
- The [illustrated manual](DESK-OS_0.5_User_Manual.pdf) includes an editable HTML source and VICE screenshots.

### Suggested development order

1. Fix keyboard mappings that cause issues on a real C128.
2. Evaluate which other functions can be linked as CMDP libraries.
3. Test batch files with more Bank 1 applications before optimizing them.
4. Review swap performance with a REU later.
5. Verify NeoRAM Remix detection and M: operation on a physical C128. VICE verified both languages with no expansion, GeoRAM at 512 KiB and 2 MiB, and REU at 128 KiB and 16 MiB.
6. Test RUN128 on a real C128 and verify RUN128 and RUN64 with quoted filenames containing spaces and other accepted characters.
7. Compare PLAY events and SID writes with a historical player. Use the sample tunes to identify timing and instrument differences. Preserve the original for preview and document the limits of grid export.
