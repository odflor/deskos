#include "../locale/locale.h"
#include <cbm.h>
#include <conio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "../kernel/deskosk-memory.h"
#include "dos-path.h"
#include "../runtime/deskos-branding.h"

#define CMDLINE_SIZE DESKOS_SHELL_HISTORY_SIZE
#define REU_DRIVE 0

static unsigned char current_drive, volume_slots, volume_mounted;
static char command_line[CMDLINE_SIZE];
static int last_exit_code;
static void (*const service)(void) = (void (*)(void))0x0E00;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    service();
}

#define DOS_SHELL_MATCH_SCRATCH
#include "dos-directory.h"

static void write_text(const char* text, unsigned char raw)
{
    KRNL_REQUEST.count = strlen(text);
    memcpy(KRNL_REQUEST.data, text, KRNL_REQUEST.count);
    KRNL_REQUEST.style = raw;
    call(KRNL_CONSOLE_WRITE);
}

static void put_char(char character)
{
    KRNL_REQUEST.count = 1;
    KRNL_REQUEST.data[0] = character;
    KRNL_REQUEST.style = 0;
    call(KRNL_CONSOLE_WRITE);
}

static unsigned char read_key(void)
{
    call(KRNL_KEY_READ);
    return KRNL_REQUEST.result;
}

#define cputs(text) write_text(text, 0)
#define cputc put_char
#define cgetc read_key

static void cursor_state(unsigned char enabled)
{
    KRNL_REQUEST.style = 2;
    KRNL_REQUEST.x = enabled;
    call(KRNL_CONSOLE_POSITION);
}

static void position(unsigned char x, unsigned char y)
{
    KRNL_REQUEST.x = x;
    KRNL_REQUEST.y = y;
    KRNL_REQUEST.style = 1;
    call(KRNL_CONSOLE_POSITION);
}

static char letter_for(unsigned char device)
{
    return device ? (char)('A' + (device - 8)) : 'M';
}

static void print_unsigned(unsigned long value, unsigned char width, char pad)
{
    char digits[11];
    unsigned char length;

    ultoa(value, digits, 10);
    length = strlen(digits);
    while (length < width) {
        cputc(pad);
        ++length;
    }
    cputs(digits);
}

static void print_drive(void)
{
    cputc(letter_for(current_drive));
    cputc(':');
}

static void show_version(void)
{
    static const char* const details[] = {
        "DESK-OS " DESKOS_VERSION,
        "---------------",
        TXT_VER_HOST,
        "CPU: MOS 8502 @ 2 MHz",
        TXT_VER_VIDEO,
        "M: ",
        TXT_VER_DRIVE
    };
    unsigned char row, column, vram, reu;
    const char* pixels;

    call(KRNL_SHELL_STATE);
    vram = KRNL_REQUEST.data[2];
    call(KRNL_REU_STATUS);
    reu = KRNL_REQUEST.result;
    cputs("\r\n");
    for (row = 0; row < sizeof(details) / sizeof(details[0]); ++row) {
        KRNL_REQUEST.style = 0;
        call(KRNL_CONSOLE_POSITION);
        KRNL_REQUEST.x = 0;
        KRNL_REQUEST.count = DESKOS_LOGO_WIDTH;
        KRNL_REQUEST.style = KRNL_TUI_ACCENT;
        pixels = deskos_logo[row];
        for (column = 0; column < DESKOS_LOGO_WIDTH; ++column) {
            KRNL_REQUEST.data[column] = *pixels == '#' ? DESKOS_LOGO_PIXEL : ' ';
            if (*pixels) ++pixels;
        }
        call(KRNL_CONSOLE_DRAW);
        cputs("   ");
        cputs(details[row]);
        if (row == 4) {
            print_unsigned(vram, 0, ' ');
            cputs(" KiB VRAM");
        } else if (row == 5) {
            if (!reu) cputs(TXT_VER_NO_REU);
            else {
                print_unsigned(reu == KRNL_REU_16MIB ? 16384u : (unsigned int)reu << 6, 0, ' ');
                cputs(" KiB");
            }
        } else if (row == 6) {
            print_drive();
        }
        cputs("\r\n");
    }
    KRNL_REQUEST.style = 0;
    call(KRNL_CONSOLE_POSITION);
    for (column = 0; column < sizeof(deskos_colors); ++column) {
        KRNL_REQUEST.x = DESKOS_LOGO_WIDTH + 3 + column * 3;
        KRNL_REQUEST.count = 3;
        KRNL_REQUEST.data[0] = 0;
        KRNL_REQUEST.style = deskos_colors[column] | 0x80;
        call(KRNL_CONSOLE_DRAW);
    }
    /* A zero-width span restores the console color without drawing a cell. */
    KRNL_REQUEST.x = 0;
    KRNL_REQUEST.count = 0;
    KRNL_REQUEST.style = KRNL_TUI_TEXT;
    call(KRNL_CONSOLE_DRAW);
    cputs("\r\n\r\n");
}

