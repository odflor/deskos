#include "../lib/tui.h"
#include <cbm.h>
#include <stdio.h>
#include <string.h>
#include "../locale/locale.h"
#include "music.h"
#include "sidplayer.h"
#include "file-progress.h"

#define REVERSE 0x80
#define ESCAPE 27
#define GRID_HEIGHT 16
#define ACTION_NEW 1
#define ACTION_HELP 3
#define ACTION_SAVE_AS 5
#define ACTION_SUBTITLE 6
#define ACTION_ORDER 7
#define ACTION_SID 8
#define ACTION_WAVE 10
#define KEY_EXTEND_NOTE 9
#define KEY_SHORTEN_NOTE 11
#define KEY_PAGE_UP 21
#define KEY_PAGE_DOWN 4

static struct mus_song song;
static char filename[17];
static const char* message = TXT_MUS_NEW;
static unsigned char order, row, track, octave = 4, sound, dirty, device, active_device;
static unsigned char last_page = 255, last_order = 255, last_row, last_track;
static const char* last_subtitle;
static unsigned char legacy_preview, foreign;
static const char* const waves[] = {TXT_MUS_TRI, TXT_MUS_SAW, TXT_MUS_PULSE, TXT_MUS_NOISE};


static unsigned char key(void)
{
    mus_call(KRNL_KEY_READ);
    return KRNL_REQUEST.result;
}

static void invalidate(void)
{
    last_page = 255;
}

static void popup(const char* title, const char* text, const char* keys, unsigned char input)
{
    tui_dialog(title, text, keys, input);
}

static unsigned char confirm(const char* title, const char* prompt)
{
    unsigned char answer;

    popup(title, prompt, TXT_YES_NO_KEYS, 0);
    answer = key();
    return answer == DESKOS_YES_LOWER || answer == DESKOS_YES_UPPER;
}

static unsigned char discard(void)
{
    return !dirty || confirm(TXT_EDIT_UNSAVED, TXT_EDIT_DISCARD);
}


static unsigned char ask_name(char* name, unsigned char save, unsigned char* file_device)
{
    const char* title = save ? TXT_MUS_SAVE_TITLE : TXT_MUS_OPEN_TITLE;
    unsigned char result;

    strcpy(name, save ? filename : "");
    *file_device = save && *name ? device : active_device;
    popup(title, TXT_EDIT_PICK_TIP, TXT_NAME_KEYS, 1);
    result = file_name_input(name, file_device);
    if (!result) return 0;
    if (result == 2 || !*name) {
        KRNL_REQUEST.device = *file_device;
        KRNL_REQUEST.style = CBM_T_PRG | KRNL_PICK_MUS;
        krnl_tui_pick_file();
        if (KRNL_REQUEST.result != KRNL_PICK_SELECTED) return 0;
        strcpy(name, (char*)KRNL_REQUEST.data);
        if (mus_name(name, 0)) return 2;
    } else if (mus_name(name, 1)) {
        return 1;
    }
    message = TXT_MUS_BAD_NAME;
    return 0;
}

static void load_document(const char* name, unsigned char source)
{
    unsigned char result;

    file_progress_start(name, 0);
    legacy_preview = 0;
    result = sidplayer_load(name, source);
    if (result) {
        message = result == MUS_INVALID ? TXT_MUS_INVALID : TXT_MUS_READ_FAILED;
        return;
    }
    legacy_preview = sidplayer_import(&song);
    foreign = 1;
    device = source;
    strcpy(filename, name);
    order = row = track = dirty = 0;
    message = legacy_preview ? TXT_MUS_PARTIAL_IMPORT : TXT_MUS_IMPORTED;
}

static void open_document(void)
{
    char name[17];
    unsigned char source;

    if (discard() && ask_name(name, 0, &source)) load_document(name, source);
}

