#include "../lib/tui.h"
#include "../locale/locale.h"
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "file-progress.h"

#ifdef DESKOS_BASIC_EDITOR
#include "basic-code.h"
#define CAPACITY (9u * 1024u)
#define SOURCE_EXT ".bas"
#define SAVE_TEMP "deskos-bas.tmp"
#define SAVE_BACKUP "deskos-bas.bak"
#define COMPILE_TEMP "deskos-prg.tmp"
#define COMPILE_BACKUP "deskos-prg.bak"
#define KEY_COMPILE 2
#define KEY_RUN 18
static unsigned char compiled[BASIC_CODE_LIMIT];
static char compile_status[40];
#define EDIT_BAR " [=]  File  Edit  Run  Windows  Help                                 F7 Menu"
#define COMPILE_MENU "Compile Ctrl+B\0"
#define RUN_MENU "Run Ctrl+R\0"
#define NAV_MENU "Line start F6\0Line end F8\0Program start F2\0Program end F4\0"
#define BASIC_HELP_TITLE " BASIC Help"
#define COMPILE_HELP " Ctrl+B Compile .prg   Ctrl+R Compile and run"
#define BASIC_FILE_HELP " Run menu: Compile / Run. F3 saves the .bas source."
#define COMPILE_ERROR "Error at line "
#define COMPILE_NAME "Save the .bas source with F3."
#define COMPILE_DONE "Compiled: "
#else
#define CAPACITY (28u * 1024u)
#define SOURCE_EXT ".txt"
#define SAVE_TEMP "deskos-edit.tmp"
#define SAVE_BACKUP "deskos-edit.bak"
#define EDIT_BAR TXT_EDIT_BAR
#endif
#define NO_SELECTION 0xffffu
static unsigned char view_x, view_y, columns = KRNL_VIEW_WIDTH, rows_visible = KRNL_VIEW_HEIGHT;
#define COLUMNS columns
#define CACHE_VALID (KRNL_VIEW_WIDTH + 1)
#define DOCUMENT_TOP 1
#define ROWS KRNL_VIEW_HEIGHT
#define FILENAME_MAX 16
#define ESCAPE 27
#define MENU_NEW 241
#define MENU_SAVE_AS 242
#define MENU_HELP 243
#define HELP_KEY 0x84
#define KEY_COPY 3
#define KEY_CUT 24
#define KEY_PASTE 22
#define KEY_PAGE_UP 21
#define KEY_PAGE_DOWN 4
#define REVERSE 0x80
#include "../kernel/filename.h"

/* The cursor is the gap. Text after it starts at tail. */
static unsigned int head, tail = CAPACITY, top;
static unsigned char dirty;
static unsigned char active_device, document_device, file_device;
static unsigned char fast_edit, edit_y;
static unsigned int edit_row, edit_end;
#ifdef DESKOS_BASIC_EDITOR
#define STATUS_ROW 22
#define SIZE_ROW 23
#define CURSOR_ONLY 2
static char screen[SIZE_ROW + 1][KRNL_VIEW_WIDTH + 2];
static unsigned int displayed_size;
static unsigned char displayed_dirty, displayed_mark;
static const char* displayed_status;
#else
static char screen[ROWS + 1][KRNL_VIEW_WIDTH + 2];
#endif
static unsigned char marked_from[24], marked_to[24];
static char filename[FILENAME_MAX + 1];
static unsigned char document[CAPACITY];
static unsigned int selection = NO_SELECTION;
static const char* status = TXT_EDIT_NEW;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static unsigned char key(void)
{
    call(KRNL_KEY_READ);
    return KRNL_REQUEST.result;
}

static void draw(unsigned char x, unsigned char y, unsigned char width,
                 unsigned char style, const char* text)
{
    krnl_tui_text_span(x, y, width, style, (const unsigned char*)text);
}

static void draw_row(unsigned char x, unsigned char y, unsigned char width,
                     unsigned char style, const char* text)
{
    unsigned char first, last, old_length, new_length;
    char* old = screen[y];

    if (!old[CACHE_VALID] || strcmp(old, text) != 0) {
        first = 0;
        last = width;
        if (old[CACHE_VALID]) {
            old_length = strlen(old);
            new_length = strlen(text);
            last = old_length > new_length ? old_length : new_length;
            while (first < last && old[first] == text[first]) {
                ++first;
            }
            while (new_length == old_length && last > first && old[last - 1] == text[last - 1]) {
                --last;
            }
        }
        if (first < width) draw(x + first, y > ROWS ? KRNL_STATUS_ROW : view_y + y - 1,
                                (last > width ? width : last) - first, style, text + first);
        strcpy(old, text);
        old[CACHE_VALID] = 1;
    }
}