static void uppercase(char* text)
{
    while (*text) {
        if (*text >= 'a' && *text <= 'z') {
            *text = (char)(*text - ('a' - 'A'));
        }
        ++text;
    }
}

static void trim_left(char** text)
{
    while (**text == ' ' || **text == '\t') {
        ++(*text);
    }
}

static void trim_right(char* text)
{
    unsigned int length = (unsigned int)strlen(text);

    while (length > 0 &&
           (text[length - 1] == ' ' || text[length - 1] == '\t')) {
        text[--length] = '\0';
    }
}

static const char* file_type(unsigned char type)
{
    switch (type) {
        case KRNL_SWAP_TYPE: return "SWP";
        case CBM_T_PRG: return "PRG";
        case CBM_T_SEQ: return "SEQ";
        case CBM_T_USR: return "USR";
        case CBM_T_REL: return "REL";
        case CBM_T_DIR: return "DIR";
        case CBM_T_HEADER: return "HDR";
        default: return "???";
    }
}

static void directory_error(unsigned char error, const char* action)
{
    cputs(TXT_ERROR_PREFIX);
    print_unsigned(error, 0, ' ');
    cputs(TXT_ERROR_ACTION);
    cputs(action);
    cputs(TXT_ERROR_DRIVE);
    print_drive();
    cputs(".\r\n");
}

static void print_kib(unsigned long whole, unsigned int fraction,
                      unsigned char width, unsigned char parentheses)
{
    char digits[11];
    unsigned char length;

    if (fraction == 100) {
        ++whole;
        fraction = 0;
    }
    ultoa(whole, digits, 10);
    length = strlen(digits) + 3 + (parentheses ? 2 : 0);
    while (length++ < width) cputc(' ');
    if (parentheses) cputc('(');
    cputs(digits);
    cputc('.');
    print_unsigned(fraction, 2, '0');
    if (parentheses) cputc(')');
}

static void print_block_size(unsigned long blocks, unsigned char width)
{
    /* 254 bytes of file data per block. Split blocks * 127 / 512
       so the intermediate products fit in a 16-bit unsigned int. */
    unsigned int remainder = ((unsigned int)blocks & 511) * 127;
    unsigned long whole = (blocks >> 9) * 127 + (remainder >> 9);
    unsigned int fraction = ((remainder & 511) * 100 + 256) >> 9;

    if (width) {
        print_kib(whole, fraction, width, 1);
    } else {
        cputs(" (");
        print_kib(whole, fraction, 0, 0);
        cputs(" KiB)");
    }
}