static void save_document(unsigned char save_as)
{
    char name[17];
    unsigned char destination, result = ask_name(name, 1, &destination), replace;

    if (!result) return;
    replace = destination == device && strcmp(name, filename) == 0;
    if (replace && foreign && !confirm(TXT_MUS_SAVE_TITLE, TXT_MUS_REPLACE_GRID)) return;
    if (result == 2 && !replace) {
        if (!confirm(TXT_MUS_SAVE_TITLE, TXT_EDIT_REPLACE_ASK)) return;
        replace = 1;
    }
    if (save_as && replace && !foreign && !confirm(TXT_MUS_SAVE_TITLE, TXT_EDIT_REPLACE_ASK)) return;
    legacy_preview = 0;
    file_progress_start(name, 1);
    result = sidplayer_save(&song, name, destination, replace);
    if (result == MUS_RECOVER) message = TXT_MUS_RECOVER;
    else if (result == MUS_ERROR) message = TXT_EDIT_SAVE_FAILED;
    else {
        strcpy(filename, name);
        device = destination;
        dirty = foreign = 0;
        message = result == MUS_BACKUP ? TXT_MUS_BACKUP : TXT_EDIT_SAVED;
    }
}

static const char* subtitle(void)
{
    unsigned char i;

    for (i = 0; i < MUS_CUES; ++i) {
        if (song.cues[i].order == order && song.cues[i].row == row) return song.cues[i].text;
    }
    return "";
}

static void edit_subtitle(void)
{
    unsigned char i, slot = MUS_CUES, existing = MUS_CUES, result;
    char text[MUS_CUE_WIDTH + 1];

    for (i = 0; i < MUS_CUES; ++i) {
        if (song.cues[i].order == order && song.cues[i].row == row) existing = i;
        if (song.cues[i].order == MUS_CUE_UNUSED) slot = i;
    }
    if (existing != MUS_CUES) slot = existing;
    if (slot == MUS_CUES) {
        message = TXT_MUS_CUES_FULL;
        return;
    }
    strcpy(text, subtitle());
    popup(TXT_MUS_CUE_TITLE, TXT_MUS_CUE_PROMPT, TXT_MUS_CUE_KEYS, 1);
    result = file_name_input(text, 0);
    if (!result) return;
    if (result == 2) song.cues[slot].order = MUS_CUE_UNUSED;
    else {
        song.cues[slot].order = order;
        song.cues[slot].row = row;
        memset(song.cues[slot].text, 0, sizeof(song.cues[slot].text));
        strcpy(song.cues[slot].text, text);
    }
    dirty = 1;
}

static unsigned char unused_pattern(void)
{
    unsigned char pattern, i;

    for (pattern = 0; pattern < MUS_PATTERNS; ++pattern) {
        for (i = 0; i < song.orders && song.order[i] != pattern; ++i) {}
        if (i == song.orders) break;
    }
    return pattern;
}

static void append_pattern(void)
{
    unsigned char pattern;

    if (song.orders == MUS_ORDERS) return;
    pattern = unused_pattern();
    memset(song.notes[pattern], 0, sizeof(song.notes[pattern]));
    order = song.orders++;
    song.order[order] = pattern;
    row = 0;
    dirty = 1;
    legacy_preview = 0;
}

static void next_row(unsigned char extend)
{
    if (row + 1 < MUS_ROWS) ++row;
    else if (order + 1 < song.orders) {
        ++order;
        row = 0;
    } else if (extend) append_pattern();
}

static unsigned char* voice_cell(unsigned int position)
{
    return &song.notes[song.order[position / MUS_ROWS]][position % MUS_ROWS][track];
}

static void shift_voice(unsigned char extend)
{
    unsigned int first = (unsigned int)order * MUS_ROWS + row + 1;
    unsigned int end = (unsigned int)song.orders * MUS_ROWS;
    unsigned int pos = end, last;
    unsigned char i, j, pattern, new_pattern, saved_order = order, saved_row = row;

    while (pos > first && !*voice_cell(pos - 1)) --pos;
    if (extend) {
        if (pos == end) {
            if (song.orders == MUS_ORDERS) {
                message = TXT_MUS_GRID_FULL;
                return;
            }
            append_pattern();
            order = saved_order;
            row = saved_row;
        }
    } else if (pos == first || *voice_cell(first)) return;

    /* Detach shared patterns before editing this occurrence. */
    last = extend ? pos : pos - 1;
    for (i = first / MUS_ROWS; i <= last / MUS_ROWS; ++i) {
        pattern = song.order[i];
        for (j = 0; j < song.orders; ++j) {
            if (j != i && song.order[j] == pattern) {
                new_pattern = unused_pattern();
                memcpy(song.notes[new_pattern], song.notes[pattern], sizeof(song.notes[0]));
                song.order[i] = new_pattern;
                break;
            }
        }
    }
    if (extend) {
        for (; pos > first; --pos) *voice_cell(pos) = *voice_cell(pos - 1);
    } else {
        for (pos = first; pos < last; ++pos) *voice_cell(pos) = *voice_cell(pos + 1);
    }
    *voice_cell(pos) = 0;
    dirty = 1;
    legacy_preview = 0;
    last_page = 255;
}

