#include "../lib/tui.h"
#include "../locale/locale.h"
#include <conio.h>
#include "../kernel/deskosk-abi.h"

#include "../locale/help-en.h"

static const char* const pages[] = {
    HELP_COMMANDS, HELP_FILES, HELP_PROGRAMS, HELP_EDIT,
    HELP_BASIC, HELP_MUSIC, HELP_MEMORY
};
#define PAGE_COUNT (sizeof(pages) / sizeof(pages[0]))

int main(void)
{
    unsigned char page, key;

    for (page = 0; page < PAGE_COUNT;) {
        krnl_tui_clear();
        cputs(pages[page]);
        cputs(page == PAGE_COUNT - 1 ? HELP_END : HELP_NEXT);
        do {
            KRNL_REQUEST.operation = KRNL_KEY_READ;
            ((void (*)(void))0x0E00)();
            key = KRNL_REQUEST.result;
        } while (KRNL_REQUEST.count != KRNL_SESSION_RESUMED &&
                 key != CH_ENTER && key != CH_ESC);
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) continue;
        if (key == CH_ESC) break;
        ++page;
    }
    cputs("\r\n\r\n");
    return 0;
}