static void show_directory(const Path* path, unsigned char bare,
                           unsigned char paged, unsigned char wide)
{
    unsigned char result, type, used = 0, rows = 0, column = 0, padding;
    unsigned char device = path->device;
    unsigned int size, free_blocks;
    unsigned long used_blocks = 0;
    char name[17];

    if (!bare && device) {
        cputs(TXT_DIR_IEC);
        cputc(letter_for(device));
        cputs(":\r\n");
    } else if (!bare) {
        cputs(TXT_DIR_M);
    }
    KRNL_REQUEST.y = device;
    call(KRNL_DIR_OPEN);
    result = KRNL_REQUEST.result;
    if (result) {
        directory_error(result, "DIR");
        return;
    }

    if (!bare && device) {
        /* The header is already in the mailbox, including PETSCII controls. */
        KRNL_REQUEST.style = 1;
        call(KRNL_CONSOLE_WRITE);
        cputs("\r\n\r\n");
    }
    if (!bare && !wide) cputs(TXT_DIR_HEADINGS);
    for (;;) {
        call(KRNL_DIR_NEXT);
        result = KRNL_REQUEST.result;
        type = KRNL_REQUEST.style;
        size = KRNL_REQUEST.data[17] | ((unsigned int)KRNL_REQUEST.data[18] << 8);
        if (result) break;
        memcpy(name, KRNL_REQUEST.data, sizeof(name));
        if (*path->name && !dos_match(path->name, name)) continue;
        if (paged && rows == 17 && !column) {
            cputs(TXT_DIR_NEXT_PAGE);
            if (cgetc() == CH_ESC) {
                cputs("\r\n");
                call(KRNL_DIR_CLOSE);
                return;
            }
            cputs("\r\n");
            rows = 0;
        }
        if (!wide || !column) ++rows;
        ++used;
        if (bare) {
            write_text(name, 1);
            cputs("\r\n");
            continue;
        }
        if (wide) {
            if (device) used_blocks += size;
            write_text(name, 1);
            if (++column == 4) {
                cputs("\r\n");
                column = 0;
            } else {
                for (padding = strlen(name); padding < 19; ++padding) cputc(' ');
            }
            continue;
        }
        if (device) {
            used_blocks += size;
            print_unsigned(size, 6, ' ');
            cputc(' ');
            print_block_size(size, 10);
        } else {
            print_unsigned((size >> 9) + ((size & 511) != 0), 6, ' ');
            cputc(' ');
            print_kib(size >> 10, ((size & 1023) * 25 + 128) >> 8, 10, 1);
        }
        cputs("  ");
        cputs(file_type(type));
        cputs("   \"");
        write_text(name, device != 0);
        cputs("\"\r\n");
    }
    free_blocks = KRNL_REQUEST.data[19] | ((unsigned int)KRNL_REQUEST.data[20] << 8);
    call(KRNL_DIR_CLOSE);
    if (column) cputs("\r\n");
    if (result != KRNL_DIR_END) {
        cputs(TXT_DIR_INCOMPLETE);
    } else if (!used && *path->name) {
        cputs(TXT_FILE_NOT_FOUND);
    } else if (bare) {
        return;
    } else if (device) {
        cputs("\r\n");
        print_unsigned(used_blocks, 0, ' ');
        cputs(TXT_BLOCKS_USED);
        print_block_size(used_blocks, 0);
        cputs("\r\n");
        print_unsigned(size, 0, ' ');
        cputs(TXT_BLOCKS_FREE);
        print_block_size(size, 0);
        cputs("\r\n");
    } else {
        if (used) cputs("\r\n");
        print_unsigned(size >> 1, 0, ' ');
        if (size & 1) cputs(".5");
        cputs(TXT_KIB_USED);
        free_blocks -= size;
        print_unsigned(free_blocks >> 1, 0, ' ');
        if (free_blocks & 1) cputs(".5");
        cputs(TXT_KIB_FREE);
    }
}

static void request_run(unsigned char device, const char* name,
                        const char* arguments, unsigned char flags)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    strcpy((char*)KRNL_REQUEST.data + KRNL_SHELL_ARGUMENT_OFFSET, arguments);
    KRNL_REQUEST.x = KRNL_SHELL_RUN;
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = flags;
    call(KRNL_SHELL_ACTION);
}

static void select_drive(unsigned char drive)
{
    KRNL_REQUEST.y = drive;
    call(KRNL_SHELL_DRIVE);
    current_drive = drive;
    cputs(TXT_ACTIVE_DRIVE);
    print_drive();
    cputs(TXT_DRIVE_DEVICE);
    print_unsigned(current_drive, 0, ' ');
    cputs(")\r\n");
}

static void prompt(void)
{
    cputs("DESK-OS ");
    print_drive();
    cputs("> ");
}