static void edit_order(void)
{
    unsigned char value, i;

    popup(TXT_MUS_ORDER_TITLE, TXT_MUS_ORDER_PROMPT, TXT_MUS_ORDER_KEYS, 0);
    value = key();
    if (value >= '0' && value <= '7') song.order[order] = value - '0';
    else if (value == CH_CURS_LEFT && song.order[order]) --song.order[order];
    else if (value == CH_CURS_RIGHT && song.order[order] + 1 < MUS_PATTERNS) ++song.order[order];
    else if (value == '+') {
        append_pattern();
        return;
    } else if (value == '-' && song.orders > 1 && order == song.orders - 1) {
        --song.orders;
        --order;
        for (i = 0; i < MUS_CUES; ++i) {
            if (song.cues[i].order == song.orders) song.cues[i].order = MUS_CUE_UNUSED;
        }
    } else return;
    dirty = 1;
}

static void format_note(char* cell, unsigned char value)
{
    static const char note_names[] = "C-C#D-D#E-F-F#G-G#A-A#B-";

    if (!value) memcpy(cell, "...", 3);
    else if (value == MUS_CUT) memcpy(cell, "===", 3);
    else {
        --value;
        memcpy(cell, note_names + (value % 12) * 2, 2);
        cell[2] = '0' + value / 12;
    }
}

static void grid_draw(unsigned char x, unsigned char y, unsigned char width,
                      unsigned char style, const char* text)
{
    unsigned char i;
    KRNL_REQUEST.x = x - 1;
    KRNL_REQUEST.y = y - 2;
    KRNL_REQUEST.style = style;
    KRNL_REQUEST.count = width;
    for (i = 0; i < width; ++i) KRNL_REQUEST.data[i] = *text ? *text++ : 32;
    mus_call(KRNL_VIEW_DRAW);
}

static void draw_cell(unsigned char index, unsigned char voice, unsigned char page,
                      unsigned char style)
{
    char cell[4];

    format_note(cell, song.notes[song.order[order]][index][voice]);
    cell[3] = 0;
    grid_draw(9 + voice * 11, 4 + index - page, 3, style, cell);
}

static void grid_row(unsigned char index, unsigned char page)
{
    char line[73], number[5];
    const unsigned char* notes = song.notes[song.order[order]][index];
    unsigned char column;

    memset(line, ' ', sizeof(line) - 1);
    line[sizeof(line) - 1] = 0;
    sprintf(number, "%04u", (unsigned int)order * MUS_ROWS + index + 1);
    memcpy(line, number, 4);
    for (column = 0; column < MUS_TRACKS; ++column) {
        format_note(line + 6 + column * 11, notes[column]);
    }
    grid_draw(3, 4 + index - page, sizeof(line) - 1, KRNL_TUI_TEXT, line);
}

static void render(unsigned char quick)
{
    unsigned char page = row & ~(GRID_HEIGHT - 1), line;
    char text[80];
    const char* cue;

    KRNL_REQUEST.x = 8 + track * 11;
    KRNL_REQUEST.y = 2 + row - page;
    mus_call(KRNL_VIEW_FOCUS);
    if (KRNL_REQUEST.result) invalidate();
    if (last_page == 255) {
        KRNL_REQUEST.x = KRNL_FRAME_COMPOSE;
        mus_call(KRNL_FRAME_DRAW);
        mus_draw(0, 0, 80, KRNL_TUI_ACCENT | REVERSE, TXT_MUS_TITLE);
        grid_draw(3, 3, 73, KRNL_TUI_TEXT, "      SID1-1     SID1-2     SID1-3     SID2-1     SID2-2     SID2-3");
    }
    if (page != last_page || order != last_order) {
        for (line = page; line < page + GRID_HEIGHT; ++line) grid_row(line, page);
    } else {
        if (last_row != row || last_track != track)
            draw_cell(last_row, last_track, page, KRNL_TUI_TEXT);
    }
    draw_cell(row, track, page, KRNL_TUI_POPUP | REVERSE);
    quick = quick && last_page != 255 && order == last_order;
    last_page = page;
    last_order = order;
    last_row = row;
    last_track = track;
    cue = subtitle();
    if (!quick || cue != last_subtitle) grid_draw(3, 20, 73, KRNL_TUI_POPUP, cue);
    last_subtitle = cue;
    if (quick) return;
    sprintf(text, "%02u/%02u  %s %u   %u BPM   %s %u   %s   %s", order + 1, song.orders,
            TXT_MUS_PATTERN_SHORT, song.order[order], song.tempo, TXT_MUS_OCTAVE,
            octave, waves[song.wave[track]], mus_sound_name(sound));
    grid_draw(1, 2, KRNL_VIEW_WIDTH, KRNL_TUI_POPUP, text);
    sprintf(text, "%c %s %s | %s", dirty ? '*' : ' ', TXT_MUS_FILE,
            filename[0] ? filename : TXT_MUS_UNNAMED, message);
    mus_draw(0, KRNL_STATUS_ROW, 79, KRNL_TUI_ACCENT | REVERSE, text);
}

