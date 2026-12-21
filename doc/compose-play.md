# COMPOSE and PLAY user manual

COMPOSE is a Bank 1 SID tracker for the C128's 80-column display. PLAY also runs in Bank 1.

## From sheet music to the grid

On sheet music, you follow the music from left to right. In COMPOSE, time runs down the screen. Each column is a voice, like an instrumental part on the score. Notes on the same row in different columns begin together. Use three columns on the same row for a three-note chord.

Each row is a sixteenth note. Count 16 rows for each measure in 4/4.

| Note value | Rows |
|---|---:|
| Sixteenth | 1 |
| Eighth | 2 |
| Quarter | 4 |
| Half | 8 |
| Whole | 16 |

Enter a note on the first row of its duration. The `...` cells sustain the previous note in that voice. Another note replaces it, and **Space** inserts a cut (`===`). To write a rest after a note, put a cut at the start of the rest. **DEL** removes the event and leaves the cell as `...`.

### Enter and listen to your first measure

1. Run `compose`. The cursor starts on row `0001`, in voice `SID1-1`, with octave 4 selected.
2. Enter four quarter notes, C, D, E, and F, using the keys in the table. After each note, the cursor moves down one row. Press **Down** three times to reach the next starting row.

   | Row | Key | Result |
   |---|---|---|
   | 0001 | Z | C4 (`C-4`) |
   | 0005 | X | D4 (`D-4`) |
   | 0009 | C | E4 (`E-4`) |
   | 0013 | V | F4 (`F-4`) |
   | 0017 | Space | Cuts the F at the end of the measure |

3. Press **F5** or choose **F7 → Song → Preview**. Press **Esc** to return.
4. Save with **F3** and enter `scale`. At the DESK-OS prompt, run `play scale` to hear the saved song.

A **pattern** contains 32 rows, or two measures in 4/4. The **order** determines which pattern plays at each position in the song. Assign the same pattern to two positions to reuse the notes. Any edits to that pattern affect both positions.

To adjust a note's duration, place the cursor on that note in the voice you want to edit. **Song → Extend** (**Ctrl+I**) inserts an empty row below and shifts later notes and cuts in that voice. **Song → Shorten** (**Ctrl+K**) removes one empty row per press. It stops when the row below contains a note or cut. These shortcuts can cross pattern boundaries and detach shared patterns for the affected positions. Other voices and lyrics keep their rows.

### Second SID

To configure preview, open **F7 → Song → SID output**. Use the arrow keys to choose **None** or the second SID address and press **Enter**. **Esc** keeps the previous selection.

During **Preview**, press **1–6** to mute or unmute individual voices. **1–3** control the first SID, and **4–6** control the second when enabled. Mute the other voices to listen to one on its own. Each preview starts with all voices enabled.

The `SID2-1`, `SID2-2`, and `SID2-3` columns are saved in the `.str` file. COMPOSE creates that file even when those columns are empty. PLAY shows six meters when it finds the `.str`, and the second SID meters move when those voices have notes. To hear them, specify the second SID address, for example `play scale d420`.

## Compose and edit

In **Open** and **Save**, the drive appears before the filename. Press **F2** to choose it before typing. **F1** opens the selected drive's file list. Pressing **Enter** with an empty filename also opens the list.

From the grid, **Ctrl+Y** or **Alt+Tab** opens the session menu when the REU is mounted as **M:**. Choose **Shell** to suspend COMPOSE and return to the prompt, or choose another session to resume it.
The menu identifies each session by its executable name and a slot number, for example `compose0` or `edit0`.

Row numbers run continuously through the song. At the last row, press **Down** to add a blank 32-row pattern. The arrow keys move across pattern boundaries.

Use `compose enola-gay` or `compose enola-gay.mus` to open a song from the active drive on startup. COMPOSE looks for matching `.str` and `.wds` files on that drive.

Type `compose`. **F7** opens the **File**, **Song**, and **Help** menus. Left and Right change menus, Up and Down select an item, Enter activates it, and Esc cancels. Menus show the shortcuts. The status bar shows the song and messages.