static unsigned char read_command(void)
{
    unsigned char length = 0, recalled, key, x, y, saved_x, saved_y;

    cursor_state(1);
    for (;;) {
        KRNL_REQUEST.style = 0;
        call(KRNL_CONSOLE_POSITION);
        saved_x = KRNL_REQUEST.x;
        saved_y = KRNL_REQUEST.y;
        call(KRNL_SHELL_KEY);
        key = KRNL_REQUEST.result;
        if (KRNL_REQUEST.count) {
            if (KRNL_REQUEST.count == 1) {
                if (length) {
                    position(saved_x >= length ? saved_x - length
                                               : KRNL_TUI_WIDTH + saved_x - length,
                             saved_y - (saved_x < length));
                    command_line[length] = 0;
                    cputs(command_line);
                }
                position(saved_x, saved_y);
                cursor_state(1);
                continue;
            }
            if (KRNL_REQUEST.count == 3) return 0;
            position(saved_x, saved_y);
            cputs("\r\n");
            cursor_state(0);
            KRNL_REQUEST.x = KRNL_SHELL_SESSIONS;
            call(KRNL_SHELL_ACTION);
            return 0;
        }
        if (key == 0x84) {
            strcpy(command_line, "HELP");
            length = 4;
            break;
        }
        if (key == CH_F3) {
            if (!deskos_shell_history[0]) continue;
            strcpy(command_line, deskos_shell_history);
            recalled = strlen(command_line);
            x = saved_x >= length ? saved_x - length : KRNL_TUI_WIDTH + saved_x - length;
            y = saved_y - (saved_x < length);
            if (recalled < length) {
                position(x, y);
                while (length--) cputc(' ');
            }
            position(x, y);
            cputs(command_line);
            length = recalled;
            continue;
        }
        if (key == CH_ENTER || key == 10) break;
        if (key == CH_DEL || key == '\b') {
            if (!length) continue;
            --length;
            KRNL_REQUEST.style = 0;
            call(KRNL_CONSOLE_POSITION);
            x = KRNL_REQUEST.x;
            y = KRNL_REQUEST.y;
            if (x) --x;
            else {
                x = KRNL_TUI_WIDTH - 1;
                --y;
            }
            position(x, y);
            cputc(' ');
            position(x, y);
        } else if (length < CMDLINE_SIZE - 1 && isprint(key)) {
            command_line[length++] = key;
            cputc(key);
        }
    }
    command_line[length] = 0;
    cputs("\r\n");
    cursor_state(0);
    return 1;
}

static void format_reu_volume(unsigned char force)
{
    unsigned char key;

    if (!volume_slots) {
        cputs(TXT_REU_REQUIRED);
        return;
    }
    if (volume_mounted && !force) {
        cputs(TXT_ALREADY_MOUNTED);
        return;
    }

    cputs(TXT_FORMAT_ASK);
    do {
        key = cgetc();
    } while (key != DESKOS_YES_LOWER && key != DESKOS_YES_UPPER && key != 'n' && key != 'N' && key != CH_ESC);
    cputs("\r\n");
    if (key != DESKOS_YES_LOWER && key != DESKOS_YES_UPPER) {
        cputs(TXT_FORMAT_CANCEL);
        return;
    }
    KRNL_REQUEST.style = force;
    call(KRNL_SHELL_FORMAT);
    volume_mounted = KRNL_REQUEST.result;
    cputs(volume_mounted ? TXT_FORMAT_DONE : TXT_FORMAT_FAILED);
}

static char* next_word(char** text)
{
    char* word;
    trim_left(text);
    word = *text;
    *text += strcspn(word, " \t");
    if (**text) *(*text)++ = 0;
    return word;
}

static void directory_command(char* args)
{
    Path path;
    const char* pattern = "";
    char* word;
    unsigned char bare = 0, paged = 0, wide = 0;

    while (*(word = next_word(&args))) {
        if (!strcmp(word, "/b") || !strcmp(word, "/B")) bare = 1;
        else if (!strcmp(word, "/p") || !strcmp(word, "/P")) paged = 1;
        else if (!strcmp(word, "/w") || !strcmp(word, "/W")) wide = 1;
        else if (!*pattern) pattern = word;
        else goto usage;
    }
    if (dos_path(pattern, current_drive, 1, &path)) {
        show_directory(&path, bare, paged, wide && !bare);
        return;
    }
usage:
    cputs(TXT_DIR_USAGE);
}

static unsigned char confirm_delete(void)
{
    unsigned char key;
    cputs(TXT_CONFIRM_PROMPT);
    key = cgetc();
    cputs("\r\n");
    return key == DESKOS_YES_LOWER || key == DESKOS_YES_UPPER;
}

