#include "../locale/locale.h"
#include <conio.h>
#include "../kernel/deskosk-abi.h"
#include "../kernel/deskosk-memory.h"

#define LAST_SCREEN_ROW 24

struct segment {
    const char* name;
    unsigned int start;
    unsigned int end;
    unsigned char is_free;
};

static const struct segment bank0[] = {
#include "deskos-memory.inc"
};

static const struct segment bank1[] = {
    { TXT_MEM_CMDP, CMDP_BANK1_START, CMDP_BANK1_END - 1, 0 }
};

static void put_address(unsigned int address)
{
    static const char digits[] = "0123456789ABCDEF";
    char text[6];
    unsigned char count;

    text[0] = '$';
    for (count = 1; count < 5; ++count) {
        text[count] = digits[address >> 12];
        address <<= 4;
    }
    text[5] = '\0';
    cputs(text);
}

static void put_size(unsigned int bytes)
{
    unsigned int hundredths = (bytes >> 10) * 100
                            + ((bytes & 1023) * 25 + 128) / 256;
    unsigned char whole = (unsigned char)(hundredths / 100);
    unsigned char fraction = (unsigned char)(hundredths % 100);
    char text[] = " 0.00";

    if (whole >= 10) {
        text[0] = '0' + whole / 10;
    }
    text[1] = '0' + whole % 10;
    text[3] = '0' + fraction / 10;
    text[4] = '0' + fraction % 10;
    cputs(text);
}

static unsigned char page_room(unsigned char lines)
{
    unsigned char key, row = wherey();

    if (row + lines <= LAST_SCREEN_ROW) return 1;
    cputsxy(0, row, TXT_MEM_MORE);
    do {
        KRNL_REQUEST.operation = KRNL_KEY_READ;
        ((void (*)(void))0x0E00)();
        key = KRNL_REQUEST.result;
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) {
            clrscr();
            cputs(TXT_MEM_MORE);
            row = 0;
        }
    } while (key != CH_ENTER && key != CH_ESC);
    if (key == CH_ESC) {
        cclearxy(0, row, sizeof(TXT_MEM_MORE) - 1);
        gotoxy(0, row);
        return 0;
    }
    clrscr();
    return 1;
}

static unsigned char show_bank(const char* title, const struct segment* segments,
                               unsigned char count, unsigned char separator)
{
    unsigned char index;
    unsigned int assigned = 0;
    unsigned int free = 0;

    if (!page_room(3 + separator)) return 0;
    if (separator) cputs("----------------------------------------\r\n");
    cputs(title);
    cputs(TXT_MEM_COLUMNS);
    for (index = 0; index < count; ++index) {
        unsigned int bytes = segments[index].end - segments[index].start + 1;

        if (wherey() == LAST_SCREEN_ROW) {
            if (!page_room(1)) return 0;
            cputs(title);
            cputs(TXT_MEM_COLUMNS);
        }
        if (segments[index].is_free) {
            free += bytes;
        } else {
            assigned += bytes;
        }
        put_address(segments[index].start);
        cputs("    ");
        put_address(segments[index].end);
        cputs("    ");
        put_size(bytes);
        cputs("    ");
        cputs(segments[index].name);
        cputs("\r\n");
    }
    if (!page_room(1)) return 0;
    cputs(TXT_MEM_ASSIGNED);
    put_size(assigned);
    cputs(TXT_MEM_FREE_TOTAL);
    put_size(free);
    cputs(" KiB\r\n");
    return 1;
}

int main(void)
{
    if (!show_bank(TXT_MEM_BANK0, bank0, sizeof(bank0) / sizeof(bank0[0]), 0))
        return 0;
    if (!page_room(1)) return 0;
    cputs(TXT_MEM_COLOR);
    if (!show_bank(TXT_MEM_BANK1, bank1, sizeof(bank1) / sizeof(bank1[0]), 1))
        return 0;
    if (!page_room(2)) return 0;
    cputs(TXT_MEM_COMMON);
    KRNL_REQUEST.operation = KRNL_REU_STATUS;
    ((void (*)(void))0x0E00)();
    if (KRNL_REQUEST.result > 1) {
        cprintf("%s: %u KiB\r\n",
                KRNL_REQUEST.style == KRNL_EXPANDED_GEO ? "GeoRAM/NeoRAM" : "REU",
                KRNL_REQUEST.result == KRNL_REU_16MIB ? 16384u :
                (unsigned int)KRNL_REQUEST.result << 6);
    } else {
        cputs(TXT_MEM_REU_ABSENT);
    }
    return 0;
}