- **F1** opens, **F3** saves, **F2/F4** jump to the start and end of the song, and **F6/F8** go to the first and last track in the row. **Ctrl+U** moves back 16 rows and **Ctrl+D** moves forward 16 rows, crossing patterns in song order. Both are also in **F7 → Song**.
- Move with the arrow keys. `Z S X D C V G B H N J M` enter the chromatic notes from C to B. `<` and `>` change octave. Space enters a note cut and DEL clears the cell. `...` lets the previous note continue.
- `+` and `-` change tempo. In **Song → Order**, `0` through `7` assign a pattern, `+` appends an order position, and `-` removes the last position if selected. Use `[` and `]` to move through the order.
- **Song → Waveform** opens a list of waveforms for the selected voice. Choose triangle, saw, pulse, or noise with the arrow keys and press Enter. Esc keeps the previous waveform.
- **F5** and **Song → Preview** play from the beginning. The **Song** menu also displays the start and end shortcuts for the row (**F6/F8**) and the song (**F2/F4**).

## SIDPlayer files and karaoke

The grid supports up to 512 rows across 16 order positions of 32 rows, up to 16 distinct patterns, and notes from C0 through B7. In **Song → Order**, use Left and Right to select any pattern for the current position.

**File → Save** writes the historical set as **PRG** files. `.mus` stores voices 1–3, `.str` stores voices 4–6, and `.wds` holds the lyrics. Keep all three files together under the same base name. Export rounds the tempo to the nearest Sidplayer jiffy with a minimum of about 56 BPM.

**Song → Subtitle** attaches up to 40 PETSCII characters to the current order position and row. Enter confirms, F2 removes the cue, and Esc cancels. Save an empty cue to clear the lyric during playback. A song supports 24 cues.

**F1** opens a SIDPlayer `.mus`. Enter in an empty filename field opens the picker for `.mus` files stored as PRG. A missing extension becomes `.mus`. Esc cancels the dialog or picker. To choose a different name, use **File → Save as**.

Historical import quantizes notes to sixteenth-note rows. Some articulations, effects, and tempo changes may be lost. If the song exceeds 512 rows, COMPOSE imports the first 512 and displays a notice. **Song → Preview** plays the complete original until you edit the grid. COMPOSE asks before replacing an imported original with the grid version. The operation needs room for three temporary files. Check the `cmus-bak.*` files if automatic recovery fails.

## PLAY and the visualizer

```text
play demo
play b:demo.mus d420
play m:demo.mus mono
```

PLAY reads historical SIDPlayer files and looks for `.str` and `.wds` companions with the same base name and displays plain WDS lyrics when the song triggers them. Playback covers notes, rests, ties, tempo, envelopes, waveforms, repeats, and phrase calls among other commands. Audio compatibility with Enhanced Sidplayer is partial. Some modulation commands, duration variants, and graphical WDS frames remain unsupported. The grid keeps one waveform per voice and uses a fixed envelope in preview. Keep original files separately to preserve all instrument changes.

`PLAY` prints its meters and lyrics below the command without clearing the console. A SIDPlayer song with a companion `.str` shows six bars. A song with only a `.mus` shows three. The bars estimate voice activity and peak at note onset. Press **Esc** or **STOP** to stop. Audio defaults to the first SID at `$D400`. To enable the second SID, pass its address as `d420`, `d440`, `d460`, `d480`, `d4a0`, `d4c0`, `d4e0`, or `de00`.

The VICE launchers mount `music.d71` on device 9 (**B:**) and enable the second SID at `$D420`. Try `play b:canon-in-d d420` or `play b:when-a-man d420`. Disk names fit the 16-character limit and keep each song's companion files together.

PLAY supports up to 33 KiB and COMPOSE up to 16 KiB for the combined `.mus`, `.str`, and `.wds` files. Filenames follow the general DESK-OS rules and fit in 16 characters including the extension.

Format reference: [Sidplayer Music File Contents by Dick Thornton](https://svn.code.sf.net/p/vice-emu/code/testprogs/vsid/sidplayer/filestru2.txt).