static void file_command(char* args, unsigned char rename)
{
    Path src, dst;
    char name[17], matched[17];
    char* source = 0;
    char* target = 0;
    char* word;
    unsigned char i, result, ask = 0;
    char* request = (char*)KRNL_REQUEST.data;

    while (*(word = next_word(&args))) {
        if (!rename && (!strcmp(word, "/p") || !strcmp(word, "/P"))) ask = 1;
        else if (!source) source = word;
        else if (rename && !target) target = word;
        else goto usage;
    }
    if (!source || !dos_path(source, current_drive, 0, &src) ||
        (rename && (!target || !dos_path(target, *target == '.' ? current_drive : src.device, 0, &dst) ||
                    src.device != dst.device))) goto usage;
    if (!collect_matches(&src) || !match_count) {
        cputs(TXT_FILE_NOT_FOUND);
        return;
    }
    if (rename && match_count > 1 && !dos_wild(dst.name)) {
        cputs(TXT_RENAME_PATTERN);
        return;
    }
    if (!rename && !ask && (!strcmp(src.name, "*") || !strcmp(src.name, "*.*"))) {
        cputs(TXT_DELETE_ALL);
        if (!confirm_delete()) return;
    }
    for (i = 0; i < match_count; ++i) {
        read_match(i, matched);
        if (rename) {
            if (!dos_destination(dst.name, matched, name)) {
                cputs(TXT_BAD_FILENAME);
                continue;
            }
            strcpy(request, "r0:");
            strcat(request, name);
            strcat(request, "=0:");
        } else {
            if (ask) {
                cputs(TXT_DELETE_FILE);
                write_text(matched, 1);
                cputs("?");
                if (!confirm_delete()) continue;
            }
            strcpy(request, "s0:");
        }
        strcat(request, matched);
        KRNL_REQUEST.device = src.device;
        call(KRNL_DISK_COMMAND);
        result = KRNL_REQUEST.result;
        if (!rename) {
            write_text(matched, 1);
            cputs(": ");
        }
        cputs(result == (rename ? 0 : 1) ? (rename ? TXT_RENAMED : TXT_DELETED)
                                         : TXT_DISK_ERROR);
    }
    return;

usage:
    cputs(rename ? TXT_RENAME_USAGE : TXT_DELETE_USAGE);
}

#include "dos-batch.h"

static void request_command(char* command, unsigned char flags, unsigned char nested)
{
    char* name = next_word(&command);
    Path path;

    trim_left(&command);
    if (!*name) {
        cputs(nested ? TXT_BATCH_CALL : TXT_RUN_USAGE);
    } else if (!batch_start(name, command, nested)) {
        if (nested) cputs(TXT_BATCH_CALL);
        else if (dos_path(name, current_drive, 0, &path))
            request_run(path.device, path.name, command, flags);
        else cputs(flags & KRNL_RUN_IMPLICIT ? TXT_BAD_COMMAND : TXT_BAD_NAME);
    }
}

