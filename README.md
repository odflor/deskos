# DESK-OS 0.5 (Prototype)

[Developer guidelines](doc/lineamientos-desk-os.md)

[Illustrated user manual (PDF)](doc/DESK-OS_0.5_User_Manual.pdf) · [HTML source](doc/DESK-OS_0.5_User_Manual.html)

VICE screenshots: [Applications](DESK-OS-Applications.png) · [Overlapping windows](DESK-OS-cascada.png) · [Shell and VER output](DESK-OS-Shell-VER.png) · [About DESK-OS](DESK-OS-About.png)

## 1. Overview

Desktop Operating System is a DOS-style working environment for the Commodore 128 in native mode. It boots from a D71 disk image on a 1571 at IEC device 8, uses the 80-column VDC display, and runs the CPU at 2 MHz. It starts on a text desktop. Use VER in the shell to check VDC and expansion memory.

Desktop Operating System includes a command shell with batch files, a SEQ text editor, a BASIC editor and p-code compiler, the COMPOSE SID tracker, and the PLAY music player. BASIC, BASRUN, COMPOSE and PLAY run in Bank 1. `RUN128` and `RUN64` launch native programs outside DESK-OS. Boot requires a REU or GeoRAM-compatible expansion of at least 512 KiB. `M:` provides Expanded Memory storage and lets you suspend and resume Bank 1 applications.

## 2. User guide

In VICE, mount `build/desk-os.d71` on the 1571 at device 8 and use the 80-column display. The project launcher sets both up for you. Startup requires a mounted `M:` volume. If the volume header or capacity is incompatible, **Y** formats it, erasing all files and saved sessions. **N** or **Esc** stops startup without formatting. A read error stops startup without offering to format. A compatible volume mounts automatically.

Press **F7** or **Return** to open Desktop, then **Return** on Command shell. At the prompt, type `HELP` or press the physical **HELP** key. The guide has seven pages covering the console, files, programs and batches, EDIT, BASIC and BASRUN, COMPOSE and PLAY, and Expanded Memory. Enter advances and Esc returns to the shell. Keep the boot image mounted at device 8 so the kernel can load the shell and system commands.

| Command | What it does |
| --- | --- |
| `A:`, `B:`, `C:`, `D:` | Select IEC devices 8, 9, 10, and 11, respectively. |
| `DIR [drive:][pattern] [/B] [/W] [/P]` | Lists files on the specified drive without changing the active drive. `/B` shows names only, `/W` uses columns, and `/P` pauses between pages. |
| `RUN [drive:]name [arguments]` | Runs a program on the selected drive. A bare name searches `.bat`, then `.cmd`, then `.prg`. The same search applies when you omit `RUN`. |
| `COPY source [destination]` | Copies PRG, SEQ, or USR files. Omitted drive letters default to the active drive. A drive-only destination keeps the original filename. For example, `COPY *.txt M:` copies matching files into `M:`. Existing destination files are preserved. |
| `CHKDSK drive:` | Checks and repairs an IEC disk or the mounted Expanded Memory volume. For example, use `CHKDSK B:`, `CHKDSK M:`, or `CHKDSK .` for the active drive. |
| `REN source destination` | Renames files on the same drive. For example, `REN M:*.txt *.bak`. |
| `DEL [drive:]pattern [/P]` | Deletes matching files and displays each filename with its result. `ERASE` is an alias. `/P` asks before deleting each file. `DEL *` and `DEL *.*` ask for confirmation before deleting all matches. |
| `FORMAT M: [/F]`, `M:` | Format the expanded-memory drive or select the mounted Expanded Memory volume, respectively. `/F` allows reformatting a mounted volume. Formatting asks for confirmation and erases files and suspended sessions. |
| `STATUS`, `MEM`, `VER` | Show the last CMDP exit code, the memory map, and the system version, respectively. |
| `CLS` | Clears the screen and returns to the prompt. |
| **F3** | Recalls the last shell command for editing. |
| **F7**, then **Right** on the desktop | Open Applications for windowed `.cmd` programs and compiled BASIC `.prg` files on the active drive. Use A–D or M to change drives, Up/Down to select across pages, Left/Right to switch menus, Return to launch or Esc to cancel. |
| `EXIT` or **Esc** at the prompt | Close this shell and return to the desktop or its caller. |
| **Desktop → Power off** | Halt DESK-OS. If suspended sessions exist, review them and press Y to proceed or N/Esc to cancel. Switch off manually when the safe shutdown message appears. |

