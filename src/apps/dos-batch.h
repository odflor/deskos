#ifndef DESKOS_DOS_BATCH_H
#define DESKOS_DOS_BATCH_H

/* Batch state belongs to the suspended interpreter instance. */
static struct deskosk_batch_frame batch, frames[KRNL_BATCH_DEPTH];
static unsigned char batch_active, depth;

static unsigned char batch_state(unsigned char operation)
{
    if (operation == KRNL_BATCH_CLEAR) depth = 0;
    else if (operation == KRNL_BATCH_POP) {
        if (depth) --depth;
    } else {
        if (operation == KRNL_BATCH_PUSH) {
            if (depth >= KRNL_BATCH_DEPTH) return 0;
            ++depth;
        }
        if (!depth) return 0;
        if (operation == KRNL_BATCH_GET) batch = frames[depth - 1];
        else frames[depth - 1] = batch;
        return 1;
    }
    return 0;
}

typedef struct {
    unsigned int position;
    unsigned char handle, index, count;
} BatchReader;

static unsigned char batch_open(unsigned char device, const char* name)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = CBM_T_SEQ;
    call(KRNL_DISK_READ_OPEN);
    return KRNL_REQUEST.x;
}

static void batch_close(unsigned char handle)
{
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    call(KRNL_DISK_CLOSE);
}

static unsigned char batch_read(unsigned char handle, unsigned char count)
{
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = count;
    call(KRNL_DISK_READ);
    return KRNL_REQUEST.result;
}

/* The channel is closed before any command runs. This leaves both disk
 * channels available and allows a Bank 1 program to suspend normally. */
static unsigned char batch_seek(BatchReader* reader, unsigned int position)
{
    unsigned char count;

    reader->handle = batch_open(batch.device, batch.name);
    if (!reader->handle) return 0;
    reader->index = reader->count = 0;
    reader->position = position;
    while (position) {
        count = position > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : position;
        if (batch_read(reader->handle, count) != count) {
            batch_close(reader->handle);
            return 0;
        }
        position -= count;
    }
    return 1;
}

/* Returns 1 for a line, 0 at EOF, 2 for a read error or oversized line. */
static unsigned char batch_line(BatchReader* reader, char* line)
{
    unsigned char length = 0, ch;

    for (;;) {
        if (reader->index == reader->count) {
            reader->count = batch_read(reader->handle, KRNL_BUFFER_SIZE);
            if (reader->count == KRNL_DISK_ERROR) return 2;
            if (!reader->count) break;
            reader->index = 0;
        }
        ch = KRNL_REQUEST.data[reader->index++];
        if (ch == 26) {
            /* Return the preceding text once. The next read sees Ctrl+Z. */
            --reader->index;
            break;
        }
        if (reader->position == 0xffffu) return 2;
        ++reader->position;
        if (ch == 13 || ch == 10) {
            line[length] = 0;
            return 1;
        }
        if (!ch || length == CMDLINE_SIZE - 1) return 2;
        /* ASCII lowercase in imported BAT files has no native letter code. */
        if (ch >= 0x61 && ch <= 0x7a) ch -= 0x20;
        line[length++] = ch;
    }
    line[length] = 0;
    return length != 0;
}

static unsigned char batch_next(void)
{
    BatchReader reader;
    unsigned char status;

    while (batch_state(KRNL_BATCH_GET)) {
        status = 2;
        if (batch_seek(&reader, batch.position)) {
            status = batch_line(&reader, command_line);
            batch_close(reader.handle);
        }
        if (status == 1) {
            batch.position = reader.position;
            batch_state(KRNL_BATCH_PUT);
            return 1;
        }
        if (status == 2) cputs(TXT_BATCH_READ);
        batch_state(KRNL_BATCH_POP);
    }
    return 0;
}

static void batch_goto(char* label)
{
    BatchReader reader;
    char line[CMDLINE_SIZE], *text;
    unsigned char found = 0;

    trim_right(label);
    uppercase(label);
    if (*label && batch_seek(&reader, 0)) {
        while (batch_line(&reader, line) == 1) {
            text = line;
            trim_left(&text);
            if (*text++ != ':') continue;
            trim_left(&text);
            trim_right(text);
            uppercase(text);
            if (!strcmp(label, text)) {
                found = 1;
                break;
            }
        }
        batch_close(reader.handle);
    }
    if (found) {
        batch.position = reader.position;
        batch_state(KRNL_BATCH_PUT);
    } else {
        cputs(TXT_BATCH_LABEL);
        batch_state(KRNL_BATCH_POP);
    }
}

static unsigned char batch_start(const char* name, const char* args, unsigned char nested)
{
    Path path;
    char filename[17], *extension;
    unsigned char handle, length;

    if (!dos_path(name, current_drive, 0, &path) || dos_wild(path.name)) return 0;
    length = strlen(path.name);
    strcpy(filename, path.name);
    extension = strchr(filename, '.');
    if (extension) {
        uppercase(extension);
        if (strcmp(extension, ".BAT")) return 0;
        strcpy(extension, ".bat");
    } else {
        if (length > 12) return 0;
        strcpy(filename + length, ".bat");
    }
    handle = batch_open(path.device, filename);
    if (!handle) return 0;
    batch_close(handle);
    batch.position = 0;
    batch.device = path.device;
    if (!batch_active) batch.echo = 1;
    batch.shift = 0;
    strcpy(batch.name, filename);
    strcpy(batch.arguments, args);
    if (!batch_state(batch_active && !nested ? KRNL_BATCH_PUT : KRNL_BATCH_PUSH))
        cputs(TXT_BATCH_DEPTH);
    return 1;
}

static unsigned char batch_expand(char* output, const char* input)
{
    const char* parameter;
    unsigned char index, length = 0, size;

    while (*input) {
        parameter = input++;
        size = 1;
        if (*parameter == '%') {
            if (*input >= '0' && *input <= '9') {
                index = *input++ - '0' + batch.shift;
                parameter = batch.name;
                if (index) {
                    parameter = batch.arguments;
                    while (index--) {
                        while (*parameter == ' ' || *parameter == '\t') ++parameter;
                        if (index) parameter += strcspn(parameter, " \t");
                    }
                    size = strcspn(parameter, " \t");
                } else size = strlen(parameter);
            } else if (*input == '%') ++input;
        }
        if (size >= CMDLINE_SIZE - length) return 0;
        memcpy(output + length, parameter, size);
        length += size;
    }
    output[length] = 0;
    return 1;
}

static void execute_command(char* command);

static void batch_if(char* args)
{
    char* word = next_word(&args);
    char* value;
    char* end;
    long level;
    Path path;
    unsigned char matched, invert = 0;

    if (!stricmp(word, "NOT")) {
        invert = 1;
        word = next_word(&args);
    }
    if (!stricmp(word, "ERRORLEVEL")) {
        value = next_word(&args);
        level = strtol(value, &end, 10);
        if (end == value || *end || level < 0 || level > 32767) goto invalid;
        matched = last_exit_code >= level;
    } else if (!stricmp(word, "EXIST")) {
        value = next_word(&args);
        if (!dos_path(value, current_drive, 0, &path)) goto invalid;
        matched = collect_matches(&path) && match_count;
    } else {
        value = strstr(word, "==");
        if (!value) goto invalid;
        *value = 0;
        matched = !strcmp(word, value + 2);
    }
    trim_left(&args);
    if (!*args) goto invalid;
    if (matched != invert) execute_command(args);
    return;

invalid:
    cputs(TXT_BATCH_IF);
}

#endif