static void execute_command(char* command)
{
    char command_upper[CMDLINE_SIZE];
    char* args;
    unsigned char key;

    trim_left(&command);
    trim_right(command);
    strcpy(command_upper, command);
    uppercase(command_upper);

    if (!*command || (batch_active && *command == ':') ||
        !strcmp(command_upper, "REM") || !strncmp(command_upper, "REM ", 4)) return;
    if (!strcmp(command_upper, "ECHO ON") || !strcmp(command_upper, "ECHO OFF")) {
        if (batch_active) {
            batch.echo = command_upper[6] == 'N';
            batch_state(KRNL_BATCH_PUT);
        }
    } else if (!strcmp(command_upper, "ECHO")) {
        cputs(!batch_active || batch.echo ? TXT_BATCH_ECHO_ON : TXT_BATCH_ECHO_OFF);
    } else if (!strncmp(command_upper, "ECHO ", 5) || !strcmp(command_upper, "ECHO.")) {
        if (command[4] == ' ') cputs(command + 5);
        cputs("\r\n");
    } else if (!strcmp(command_upper, "CALL") || !strncmp(command_upper, "CALL ", 5)) {
        request_command(command + 4, 0, 1);
    } else if (!strcmp(command_upper, "PAUSE")) {
        cputs(TXT_BATCH_PAUSE);
        key = cgetc();
        cputs("\r\n");
        if (batch_active && (key == CH_STOP || key == CH_ESC))
            batch_state(KRNL_BATCH_CLEAR);
    } else if (!strncmp(command_upper, "IF ", 3)) {
        batch_if(command + 3);
    } else if (batch_active && (!strcmp(command_upper, "GOTO") ||
                               !strncmp(command_upper, "GOTO ", 5))) {
        args = command + 4;
        trim_left(&args);
        batch_goto(args);
    } else if (batch_active && !strcmp(command_upper, "SHIFT")) {
        if (batch.shift < sizeof(batch.arguments)) ++batch.shift;
        batch_state(KRNL_BATCH_PUT);
    } else if (!strcmp(command_upper, "DIR") || !strncmp(command_upper, "DIR ", 4)) directory_command(command + 3);
    else if (!strcmp(command_upper, "RUN") || !strncmp(command_upper, "RUN ", 4)) {
        request_command(command + 3, 0, 0);
    } else if (!strcmp(command_upper, "RUN128") || !strncmp(command_upper, "RUN128 ", 7) ||
               !strcmp(command_upper, "RUN64") || !strncmp(command_upper, "RUN64 ", 6)) {
        args = command + (command_upper[3] == '6' ? 5 : 6);
        trim_left(&args);
        request_run(8, command_upper[3] == '6' ? "run64.cmd" : "run128.cmd", args, 0);
    } else if (!strcmp(command_upper, "HELP")) {
        request_run(8, "help.cmd", "", KRNL_RUN_QUIET_STATUS);
    } else if (!strcmp(command_upper, "STATUS")) {
        if (last_exit_code < 0) cputc('-');
        print_unsigned(last_exit_code < 0 ? -(long)last_exit_code : last_exit_code, 0, ' ');
        cputs("\r\n");
    } else if (!strcmp(command_upper, "CLS")) {
        call(KRNL_CONSOLE_CLEAR);
    } else if (!strcmp(command_upper, "VER")) {
        show_version();
    } else if (!strcmp(command_upper, "EXIT")) {
        KRNL_REQUEST.x = KRNL_SHELL_EXIT;
        call(KRNL_SHELL_ACTION);
    } else if (command_upper[0] >= 'A' && command_upper[0] <= 'D' &&
               command_upper[1] == ':' && !command_upper[2]) {
        select_drive(command_upper[0] - 'A' + 8);
    } else if (!strcmp(command_upper, "COPY") || !strncmp(command_upper, "COPY ", 5)) {
        request_run(8, "copy.cmd", command + 4, 0);
    } else if (!strcmp(command_upper, "DEL") || !strncmp(command_upper, "DEL ", 4)) {
        file_command(command + 3, 0);
    } else if (!strcmp(command_upper, "ERASE") || !strncmp(command_upper, "ERASE ", 6)) {
        file_command(command + 5, 0);
    } else if (!strcmp(command_upper, "REN") || !strncmp(command_upper, "REN ", 4) ||
               !strcmp(command_upper, "RENAME") || !strncmp(command_upper, "RENAME ", 7)) {
        file_command(command + (command_upper[3] == 'A' ? 6 : 3), 1);
    } else if (!strcmp(command_upper, "M:")) {
        if (volume_mounted) {
            KRNL_REQUEST.y = REU_DRIVE;
            call(KRNL_SHELL_DRIVE);
            cputs(TXT_ACTIVE_DRIVE_M);
        } else if (volume_slots) {
            cputs(TXT_M_UNFORMATTED);
        } else {
            call(KRNL_REU_STATUS);
            cputs(KRNL_REQUEST.result ? TXT_REU_TOO_SMALL
                                     : TXT_REU_ABSENT);
        }
    } else if (!strcmp(command_upper, "FORMAT M:")) format_reu_volume(0);
    else if (!strcmp(command_upper, "FORMAT M: /F")) format_reu_volume(1);
    else request_command(command, KRNL_RUN_IMPLICIT, 0);
}

void main(void)
{
    char expanded[CMDLINE_SIZE];
    char* command;
    unsigned char echo;

    call(KRNL_SHELL_STATE);
    current_drive = KRNL_REQUEST.y;
    volume_mounted = KRNL_REQUEST.result;
    volume_slots = KRNL_REQUEST.count;
    last_exit_code = (int)(KRNL_REQUEST.data[0] | ((unsigned int)KRNL_REQUEST.data[1] << 8));

    batch_active = batch_next();
    if (!batch_active) {
        prompt();
        if (read_command() && command_line[strspn(command_line, " \t")]) {
            strcpy(deskos_shell_history, command_line);
            execute_command(command_line);
        }
        return;
    }
    command = command_line;
    trim_left(&command);
    if (!*command || *command == ':') return;
    echo = batch.echo && *command != '@';
    if (*command == '@') ++command;
    if (!batch_expand(expanded, command)) {
        cputs(TXT_BATCH_READ);
        batch_state(KRNL_BATCH_POP);
        return;
    }
    if (echo) {
        prompt();
        cputs(expanded);
        cputs("\r\n");
    }
    execute_command(expanded);
}