DESK-OS filenames can contain up to 16 PETSCII characters. Use letters, digits, hyphens, underscores, and an optional period before the extension. Match the spelling shown by `DIR`. PRG execution also matches shifted and unshifted PETSCII letters. File commands accept `*` and `?` wildcards.

### Applications and external commands

**SHELL, CONTROL, EDIT, BASIC, COMPOSE, PLAY and BASRUN** are applications. Launching one from the shell opens its own window. Closing it returns to the calling shell.

**HELLO, MEM, COPY, CHKDSK, HELP, RUN128 and RUN64** are external shell commands. They share the shell window and write to its console. They have no separate menu, status bar or Windows entry. RUN128 and RUN64 leave DESK-OS when the native launch succeeds.

Applications reads the CMDP header, so renaming a utility does not make it a desktop application. Package utilities with `tools/make-cmd-program.ps1 -Utility` and link `src/apps/utility.c`. The shell and utilities reserve `$B000–$BFFF` in Bank 1 for the shared console during command execution. Each can use up to 40 KiB below that area. Other applications can use all 44 KiB.

### Running batches, BASIC and native programs

Store a batch file as SEQ with a `.bat` extension and run it by name or with `RUN task.bat argument`. It supports built-in commands, CMDPs, and BASIC p-code programs by name, plus `ECHO`, `@`, `REM`, `GOTO`, `IF`, `CALL`, `SHIFT`, `PAUSE`, and arguments `%0` through `%9`. Lines may contain up to 79 characters, and up to three batch files can be active.

- `RUN128 A:program.prg` exits DESK-OS and starts a native PRG in C128 mode with BASIC 7.
- `RUN64 B:program.prg` exits DESK-OS, switches to C64 mode, and starts the PRG with BASIC V2 available. Use the 40-column video output for this mode.
- `COMPOSE [song]` opens the Bank 1 tracker with a 512-row grid. `PLAY [drive:]song[.mus] [sid]` plays historical SIDPlayer files from Bank 1 with synchronized subtitles and one meter per voice. See the [COMPOSE and PLAY manual](doc/compose-play.md) for stereo SID setup and editing controls.
- `BASIC [source.bas]` opens the Bank 1 editor and compiler. **Run → Compile** (**Ctrl+B**) writes a p-code `.prg`. **Run → Run** (**Ctrl+R**) writes it first and then executes it. From the shell, use `BASRUN program.prg`, `RUN program.prg` or the bare name. See the [BASIC manual and sample games](doc/basic.md).
- `RUN` recognizes DESK-OS BASIC p-code and launches it through BASRUN while staying in DESK-OS. From `B:`, `A:COMPOSE song` launches COMPOSE from `A:` and leaves `B:` as the active drive. Prefixes also work with explicit commands such as `RUN B:program.prg`.
- `RUN128` and `RUN64` accept `BASIC` to force BASIC or a decimal machine-code entry address. Put native filenames with spaces in quotes, as in `RUN64 B:"my game.prg"`. If sessions are suspended, press Esc to cancel the exit.

### Editing documents

`EDIT` opens a blank document. `EDIT notes` opens `notes.txt` on the active drive. The editor adds `.txt` when you omit the extension and keeps any extension you provide. If the file does not exist, the editor starts a blank document and suggests that name when you save. It supports SEQ documents of up to 31 KiB on IEC drives or `M:`.

- **F1** opens the file dialog. Choose a drive with **F2**, then press **F1** or Enter on an empty name for its SEQ list. The save dialog also offers **F2** to change the drive.
- **F3** saves. **F7** opens the File, Edit, and Help menus. **HELP** or **Help → Help** opens a yellow help window. **Help → About DESK-OS** opens the same version and credit dialog across the desktop and all CMDPs (“Made by Crazy Retro Boy”).
- **F2/F4** move to the start/end of the document. **F6/F8** move to the start/end of the current screen line. **Ctrl+U/Ctrl+D** move up/down a page and are also available in **F7 → Edit**. **Tab** inserts four spaces.
- **F5** marks the beginning of a selection. Move the cursor, then use **Ctrl+C**, **Ctrl+X**, or **Ctrl+V** to copy, cut, or paste. The clipboard holds 512 bytes. **Esc** cancels the selection.