static unsigned int length(void)
{
    return head + (CAPACITY - tail);
}

static unsigned char byte_at(unsigned int offset)
{
    return document[offset < head ? offset : offset + (tail - head)];
}

static unsigned char printable(unsigned char value)
{
    return (value >= 32 && value <= 126) || value >= 160;
}

static void move_to(unsigned int position)
{
    unsigned int count;

    if (head < position) {
        count = position - head;
        memmove(document + head, document + tail, count);
        tail += count;
    } else if (head > position) {
        count = head - position;
        tail -= count;
        memmove(document + tail, document + position, count);
    }
    head = position;
}

static unsigned int row_end(unsigned int start)
{
#ifdef DESKOS_BASIC_EDITOR
    unsigned int size = length();
    unsigned int count, before_gap;
    const unsigned char* found;
    if (start >= size) return start;
    count = size - start;
    if (count > COLUMNS) count = COLUMNS;
    if (start < head) {
        before_gap = head - start;
        if (before_gap > count) before_gap = count;
        found = memchr(document + start, CH_ENTER, before_gap);
        if (found) return found - document;
        start += before_gap;
        count -= before_gap;
    }
    if (!count) return start;
    found = memchr(document + start + (tail - head), CH_ENTER, count);
    return found ? found - document - (tail - head) : start + count;
#else
    unsigned int end = start;
    unsigned int size = length();

    while (end < size && end - start < COLUMNS && byte_at(end) != CH_ENTER) {
        ++end;
    }
    return end;
#endif
}

static unsigned char next_row(unsigned int* start)
{
    unsigned int end = row_end(*start);

    if (end >= length()) {
        return 0;
    }
    *start = end + (byte_at(end) == CH_ENTER);
    return 1;
}

static unsigned int cursor_row(unsigned int start, unsigned int* previous)
{
    unsigned int row = start;
    unsigned int next = row;

    *previous = start;
    while (next_row(&next) && next <= head) {
        *previous = row;
        row = next;
    }
    return row;
}

static void vertical(unsigned char down)
{
    unsigned int previous, row, destination, column, end;

    row = cursor_row(head < top ? 0 : top, &previous);
    if (!down && row == previous && row != 0) {
        row = cursor_row(0, &previous);
    }
    column = head - row;
    destination = down ? row : previous;
    if (down ? !next_row(&destination) : row == 0) {
        return;
    }
    end = row_end(destination);
    if (end - destination > column) {
        end = destination + column;
    } else if (end < length() && byte_at(end) != CH_ENTER) {
        --end; /* The wrap position belongs to the following row. */
    }
    move_to(end);
}

static void page(unsigned char down)
{
    unsigned char rows = rows_visible;
    unsigned int before;
#ifdef DESKOS_BASIC_EDITOR
    unsigned int previous, current, seek = 0;
    unsigned char visible_row = edit_y - DOCUMENT_TOP;
#endif

    do {
        before = head;
        vertical(down);
    } while (head != before && --rows);
#ifdef DESKOS_BASIC_EDITOR
    current = cursor_row(0, &previous);
    top = 0;
    while (seek < current) {
        next_row(&seek);
        if (visible_row) --visible_row;
        else next_row(&top);
    }
#endif
}

static void clipboard_call(unsigned char op, unsigned int offset, unsigned char count)
{
    KRNL_REQUEST.x = offset;
    KRNL_REQUEST.y = offset >> 8;
    KRNL_REQUEST.count = count;
    call(op);
}

static void copy_selection(unsigned char cut)
{
    unsigned int start, count, offset = 0;
    unsigned char i, chunk;
    if (selection == NO_SELECTION || selection == head) {
        status = TXT_EDIT_MARK;
        return;
    }
    start = selection < head ? selection : head;
    count = selection < head ? head - selection : selection - head;
    if (count > KRNL_CLIP_CAPACITY) {
        status = TXT_EDIT_TOO_LONG;
        return;
    }
    while (offset < count) {
        chunk = count - offset > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : count - offset;
        for (i = 0; i < chunk; ++i) KRNL_REQUEST.data[i] = byte_at(start + offset + i);
        clipboard_call(KRNL_CLIP_WRITE, offset, chunk);
        if (!KRNL_REQUEST.result) return;
        offset += chunk;
    }
    selection = NO_SELECTION;
    if (cut) {
        move_to(start);
        tail += count;
        dirty = 1;
    }
    status = cut ? TXT_EDIT_CUT : TXT_EDIT_COPIED;
}