static unsigned char menu(void)
{
    static const unsigned char definition[] =
        "\x02" "\x05\x04" TXT_EDIT_MENU_FILE
        "\x0b\x0f" TXT_MUS_MENU_SONG TXT_EDIT_MENU_PAGES;
    static const unsigned char actions[] = {
        0, ACTION_NEW, CH_F1, CH_F3, ACTION_SAVE_AS,
        ACTION_SUBTITLE, ACTION_ORDER, CH_F5, ACTION_SID, ACTION_WAVE,
        0, CH_F6, CH_F8, CH_F2, CH_F4, 0, KEY_EXTEND_NOTE, KEY_SHORTEN_NOTE,
        KEY_PAGE_UP, KEY_PAGE_DOWN,
        ACTION_HELP
    };
    KRNL_REQUEST.y = 1;
    KRNL_REQUEST.style = 24;
    tui_menu(definition, sizeof(definition) - 1, TXT_MUS_TITLE);
    return KRNL_REQUEST.result < sizeof(actions) ? actions[KRNL_REQUEST.result] : 0;
}

static unsigned char select_option(unsigned char waveform)
{
    unsigned char mode, count = waveform ? sizeof(waves) / sizeof(waves[0]) : MUS_SOUND_MODES;
    unsigned char definition[KRNL_BUFFER_SIZE];
    unsigned char* data = definition;
    const char* label;

    *data++ = 1;
    *data++ = 30;
    *data++ = count;
    for (mode = 0; mode < count; ++mode) {
        label = waveform ? waves[mode] : (mode ? mus_sound_name(mode) : TXT_MUS_NO_SECOND_SID);
        strcpy((char*)data, label);
        data += strlen(label) + 1;
    }
    KRNL_REQUEST.y = 5;
    KRNL_REQUEST.style = 24;
    tui_menu(definition, data - definition, waveform ? TXT_MUS_WAVE_TITLE : TXT_MUS_SID_TITLE);
    return KRNL_REQUEST.result;
}

static unsigned char enter_note(unsigned char value)
{
    static const char piano[] = "zsxdcvgbhnjmZSXDCVGBHNJM";
    const char* note = strchr(piano, value);
    unsigned char* cell = &song.notes[song.order[order]][row][track];

    if (value == CH_DEL) *cell = 0;
    else if (value == ' ') *cell = MUS_CUT;
    else if (value && note) *cell = octave * 12 + (note - piano) % 12 + 1;
    else return 0;
    dirty = 1;
    legacy_preview = 0;
    next_row(0);
    return 1;
}