### Using M: and switching sessions

`M:` allocates 512-byte blocks for files and sessions. A 16 MiB REU provides 16,312 KiB. Each file can hold up to 65,535 bytes. `DIR` shows each file's size along with allocated and free space. Run `FORMAT M:` to initialize a volume that uses the previous format.

The VICE launcher enables a 1351 mouse on port 1 and a numeric-keypad joystick on port 2. Open **Desktop → Control Panel**, choose **control.cmd** in Applications, or type `control` in the shell. The Desktop shortcut restores a minimized panel or starts it from A:. Select a device with the arrow keys and Enter, a left click or Fire. The setting takes effect immediately. **Save as default** writes `control.cfg` to A: for the next boot. Without a saved setting, both devices are enabled. Move the pointer and use the left button or Fire to select a menu or window control. **[X]** (keyboard **Ctrl+W**) closes, **[-]** minimizes, **[+]** maximizes and **[=]** restores. Hold the button on the title bar to move a restored window or on the lower-right **/** grip to resize it. During a move or resize, a dotted outline shows the proposed position or size while the original window stays visible. Release the mouse button or Fire to apply, or press Esc to cancel. Text entry and confirmation dialogs still use the keyboard.

EDIT and BASIC start centered at 70 × 18 cells including borders. COMPOSE starts maximized at 80 × 23. Choose **Windows** with **F7** and the arrow keys, or press **Ctrl+Y**. Use **Ctrl+F** to maximize or restore, **Ctrl+L** to move, **Ctrl+E** to resize and **Ctrl+N** to minimize. These shortcuts work directly in resizable windows and in their Windows menu. A divider separates window actions from suspended sessions. Press a bracketed key while its menu is open to choose that item. Use the arrows to adjust the outline, Return to apply and Esc to cancel. Select a minimized instance from **Windows** on the desktop to resume it. EDIT and BASIC reflow text. COMPOSE scrolls its grid to follow the selected note.

SHELL uses a maximized 78 × 21 viewport. The shell keeps its text, attributes, command history and batch stack in its own address space. Launching a child parks this state in M:. After a normal return the kernel restores the caller. For legacy console output, press a key at the return prompt. The other applications still use their legacy display paths.

**F7** opens the hamburger menu inside the shell. **Return to desktop** suspends it. Choose **Command shell** to reuse a suspended shell or **Windows** to select a specific instance. **Alt+Tab** (or **Ctrl+Y** in VICE) opens the session selector. Close all files before switching. Transfer progress appears on the status line. Recovery after a restart is manual and requires a matching build and persistent expansion contents.

## 3. Architecture for developers

The kernel starts at `$1400` in **Bank 0**. The Bank 1 `shell.cmd` program parses commands and requests services through ABI 1. The kernel keeps the active drive and the last exit code. `src/apps/` contains the shell and applications. `src/kernel/` contains the service dispatcher, console, file services, and session manager.

- **Application loading.** Bank 0 holds the resident desktop and kernel. Bank 1 provides 44 KiB at `$1000–$BFFF`. Each CMDP divides its window among code, data, and stack and declares its total RAM requirement and on-disk payload size in its v1 header.
- **ABI 1.** CMDPs call services through a gateway at `$0E00` and a mailbox at `$0F70` with a 128-byte buffer. The gateway saves the Bank 1 context, switches the MMU map to service the call, and restores the application's map. See the [C interface](src/kernel/deskosk-abi.h).
- **Menus.** The desktop bar shows **Desktop**, **Applications**, **Windows** and **Help**. Help is always the last menu. Press **F7** to open the menu bar. Left and Right cycle through its titles even when Windows is empty. A yellow highlight marks the active title. In applications, **[=]** replaces Desktop. Only the active desktop shows Applications. Use **Alt+Tab** or **Ctrl+Y** for Windows. In EDIT, BASIC and COMPOSE, **Ctrl+G** opens the hamburger menu and **F7** opens the application menus. Applications caches up to 512 names, 16 per page. It scans only at desktop startup and when the active drive changes. After swapping disks in the same drive, select another drive and switch back. The loader validates CMDP headers and reports progress and errors on the status line while preserving the previous screen. Application-defined desktop menus are pending.
- **Disk I/O.** The kernel provides two concurrent channels shared by IEC and expanded memory. An open operation returns a handle for reads, writes, and close. `EDIT` uses the mailbox, and `COPY` uses the same file services inside the kernel. `CHKDSK` runs in Bank 1 and writes filesystem repairs. On IEC drives, DOS validation can discard improperly closed files. On `M:`, a damaged chain may require shortening the file to the blocks that can be recovered.
- **Sessions.** The kernel saves the Bank 1 range declared by the CMDP and its execution context in a `.swp` file. It verifies the snapshot before restoring it and frees its blocks after resuming.

Development uses a single ABI. When the contract changes, rebuild the kernel, shell, and CMDPs together and update any application copies stored on `M:`. The [developer guidelines](doc/lineamientos-desk-os.md) describe the memory map, mailbox fields, and CMDP format. The [examples directory](examples/) contains source code, programs, disk images, and archives.

## 4. Building and running

The build scripts run in PowerShell on Windows. The `build.cmd` and `run-vice.cmd` launchers can also be called directly from PowerShell.

1. Install **cc65** with the Commodore 128 libraries. Its `bin` directory must contain `cl65.exe`. [cc65 project](https://cc65.github.io/)
2. Install **VICE for Windows**. Its `bin` directory must contain `c1541.exe` for packaging the D71 and `x128.exe` for emulating the C128. The example below uses VICE 3.9. [Official VICE downloads](https://vice-emu.sourceforge.io/#download)
3. Open PowerShell in the repository root and set the two paths to match your installation. The scripts accept the `bin` directories directly.

```powershell
$cc65Bin = 'D:\Program Files (x86)\cc65\bin'
$viceBin = 'D:\Program Files (x86)\GTK3VICE-3.9-win64\bin'

.\build.ps1 -Cc65Bin $cc65Bin -ViceBin $viceBin
.\run-vice-reu.ps1 -ViceBin $viceBin
```

The VICE launchers mount the music disk on device 9 and enable a second SID at $D420.

| Expansion | Launcher |
| --- | --- |
| No expansion (test the boot warning) | `run-vice` |
| REU, 16 MiB by default | `run-vice-reu` |
| GeoRAM, 4 MiB by default | `run-vice-georam` |

Use `-ReuSize` or `-GeoRamSize` to select capacity in KiB. The GeoRAM launcher accepts 512, 1024, 2048 and 4096 KiB. Use 512, 1024 or 2048 KiB to match a physical NeoRAM Remix. At boot, a temporary probe tests REU DMA first, then GeoRAM. If neither device supplies at least 512 KiB, boot stops at the memory requirement notice. Use `run-vice-reu -ReuSize 256` to test an undersized REU.

The six launchers were tested in VICE. With either expansion active, `FORMAT M:`, a file copy to and from `M:`, and `CHKDSK M:` were verified. The NeoRAM Remix cartridge still needs a physical C128 test.

The build creates `build/desk-os.d71` with the boot sector, `boot`, `kernel`, and `shell`. It packages all applications, including `control.cmd`, and external shell commands for Bank 1. The disk contains `circuit.bas` and `sky-arc.bas` as SEQ files. Musical examples go on `build/music.d71` at B:.

The build recreates its target images. Keep working files on a separate disk or use `-ImageName test.d71` to build a separate system image. Intermediate files and the linker map go in `build/`. The launchers use 1571 drives, 80 columns and 16 KiB of VDC RAM.

## 5. Project philosophy

Desktop Operating System makes the Commodore 128 a comfortable machine for working with files, writing text, and trying your own applications. The shell keeps common tasks within reach, and the kernel implements shared operations such as opening a file or displaying a menu.

The available RAM, IEC drives, and the VDC shape the design. Expanded memory holds suspended applications and their unsaved work. If you want to understand a routine or try a different approach, start with the examples and follow their code to the services they use.

This project was developed with assistance from Codex.