static void paste(void)
{
    unsigned int clipboard_size, offset = 0;
    unsigned char chunk;

    clipboard_call(KRNL_CLIP_READ, 0, 0);
    clipboard_size = KRNL_REQUEST.x | ((unsigned int)KRNL_REQUEST.y << 8);
    if (!clipboard_size) {
        status = TXT_EDIT_CLIP_EMPTY;
    } else if (clipboard_size > tail - head) {
        status = TXT_EDIT_PASTE_FULL;
    } else {
        while (offset < clipboard_size) {
            clipboard_call(KRNL_CLIP_READ, offset, KRNL_BUFFER_SIZE);
            chunk = KRNL_REQUEST.count;
            if (!KRNL_REQUEST.result || !chunk) return;
            memcpy(document + head + offset, KRNL_REQUEST.data, chunk);
            offset += chunk;
        }
        head += clipboard_size;
        dirty = 1;
        selection = NO_SELECTION;
        status = TXT_EDIT_PASTED;
    }
}

static void render_line(unsigned int row, unsigned int end, unsigned char y)
{
    char line[KRNL_VIEW_WIDTH + 1];
    unsigned int first, last;
    unsigned char left = 0, right = 0, i = 0, value;
    char* cached = screen[y];
    unsigned char physical_y = view_y + y - 1;

    if (selection != NO_SELECTION) {
        first = selection < head ? selection : head;
        last = selection < head ? head : selection;
        if (first < last && first < end && last > row) {
            left = first > row ? first - row : 0;
            right = (last < end ? last : end) - row;
        }
    }
    while (row < end) {
        value = byte_at(row++);
        line[i++] = printable(value) ? value : '.';
    }
    line[i] = 0;
    if (!right && !marked_to[y]) {
        draw_row(view_x, y, COLUMNS, KRNL_TUI_TEXT, line);
    } else if (!cached[CACHE_VALID] || left != marked_from[y] ||
               right != marked_to[y] || strcmp(cached, line)) {
        if (left) draw(view_x, physical_y, left, KRNL_TUI_TEXT, line);
        if (right) draw(left + view_x, physical_y, right - left, KRNL_TUI_TEXT | REVERSE, line + left);
        if (right < COLUMNS)
            draw(right + view_x, physical_y, COLUMNS - right, KRNL_TUI_TEXT, line + right);
        strcpy(cached, line);
        cached[CACHE_VALID] = 1;
        marked_from[y] = left;
        marked_to[y] = right;
    }
}

static void render_document(void)
{
    unsigned int current, previous, edge, row, end;
    unsigned char i, y;

    current = cursor_row(head < top ? 0 : top, &previous);
    if (current < top) {
        top = current;
    }
    edge = top;
    for (i = 1; i < rows_visible && next_row(&edge); ++i) {
    }
    while (edge < current) {
        next_row(&top);
        next_row(&edge);
    }

    row = top;
    for (y = DOCUMENT_TOP; y < DOCUMENT_TOP + rows_visible; ++y) {
        end = row_end(row);
        render_line(row, end, y);
        if (row == current) {
            edit_row = row;
            edit_end = end;
            edit_y = y;
        }
#ifdef DESKOS_BASIC_EDITOR
        if (end < length()) {
            row = end + (byte_at(end) == CH_ENTER);
        } else {
            row = length() + 1;
        }
#else
        if (!next_row(&row)) {
            row = length() + 1;
        }
#endif
    }
}