int main(void)
{
    unsigned char value, action, selected, quick = 0;
    char name[17];

    mus_call(KRNL_ARGS);
    active_device = device = KRNL_REQUEST.y;
    mus_new(&song);
    if (KRNL_REQUEST.data[0]) {
        message = TXT_MUS_BAD_NAME;
        if (strlen((const char*)KRNL_REQUEST.data) < sizeof(name)) {
            strcpy(name, (const char*)KRNL_REQUEST.data);
            if (mus_name(name, 1)) load_document(name, device);
        }
    }
    mus_call(KRNL_DESKTOP_QUERY);
    if (KRNL_REQUEST.count & KRNL_CAP_WINDOWS) {
        /* Normal size includes two border cells on each axis. */
        KRNL_REQUEST.x = 70 - 2;
        KRNL_REQUEST.y = 18 - 2;
        KRNL_REQUEST.style = KRNL_WIN_RESIZABLE | KRNL_WIN_MAXIMIZED;
        KRNL_REQUEST.data[0] = 32;
        KRNL_REQUEST.data[1] = 8;
        KRNL_REQUEST.data[2] = KRNL_VIEW_WIDTH;
        KRNL_REQUEST.data[3] = KRNL_VIEW_HEIGHT;
        mus_call(KRNL_WINDOW_SET);
    }
    invalidate();
    for (;;) {
        render(quick);
        quick = 0;
        mus_call(KRNL_SESSION_KEY);
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) {
            invalidate();
            continue;
        }
        value = KRNL_REQUEST.result;
        if (KRNL_REQUEST.count == KRNL_WINDOW_CLOSE) {
            if (discard()) break;
            invalidate();
            continue;
        }
        action = value == CH_F7 ? menu() : 0;
        if (action == ACTION_NEW && discard()) {
            mus_new(&song);
            filename[0] = 0;
            order = row = track = dirty = foreign = legacy_preview = 0;
            message = TXT_MUS_NEW;
        } else if (action == ACTION_HELP || value == 0x84) {
            popup(" COMPOSE Help", TXT_MUS_HELP,
                  TXT_RETURN_KEY, 0);
            key();
        } else if (action >= CH_F1 || action == KEY_EXTEND_NOTE || action == KEY_SHORTEN_NOTE ||
                   action == KEY_PAGE_UP || action == KEY_PAGE_DOWN) value = action;
        else if (action == ACTION_SAVE_AS) save_document(1);
        else if (action == ACTION_SUBTITLE) { legacy_preview = 0; edit_subtitle(); }
        else if (action == ACTION_ORDER) { legacy_preview = 0; edit_order(); }
        else if (action == ACTION_SID) {
            selected = select_option(0);
            if (selected) sound = selected - 1;
        } else if (action == ACTION_WAVE) {
            selected = select_option(1);
            if (selected && song.wave[track] != selected - 1) {
                song.wave[track] = selected - 1;
                dirty = 1;
                legacy_preview = 0;
            }
        }

        switch (value) {
            case KEY_EXTEND_NOTE: shift_voice(1); break;
            case KEY_SHORTEN_NOTE: shift_voice(0); break;
            case CH_CURS_LEFT: if (track) --track; break;
            case CH_CURS_RIGHT: if (track + 1 < MUS_TRACKS) ++track; break;
            case CH_CURS_UP:
                quick = 1;
                if (row) --row;
                else if (order) { --order; row = MUS_ROWS - 1; }
                break;
            case CH_CURS_DOWN: next_row(1); quick = 1; break;
            case '[': if (order) --order; break;
            case ']': if (order + 1 < song.orders) ++order; break;
            case '<': if (octave) --octave; break;
            case '>': if (octave < 7) ++octave; break;
            case '+': if (song.tempo < MUS_MAX_BPM) { ++song.tempo; dirty = 1; } break;
            case '-': if (song.tempo > MUS_MIN_BPM) { --song.tempo; dirty = 1; } break;
            case CH_F1: open_document(); break;
            case CH_HOME: case CH_F2: order = row = track = 0; break;
            case CH_F3: save_document(0); break;
            case CH_F4: order = song.orders - 1; row = MUS_ROWS - 1; break;
            case CH_F5:
                if (legacy_preview) sidplayer_play(sound);
                else mus_play(&song, sound);
                break;
            case CH_F6: track = 0; break;
            case CH_F8: track = MUS_TRACKS - 1; break;
            case KEY_PAGE_UP:
                if (row >= GRID_HEIGHT) row -= GRID_HEIGHT;
                else if (order) { --order; row += GRID_HEIGHT; }
                else row = 0;
                break;
            case KEY_PAGE_DOWN:
                if (row < GRID_HEIGHT) row += GRID_HEIGHT;
                else if (order + 1 < song.orders) { ++order; row -= GRID_HEIGHT; }
                else row = MUS_ROWS - 1;
                break;
            default:
                if (!action) {
                    quick = dirty;
                    quick &= enter_note(value);
                }
                break;
        }
        if (action || value == 0x84 || value == CH_F7 || value == CH_F1 || value == CH_F2 ||
            value == CH_F3 || value == CH_F4 || value == CH_F5) invalidate();
    }
    krnl_tui_clear();
    return 0;
}
