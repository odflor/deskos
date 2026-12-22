# DESK-OS BASIC

`BASIC` opens the Bank 1 editor and compiler. `BASRUN` loads the resulting p-code into a separate Bank 1 application. Both use the Commodore 128's 80-column display.

1. Type `basic circuit.bas` on the system disk, or type `basic` and use **F1** to open a source file. In the file dialog, **F2** cycles available drives. **Enter** with an empty filename opens the file list. **Esc** cancels.
2. Edit the source. Press **F3** to save it as a `.bas` SEQ file. To compile changes in the editor, choose **F7 → Run → Compile** or press **Ctrl+B**. The compiler uses the current buffer and writes a `.prg` next to the named source. Save separately to keep source changes.
3. Close BASIC with **[X]** or **Ctrl+W**. Type `basrun circuit.prg`. You can prefix the program filename with a drive, as in `basrun b:circuit.prg`. **Esc** stops a running program. At the end, press **Enter** or **Esc** to return to DESK-OS.

BASIC displays the source name while compiling and then the PRG name while writing it. A dialog confirms the generated file or reports a compile or write error. Dismissing a compile error moves the cursor to the start of the affected line. If the document has no name yet, save it with **F3** before compiling.

`circuit.prg` runs the program from the active drive when DESK-OS detects the p-code header. You can also type `CIRCUIT.PRG` or use `RUN B:circuit.prg` to select another drive. DESK-OS loads BASRUN from the system disk.

Use `circuit` at the prompt or as a command in a `.bat` file. DESK-OS looks for `circuit.bat`, `circuit.cmd`, and `circuit.prg` in that order. After you dismiss the BASRUN message, the batch continues with the next command.

`circuit.bas` is a snake game about collecting relays with W/A/S/D. `sky-arc.bas` is a two-player contest to service a weather beacon. A/D adjusts horizontal speed, W/S adjusts lift, and Space launches. The first team to service three beacons wins.

**Ctrl+R** or **F7 → Run → Run** compiles the current buffer, saves the `.prg`, and runs it immediately. BASIC automatically replaces an existing `.prg` once the new file is saved. Compile and write errors still open a dialog. You can test changes to a named source before saving them. Press **Esc** during execution or **Enter** when it finishes to return to the editor. Running from the editor supports up to seven arrays per program. Use `BASRUN` for programs that use more.

In **F7 → Edit**, **F6** and **F8** move to the start and end of the line. **F2** and **F4** move to the start and end of the program. **Ctrl+U** moves up one page and **Ctrl+D** moves down one page. **F5** marks the start of a selection.

## Language

Use one statement per line with strictly increasing numeric labels from 1 through 65535. Blank lines are allowed. This release implements the following integer BASIC subset.

| Syntax | Behavior |
| --- | --- |
| `A=4`, `LET X(A)=7` | Scalars A–Z and separate arrays A–Z with indices 0–127. Everything starts at zero. |
| `+ - * / MOD` | Signed 16-bit integer arithmetic. Division truncates toward zero. |
| `= <> < <= > >=` | Comparisons yield 1 or 0. Parentheses group expressions. |
| `IF A>4 THEN 100`, `GOTO 100` | Branch to an existing line label. |
| `GOSUB 100`, `RETURN` | Call and return from a subroutine, up to 32 nested calls. |
| `PRINT "Score ";A` | Print text and numbers, then move to column 0 of the next row. A final semicolon keeps the cursor on the same line. |
| `CLS`, `LOCATE 4,10` | Clear the program window or move to row 4, column 10. Rows run from 1 to 21 and columns from 1 to 78. |
| `K=KEY()`, `R=RND(10)`, `WAIT 5` | Consume a pending PETSCII key or get 0, generate a number from 0 through 9, or wait five video frames. |
| `REM comment`, `END` | Add a comment or end execution. An apostrophe also starts a comment. |

The source limit is 12 KiB. A program can contain up to 256 numbered lines and 256 branch references. The compiled file is limited to 8 KiB. DESK-OS BASIC uses its own versioned p-code inside a CBM PRG file and runs through `BASRUN`. QuickBASIC sources may need adaptation to this subset.