static void render(void)
{
    char line[79];
    unsigned int column;
#ifdef DESKOS_BASIC_EDITOR
    unsigned int size = length();
    unsigned char marked = selection != NO_SELECTION;

    if (fast_edit == 1) {
        render_line(edit_row, edit_end, edit_y);
    } else if (!fast_edit) {
#else
    if (fast_edit) {
        edit_end = row_end(edit_row);
        render_line(edit_row, edit_end, edit_y);
    } else {
#endif
        if (!screen[0][CACHE_VALID]) {
#ifdef DESKOS_BASIC_EDITOR
            KRNL_REQUEST.x = KRNL_FRAME_EDITOR;
#else
            KRNL_REQUEST.x = KRNL_FRAME_EDIT;
#endif
            call(KRNL_FRAME_DRAW);
            if (columns != KRNL_REQUEST.x) top = 0;
            columns = KRNL_REQUEST.x;
            rows_visible = KRNL_REQUEST.y;
            view_x = KRNL_REQUEST.data[2];
            view_y = KRNL_REQUEST.data[3];
            draw(0, 0, 80, KRNL_TUI_ACCENT | REVERSE, EDIT_BAR);
            screen[0][CACHE_VALID] = 1;
        }
        render_document();
    }
#ifdef DESKOS_BASIC_EDITOR
    if (!fast_edit || !screen[STATUS_ROW][CACHE_VALID] || displayed_status != status) {
        strcpy(line, TXT_EDIT_FILENAME);
        strcat(line, filename[0] ? filename : TXT_EDIT_UNNAMED);
        strcat(line, "  |  ");
        strcat(line, status);
        draw_row(0, STATUS_ROW, 54, KRNL_TUI_ACCENT | REVERSE, line);
        displayed_status = status;
    }
    if (!screen[SIZE_ROW][CACHE_VALID] || displayed_size != size ||
        displayed_dirty != dirty || displayed_mark != marked) {
        strcpy(line, dirty ? "* " : "  ");
        utoa(size, line + strlen(line), 10);
        strcat(line, " / 12288");
        strcat(line, marked ? " selected" : " bytes");
        draw_row(54, SIZE_ROW, 25, KRNL_TUI_ACCENT | REVERSE, line);
        displayed_size = size;
        displayed_dirty = dirty;
        displayed_mark = marked;
    }
#else
    strcpy(line, TXT_EDIT_FILENAME);
    strcat(line, filename[0] ? filename : TXT_EDIT_UNNAMED);
    strcat(line, "  |  ");
    strcat(line, status);
    draw(0, KRNL_STATUS_ROW, 54, KRNL_TUI_ACCENT | REVERSE, line);
    strcpy(line, dirty ? "* " : "  ");
    utoa(length(), line + strlen(line), 10);
    strcat(line, " / ");
    utoa(CAPACITY, line + strlen(line), 10);
    strcat(line, selection == NO_SELECTION ? " bytes" : " selected");
    draw(54, KRNL_STATUS_ROW, 25, KRNL_TUI_ACCENT | REVERSE, line);
#endif
    column = head - edit_row;
    gotoxy(view_x + (column < COLUMNS ? (unsigned char)column : COLUMNS - 1), view_y + edit_y - 1);
}

#ifdef DESKOS_BASIC_EDITOR
static void move_cursor(unsigned int position)
{
    if (selection == NO_SELECTION && screen[edit_y][CACHE_VALID] &&
        position >= edit_row && position <= edit_end &&
        (position != edit_end || edit_end == length() || byte_at(edit_end) == CH_ENTER)) {
        fast_edit = CURSOR_ONLY;
    }
    move_to(position);
}
#else
#define move_cursor move_to
#endif

static void popup(const char* title, const char* message, const char* keys, unsigned char input)
{
    memset(screen, 0, sizeof(screen));
    tui_dialog(title, message, keys, input);
}

static void show_help(void)
{
    static const char* const lines[] = {
        TXT_EDIT_HELP_OPEN,
        TXT_EDIT_HELP_DOC,
        TXT_EDIT_HELP_LINE,
        TXT_EDIT_HELP_PAGE,
        TXT_EDIT_HELP_MARK,
        TXT_EDIT_HELP_CLIP,
        TXT_EDIT_HELP_TAB,
        TXT_EDIT_HELP_SWAP
    };
    unsigned char row;

#ifdef DESKOS_BASIC_EDITOR
    krnl_tui_box(10, 5, 60, 14, BASIC_HELP_TITLE, TXT_RETURN_KEY);
#else
    krnl_tui_box(10, 5, 60, 13, TXT_EDIT_HELP_TITLE, TXT_RETURN_KEY);
#endif
    for (row = 0; row < sizeof(lines) / sizeof(lines[0]); ++row) {
        draw(11, row + 7, 58, KRNL_TUI_POPUP, lines[row]);
    }
#ifdef DESKOS_BASIC_EDITOR
    draw(11, 15, 58, KRNL_TUI_POPUP, COMPILE_HELP);
    draw(11, 16, 58, KRNL_TUI_POPUP, BASIC_FILE_HELP);
    screen[18][CACHE_VALID] = 0;
#endif
    memset(screen, 0, sizeof(screen));
    key();
}

static unsigned char discard(void)
{
    unsigned char answer;

    if (!dirty) {
        return 1;
    }
    popup(TXT_EDIT_UNSAVED, TXT_EDIT_DISCARD, TXT_YES_NO_KEYS, 0);
    answer = key();
    return answer == DESKOS_YES_LOWER || answer == DESKOS_YES_UPPER;
}

static unsigned char complete_name(char* name);

static unsigned char browse_name(char* name)
{
    KRNL_REQUEST.device = file_device;
    KRNL_REQUEST.style = CBM_T_SEQ;
    krnl_tui_pick_file();
    memset(screen, 0, sizeof(screen));
    if (KRNL_REQUEST.result != KRNL_PICK_SELECTED) {
        return 0;
    }
    if (!krnl_valid_filename((char*)KRNL_REQUEST.data)) {
        status = TXT_EDIT_BAD_NAME;
        return 0;
    }
    strcpy(name, (char*)KRNL_REQUEST.data);
#ifdef DESKOS_BASIC_EDITOR
    if (!strchr(name, '.') || !complete_name(name)) {
        status = TXT_EDIT_BAD_NAME;
        return 0;
    }
#endif
    render();
    return 2;
}

static unsigned char complete_name(char* name)
{
    if (!krnl_valid_filename(name)) return 0;
    if (!strchr(name, '.')) {
        if (strlen(name) + sizeof(SOURCE_EXT) - 1 > FILENAME_MAX) return 0;
        strcat(name, SOURCE_EXT);
    }
#ifdef DESKOS_BASIC_EDITOR
    return strcasecmp(strchr(name, '.'), SOURCE_EXT) == 0;
#else
    return 1;
#endif
}

static unsigned char ask_name(const char* title, char* name, const char* suggestion)
{
    unsigned char result;

    strcpy(name, suggestion);
    file_device = *name ? document_device : active_device;
    popup(title, TXT_EDIT_PICK_TIP, TXT_NAME_KEYS, 1);
    while ((result = file_name_input(name, &file_device)) != 0) {
        if (result == 2 || !*name) return browse_name(name);
        if (!strcmp(name, suggestion) || complete_name(name)) return 1;
        popup(title, TXT_EDIT_NAME_TIP, TXT_NAME_KEYS, 1);
    }
    return 0;
}

#ifdef DESKOS_BASIC_EDITOR
static unsigned char open_typed(const char* name, unsigned char write, unsigned char type)
#else
static unsigned char open_file(const char* name, unsigned char write)
#endif
{
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = file_device;
#ifdef DESKOS_BASIC_EDITOR
    KRNL_REQUEST.style = type;
#else
    KRNL_REQUEST.style = CBM_T_SEQ;
#endif
    call(write ? KRNL_DISK_WRITE_OPEN : KRNL_DISK_READ_OPEN);
    return KRNL_REQUEST.x;
}

#ifdef DESKOS_BASIC_EDITOR
static unsigned char open_file(const char* name, unsigned char write)
{
    return open_typed(name, write, CBM_T_SEQ);
}
#endif

static void start_progress(const char* name, unsigned char saving)
{
    memset(screen, 0, sizeof(screen));
    file_progress_start(name, saving);
}

static void load_document(const char* name, unsigned char allow_new)
{
    unsigned char count, i, value, last_cr = 0, failed = 0;
    unsigned char handle;

    start_progress(name, 0);
    handle = open_file(name, 0);

    if (!handle) {
        if (allow_new && KRNL_REQUEST.result == KRNL_DISK_NOT_FOUND) {
            strcpy(filename, name);
            document_device = file_device;
            status = TXT_EDIT_NEW;
        } else {
            status = TXT_EDIT_OPEN_FAILED;
        }
        return;
    }
    head = top = 0;
    tail = CAPACITY;
    do {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        call(KRNL_DISK_READ);
        count = KRNL_REQUEST.result;
        if (count == KRNL_DISK_ERROR) {
            failed = 1;
            break;
        }
        for (i = 0; i < count; ++i) {
            value = KRNL_REQUEST.data[i];
            if (!(last_cr && value == 10)) {
                if (head == CAPACITY) {
                    failed = 1;
                    break;
                }
                document[head++] = value == 10 ? CH_ENTER : value;
            }
            last_cr = value == CH_ENTER;
        }
        if (count && !failed) file_progress_tick();
    } while (count && !failed);
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    call(KRNL_DISK_CLOSE);
    move_to(0);
    failed |= KRNL_REQUEST.result != 0;
    dirty = failed;
    if (failed) {
        filename[0] = 0;
        status = TXT_EDIT_PARTIAL_READ;
    } else {
        strcpy(filename, name);
        document_device = file_device;
        status = TXT_EDIT_OPENED;
    }
}

static void read_document(void)
{
    char name[FILENAME_MAX + 1];

    if (discard() && ask_name(TXT_EDIT_OPEN, name, "")) {
        load_document(name, 0);
    }
}

static unsigned char disk_command(const char* command, const char* name,
                                  const char* old_name)
{
    char* request = (char*)KRNL_REQUEST.data;

    strcpy(request, command);
    strcat(request, name);
    if (old_name) {
        strcat(request, "=0:");
        strcat(request, old_name);
    }
    KRNL_REQUEST.device = file_device;
    call(KRNL_DISK_COMMAND);
    return KRNL_REQUEST.result;
}

static unsigned char confirm_replace(void)
{
    unsigned char answer;
    popup(TXT_EDIT_REPLACE, TXT_EDIT_REPLACE_ASK, TXT_YES_NO_KEYS, 0);
    answer = key();
    return answer == DESKOS_YES_LOWER || answer == DESKOS_YES_UPPER;
}

#ifdef DESKOS_BASIC_EDITOR
static unsigned char publish(const char* name, unsigned char replace,
                             const unsigned char* bytes, unsigned int size)
{
    unsigned char handle, count, failed = 0, backed_up = 0, result;
    unsigned int offset = 0;
    const char* temporary = bytes ? COMPILE_TEMP : SAVE_TEMP;
    const char* backup = bytes ? COMPILE_BACKUP : SAVE_BACKUP;
#else
static void save_document(unsigned char save_as)
{
    char name[FILENAME_MAX + 1];
    unsigned char handle, count, failed = 0, backed_up = 0, result, replace;
    unsigned int offset = 0;

    result = ask_name(save_as ? TXT_EDIT_SAVE_AS : TXT_EDIT_SAVE, name, filename);
    if (!result) return;
    replace = file_device == document_device && strcmp(name, filename) == 0;
    if (result == 2 && !replace) {
        if (!confirm_replace()) return;
        replace = 1;
    }
#define temporary SAVE_TEMP
#define backup SAVE_BACKUP
#endif
#ifdef DESKOS_BASIC_EDITOR
    start_progress(name, bytes ? 3 : 1);
#define SAVE_FAILURE return 0
    if (strcmp(name, temporary) == 0 || strcmp(name, backup) == 0 ||
        !(handle = open_typed(temporary, 1, bytes ? CBM_T_PRG : CBM_T_SEQ))) {
#else
    start_progress(name, 1);
#define SAVE_FAILURE return
    if (strcmp(name, temporary) == 0 || strcmp(name, backup) == 0 ||
        !(handle = open_file(temporary, 1))) {
#endif
        status = TXT_EDIT_TEMP_FAILED;
        SAVE_FAILURE;
    }
#ifdef DESKOS_BASIC_EDITOR
    while (offset < size) {
        count = 0;
        while (count < KRNL_BUFFER_SIZE && offset < size) {
            KRNL_REQUEST.data[count++] = bytes ? bytes[offset] : byte_at(offset);
            ++offset;
        }
#else
    while (offset < length()) {
        count = 0;
        while (count < KRNL_BUFFER_SIZE && offset < length()) {
            KRNL_REQUEST.data[count++] = byte_at(offset++);
        }
#endif
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = count;
        call(KRNL_DISK_WRITE);
        if (KRNL_REQUEST.result) {
            failed = 1;
            break;
        }
        file_progress_tick();
    }
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = failed;
    call(KRNL_DISK_CLOSE);
    if (failed || KRNL_REQUEST.result) {
        disk_command("s0:", temporary, 0);
        status = TXT_EDIT_WRITE_FAILED;
        SAVE_FAILURE;
    }
    if (replace) {
        result = disk_command("r0:", backup, name);
        backed_up = result == 0;
        if (!backed_up && result != 62) {
            disk_command("s0:", temporary, 0);
            status = TXT_EDIT_BACKUP_FAILED;
            SAVE_FAILURE;
        }
    }
    if (disk_command("r0:", name, temporary)) {
        if (backed_up && disk_command("r0:", name, backup)) {
            status = TXT_EDIT_RECOVER;
            SAVE_FAILURE;
        }
        disk_command("s0:", temporary, 0);
        status = TXT_EDIT_SAVE_FAILED;
        SAVE_FAILURE;
    }
#ifndef DESKOS_BASIC_EDITOR
    strcpy(filename, name);
    document_device = file_device;
    dirty = 0;
#endif
    result = backed_up ? disk_command("s0:", backup, 0) : 0;
    status = result > 1 ? TXT_EDIT_BACKUP_REMAINS : TXT_EDIT_SAVED;
#ifdef DESKOS_BASIC_EDITOR
    return result > 1 ? 2 : 1;
#else
#undef temporary
#undef backup
#endif
#undef SAVE_FAILURE
}

#ifdef DESKOS_BASIC_EDITOR
static void save_document(unsigned char save_as)
{
    char name[FILENAME_MAX + 1];
    unsigned char result, replace;
    result = ask_name(save_as ? TXT_EDIT_SAVE_AS : TXT_EDIT_SAVE, name, filename);
    if (!result) return;
    replace = file_device == document_device && strcmp(name, filename) == 0;
    if (result == 2 && !replace) {
        if (!confirm_replace()) return;
        replace = 1;
    }
    if (!publish(name, replace, 0, length())) return;
    strcpy(filename, name);
    document_device = file_device;
    dirty = 0;
}

static unsigned int compile_buffer(void (*progress)(void))
{
    unsigned int size = basic_compile(byte_at, length(), compiled, progress);
    screen[STATUS_ROW][CACHE_VALID] = 0;
    if (!size) {
        strcpy(compile_status, COMPILE_ERROR);
        utoa(basic_error_line, compile_status + strlen(compile_status), 10);
        status = compile_status;
    }
    return size;
}

static void compile_notice(void)
{
    render();
    popup(" BASIC", status, TXT_RETURN_KEY, 0);
    key();
}

static void show_compile_error(void)
{
    compile_notice();
    selection = NO_SELECTION;
    move_to(basic_error_offset);
}

static void compile_document(unsigned char execute)
{
    unsigned int size;
    unsigned char handle, published;
    char name[FILENAME_MAX + 1];
    if (!*filename || !strchr(filename, '.')) {
        status = COMPILE_NAME;
        compile_notice();
        return;
    }
    start_progress(filename, 2);
    size = compile_buffer(file_progress_tick);
    if (!size) {
        show_compile_error();
        return;
    }
    strcpy(name, filename);
    strcpy(strchr(name, '.'), ".prg");
    file_device = document_device;
    handle = open_typed(name, 0, CBM_T_PRG);
    if (handle) {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = 0;
        call(KRNL_DISK_CLOSE);
    }
    published = publish(name, handle != 0, compiled, size);
    if (published == 1) {
        strcpy(compile_status, COMPILE_DONE);
        strcat(compile_status, name);
        status = compile_status;
    }
    if (execute && published == 1) {
        basic_vm_run(compiled, size);
        memset(screen, 0, sizeof(screen));
    } else {
        compile_notice();
    }
}
#endif

static unsigned char menu(void)
{
    static const unsigned char definition[] =
#ifdef DESKOS_BASIC_EDITOR
        "\x03\x05\x04" TXT_EDIT_MENU_FILE
        "\x0b\x0d" NAV_MENU TXT_EDIT_MENU_PAGES TXT_EDIT_MENU_EDIT
        "\x11\x02" COMPILE_MENU RUN_MENU;
#else
        "\x02\x05\x04" TXT_EDIT_MENU_FILE
        "\x0b\x09" TXT_EDIT_MENU_PAGES TXT_EDIT_MENU_EDIT;
#endif
    static const unsigned char actions[] = {
        0,
        MENU_NEW, CH_F1, CH_F3, MENU_SAVE_AS,
#ifdef DESKOS_BASIC_EDITOR
        CH_F6, CH_F8, CH_F2, CH_F4,
#endif
        KEY_PAGE_UP, KEY_PAGE_DOWN,
        0, CH_F5, KEY_COPY, KEY_CUT, KEY_PASTE, 0, CH_DEL,
#ifdef DESKOS_BASIC_EDITOR
        KEY_COMPILE, KEY_RUN,
#endif
        MENU_HELP
    };
    KRNL_REQUEST.y = 1;
    KRNL_REQUEST.style = 22;
    tui_menu(definition, sizeof(definition) - 1, EDIT_BAR);
    memset(screen, 0, sizeof(screen));
    return KRNL_REQUEST.result < sizeof(actions) ? actions[KRNL_REQUEST.result] : 0;
}

int main(void)
{
    unsigned char value;
    char name[FILENAME_MAX + 1];

    call(KRNL_ARGS);
    active_device = document_device = file_device = KRNL_REQUEST.y;
    if (KRNL_REQUEST.data[0]) {
        status = TXT_EDIT_BAD_NAME;
        if (krnl_valid_filename((const char*)KRNL_REQUEST.data)) {
            strcpy(name, (const char*)KRNL_REQUEST.data);
            if (complete_name(name)) load_document(name, 1);
        }
    }
    call(KRNL_DESKTOP_QUERY);
    if (KRNL_REQUEST.count & KRNL_CAP_WINDOWS) {
        /* Normal size includes two border cells on each axis. */
        KRNL_REQUEST.x = 70 - 2;
        KRNL_REQUEST.y = 18 - 2;
        KRNL_REQUEST.style = KRNL_WIN_RESIZABLE | KRNL_WIN_ADAPTIVE;
        KRNL_REQUEST.data[0] = 28;
        KRNL_REQUEST.data[1] = 6;
        KRNL_REQUEST.data[2] = KRNL_VIEW_WIDTH;
        KRNL_REQUEST.data[3] = KRNL_VIEW_HEIGHT;
        call(KRNL_WINDOW_SET);
    }
    for (;;) {
        render();
        call(KRNL_WINDOW_KEY);
        value = KRNL_REQUEST.result;
        fast_edit = 0;
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) {
            memset(screen, 0, sizeof(screen));
            continue;
        }
        if (KRNL_REQUEST.count == KRNL_WINDOW_CLOSE) {
            if (discard()) return 0;
            continue;
        }
        if (value == CH_F7) {
            value = menu();
            if (value == MENU_HELP) {
                show_help();
                continue;
            }
            if (value == MENU_SAVE_AS) {
                save_document(1);
                continue;
            }
            if (value == MENU_NEW) {
                if (discard()) {
                    head = top = 0;
                    tail = CAPACITY;
                    selection = NO_SELECTION;
                    filename[0] = 0;
                    dirty = 0;
                    status = TXT_EDIT_NEW;
                }
                continue;
            }
        }
        switch (value) {
#ifdef DESKOS_BASIC_EDITOR
            case KEY_COMPILE: compile_document(0); break;
            case KEY_RUN: compile_document(1); break;
#endif
            case CH_F1: case 15: selection = NO_SELECTION; read_document(); break;
            case CH_HOME: case CH_F2: move_to(0); break;
            case CH_F3: save_document(0); break;
            case CH_F4: move_to(length()); break;
            case CH_F5:
                selection = selection == NO_SELECTION ? head : NO_SELECTION;
                break;
            case CH_F6: move_cursor(edit_row); break;
            case CH_F8:
                move_cursor(edit_end - (edit_end < length() && byte_at(edit_end) != CH_ENTER));
                break;
            case KEY_PAGE_UP: page(0); break;
            case KEY_PAGE_DOWN: page(1); break;
            case HELP_KEY: show_help(); break;
            case KEY_COPY: copy_selection(0); break;
            case KEY_CUT: copy_selection(1); break;
            case KEY_PASTE: paste(); break;
            case CH_ESC: selection = NO_SELECTION; break;
            case 9:
                if (tail - head >= 4) {
#ifdef DESKOS_BASIC_EDITOR
                    fast_edit = selection == NO_SELECTION && screen[edit_y][CACHE_VALID] &&
                                edit_end - edit_row < COLUMNS - 4;
                    if (fast_edit) edit_end += 4;
#endif
                    memset(document + head, ' ', 4);
                    head += 4;
                    selection = NO_SELECTION;
                    dirty = 1;
                } else {
                    status = TXT_EDIT_TAB_FULL;
                }
                break;
            case CH_CURS_LEFT: if (head) move_cursor(head - 1); break;
            case CH_CURS_RIGHT: if (tail < CAPACITY) move_cursor(head + 1); break;
            case CH_CURS_UP: vertical(0); break;
            case CH_CURS_DOWN: vertical(1); break;
            case CH_DEL:
                if (head) {
                    fast_edit = selection == NO_SELECTION &&
                                    screen[DOCUMENT_TOP][CACHE_VALID] &&
                                head > edit_row && edit_end - edit_row < COLUMNS;
#ifdef DESKOS_BASIC_EDITOR
                    if (fast_edit) --edit_end;
#endif
                    --head;
                    selection = NO_SELECTION;
                    dirty = 1;
                }
                break;
            default:
                if (value == CH_ENTER || value == 10 || printable(value)) {
                    if (head < tail) {
                        fast_edit = selection == NO_SELECTION &&
                                    screen[DOCUMENT_TOP][CACHE_VALID] &&
                                    value != CH_ENTER && value != 10 &&
                                    edit_end - edit_row < COLUMNS - 1;
#ifdef DESKOS_BASIC_EDITOR
                        if (fast_edit) ++edit_end;
#endif
                        document[head++] = value == 10 ? CH_ENTER : value;
                        selection = NO_SELECTION;
                        dirty = 1;
                    } else {
                        status = TXT_EDIT_FULL;
                    }
                }
                break;
        }
    }
}
