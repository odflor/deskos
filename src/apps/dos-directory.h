#ifndef DESKOS_DOS_DIRECTORY_H
#define DESKOS_DOS_DIRECTORY_H

/* The directory channel must be closed before a copy or mutation. */
#ifdef DOS_SHELL_MATCH_SCRATCH
static void read_match(unsigned char index, char* name)
{
    KRNL_REQUEST.x = index;
    KRNL_REQUEST.style = 0;
    call(KRNL_SHELL_MATCH);
    strcpy(name, (const char*)KRNL_REQUEST.data);
}
#else
static char matches[255][17];
#endif
static unsigned char match_count;

static unsigned char collect_matches(const Path* path)
{
    unsigned char result;

    KRNL_REQUEST.y = path->device;
    call(KRNL_DIR_OPEN);
    if (KRNL_REQUEST.result) return 0;
    match_count = 0;
    for (;;) {
        call(KRNL_DIR_NEXT);
        result = KRNL_REQUEST.result;
        if (result) break;
        if (!dos_match(path->name, (const char*)KRNL_REQUEST.data)) continue;
        if (match_count == 255) {
            result = KRNL_DISK_ERROR;
            break;
        }
#ifdef DOS_SHELL_MATCH_SCRATCH
        KRNL_REQUEST.x = match_count++;
        KRNL_REQUEST.style = 1;
        call(KRNL_SHELL_MATCH);
#else
        strcpy(matches[match_count++], (const char*)KRNL_REQUEST.data);
#endif
    }
    call(KRNL_DIR_CLOSE);
    return result == KRNL_DIR_END;
}

#endif
