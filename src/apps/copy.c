#include "utility.h"
#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "dos-path.h"

static char args[KRNL_BUFFER_SIZE];

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

#include "dos-directory.h"

int main(void)
{
    static const char* const messages[] = {
        TXT_COPY_DONE, TXT_COPY_BAD_PATH, TXT_COPY_UNMOUNTED, TXT_COPY_MISSING,
        TXT_COPY_TYPE, TXT_COPY_DEST,
        TXT_COPY_ERROR, TXT_COPY_PARTIAL
    };
    Path src, dst;
    char* first;
    char* second;
    unsigned char result, active, i, failed = 0;
    char name[17];

    call(KRNL_ARGS);
    active = KRNL_REQUEST.y;
    strcpy(args, (const char*)KRNL_REQUEST.data);
    first = args + strspn(args, " \t");
    second = first + strcspn(first, " \t");
    if (*second) {
        *second++ = 0;
        second += strspn(second, " \t");
    }
    if (!dos_path(first, active, 0, &src) || !dos_path(second, active, 1, &dst)) goto usage;
    if (!collect_matches(&src) || !match_count) {
        utility_write(TXT_COPY_MISSING_LINE);
        return 1;
    }
    if (match_count > 1 && *dst.name && !dos_wild(dst.name)) goto usage;

    for (i = 0; i < match_count; ++i) {
        if (!dos_destination(dst.name, matches[i], name) ||
            (src.device == dst.device && !strcmp(name, matches[i]))) {
            result = KRNL_COPY_INVALID;
        } else {
            KRNL_REQUEST.x = src.device;
            KRNL_REQUEST.y = dst.device;
            strcpy((char*)KRNL_REQUEST.data, matches[i]);
            strcpy((char*)KRNL_REQUEST.data + KRNL_COPY_DESTINATION, name);
            KRNL_REQUEST.count = 1;
            call(KRNL_COPY);
            result = KRNL_REQUEST.count ? KRNL_COPY_UNSUPPORTED : KRNL_REQUEST.result;
        }
        if (match_count > 1) {
            utility_write(matches[i]);
            utility_write("  ");
        }
        utility_write(result >= KRNL_COPY_OK && result <= KRNL_COPY_PARTIAL
                 ? messages[result - KRNL_COPY_OK] : TXT_COPY_API_MISSING);
        utility_write("\r\n");
        if (result != KRNL_COPY_OK) failed = 1;
    }
    return failed;

usage:
    utility_write(TXT_COPY_USAGE);
    return 1;
}
