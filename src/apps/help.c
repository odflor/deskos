#include "utility.h"
#include "../locale/locale.h"
#include <conio.h>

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
        utility_clear();
        utility_write(pages[page]);
        utility_write(page == PAGE_COUNT - 1 ? HELP_END : HELP_NEXT);
        do { key = utility_key(); } while (key != CH_ENTER && key != CH_ESC);
        if (key == CH_ESC) break;
        ++page;
    }
    utility_write("\r\n\r\n");
    return 0;
}
