# DESK-OS 0.5 (Prototype)

[Developer guidelines](doc/lineamientos-desk-os.md)

[Illustrated user manual (PDF)](doc/DESK-OS_0.5_User_Manual.pdf) · [HTML source](doc/DESK-OS_0.5_User_Manual.html)

## 1. Overview

Desktop Operating System is a DOS-style working environment for the Commodore 128 in native mode. It boots from a D71 disk image on a 1571 at IEC device 8, uses the 80-column VDC display, and runs the CPU at 2 MHz. At startup, it reports installed video memory and the detected REU or GeoRAM-compatible expansion.

Desktop Operating System includes a command shell with batch files, a SEQ text editor, a BASIC editor and p-code compiler, the COMPOSE SID tracker, and the PLAY music player. BASIC, BASRUN, COMPOSE and PLAY run in Bank 1. `RUN128` and `RUN64` launch native programs outside DESK-OS. Boot requires a REU or GeoRAM-compatible expansion of at least 512 KiB. `M:` provides Expanded Memory storage and lets you suspend and resume Bank 1 applications.

## 2. User guide

In VICE, mount `build/desk-os.d71` on the 1571 at device 8 and use the 80-column display. The project launcher sets both up for you. At the prompt, type `HELP` or press the physical **HELP** key. The guide has seven pages covering the console, files, programs and batches, EDIT, BASIC and BASRUN, COMPOSE and PLAY, and Expanded Memory. Enter advances and Esc returns to the shell. Keep the boot image mounted at device 8 so the kernel can load the shell and system commands.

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
| `EXIT` | Tells you when you can switch the machine off. If sessions are suspended, it lists them and asks for confirmation. |

DESK-OS filenames can contain up to 16 PETSCII characters. Use letters, digits, hyphens, underscores, and an optional period before the extension. Match the spelling shown by `DIR`. PRG execution also matches shifted and unshifted PETSCII letters. File commands accept `*` and `?` wildcards.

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
- **F3** saves. **F7** opens the File, Edit, and Help menus. **HELP** or **Help → Help** opens a yellow help window. **Help → About** shows the program name and the credit “Made by Crazy Retro Boy”.
- **F2/F4** move to the start/end of the document. **F6/F8** move to the start/end of the current screen line. **Ctrl+U/Ctrl+D** move up/down a page and are also available in **F7 → Edit**. **Tab** inserts four spaces.
- **F5** marks the beginning of a selection. Move the cursor, then use **Ctrl+C**, **Ctrl+X**, or **Ctrl+V** to copy, cut, or paste. The clipboard holds 512 bytes. **Esc** cancels the selection.

### Using M: and switching sessions

`M:` allocates 512-byte blocks for files and sessions. A 16 MiB REU provides 16,312 KiB. Each file can hold up to 65,535 bytes. `DIR` shows each file's size along with allocated and free space. Run `FORMAT M:` to initialize a volume that uses the previous format.

When the last 16 KiB of a mounted `M:` are free, DESK-OS uses them to cache the shell. Returning from a Bank 0 program then reloads the shell from expanded memory. The cache reduces the capacity reported by `DIR` while active. DESK-OS can still reload from drive A: when the cache is unavailable.

With `M:` mounted, press **Alt+Tab** from EDIT, COMPOSE, or the shell to open **Switch session**. Use **Ctrl+Y** in VICE if the host captures Alt+Tab. From either application, choose **Shell** or another suspended session. Session slots use the executable name and an index, such as `compose0`. From the shell, you can resume a session or select **Discard** and confirm its removal. The session dialogs show the available keys in their footers. Saving and restoring a session shows a 46-character multicolor bar with a percentage. **Esc** returns to the active screen. Close open disk channels before switching sessions. If expanded memory retains its contents across a restart, Desktop Operating System announces sessions compatible with the running build.

## 3. Architecture for developers

The kernel starts at `$1400` in **Bank 0**. The separate `shell` binary parses commands and requests services through ABI 1. The kernel keeps the active drive and the last exit code. `src/apps/` contains the shell and applications. `src/kernel/` contains the service dispatcher, console, file services, and session manager.

- **Application loading.** Bank 0 provides a 17 KiB window at `$7400–$B7FF` for either a CMDP or the shell. The kernel reloads the shell from device 8 after running a Bank 0 CMDP. Bank 1 provides 44 KiB at `$1000–$BFFF`. Each CMDP divides its window among code, data, and stack and declares its total RAM requirement and on-disk payload size in its v1 header.
- **ABI 1.** CMDPs call services through a gateway at `$0E00` and a mailbox at `$0F70` with a 128-byte buffer. The gateway saves the Bank 1 context, switches the MMU map to service the call, and restores the application's map. See the [C interface](src/kernel/deskosk-abi.h).
- **Menus.** EDIT displays shortcuts. Applications can send definitions of up to 1024 bytes in chunks of up to 128 bytes.
- **Disk I/O.** The kernel provides two concurrent channels shared by IEC and expanded memory. An open operation returns a handle for reads, writes, and close. `EDIT` uses the mailbox, and `COPY` uses the same file services inside the kernel. `CHKDSK` runs in Bank 0 and writes filesystem repairs. On IEC drives, DOS validation can discard improperly closed files. On `M:`, a damaged chain may require shortening the file to the blocks that can be recovered.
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
.\run-vice.ps1 -ViceBin $viceBin
```

The VICE launchers mount the music disk on device 9 and enable a second SID at $D420.

| Expansion | Launcher |
| --- | --- |
| REU, 16 MiB by default | `run-vice` |
| No expansion (test the boot warning) | `run-vice -Expansion none` |
| REU, 16 MiB by default | `run-vice-reu` |
| GeoRAM, 4 MiB by default | `run-vice-georam` |

Use `-ReuSize` or `-GeoRamSize` to select capacity in KiB. The GeoRAM launcher accepts 512, 1024, 2048 and 4096 KiB. Use 512, 1024 or 2048 KiB to match a physical NeoRAM Remix. At boot, a temporary probe tests REU DMA first, then GeoRAM. If neither device supplies at least 512 KiB, boot stops at the memory requirement notice. Use `run-vice -ReuSize 256` to test an undersized REU.

The six launchers were tested in VICE. With either expansion active, `FORMAT M:`, a file copy to and from `M:`, and `CHKDSK M:` were verified. The NeoRAM Remix cartridge still needs a physical C128 test.

The build creates `build/desk-os.d71` with the boot sector, `boot`, `kernel`, and `shell`. It packages EDIT, BASIC, BASRUN, COMPOSE and PLAY in Bank 1, and the shell utilities and native launchers in Bank 0. The disk contains `circuit.bas` and `sky-arc.bas` as SEQ files. Musical examples go on `build/music.d71` at B:.

The build recreates its target images. Keep working files on a separate disk or use `-ImageName test.d71` to build a separate system image. Intermediate files and the linker map go in `build/`. The launchers use 1571 drives, 80 columns and 16 KiB of VDC RAM.

## 5. Project philosophy

Desktop Operating System makes the Commodore 128 a comfortable machine for working with files, writing text, and trying your own applications. The shell keeps common tasks within reach, and the kernel implements shared operations such as opening a file or displaying a menu.

The available RAM, IEC drives, and the VDC shape the design. Expanded memory holds suspended applications and their unsaved work. If you want to understand a routine or try a different approach, start with the examples and follow their code to the services they use.

This project was developed with assistance from Codex.
