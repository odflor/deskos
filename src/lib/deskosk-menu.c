#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "tui.h"

#define MAX_GROUPS 8
#define MAX_ROWS 22

typedef struct {
    const unsigned char* rows;
    unsigned char x, count, first_item, inset, height;
} MenuGroup;

static const unsigned char* item_label(const MenuGroup* group, unsigned char row)
{
    const unsigned char* label = group->rows;

    while (row--) label += strlen((const char*)label) + 1;
    return label;
}

static void draw_item(const MenuGroup* group, unsigned char row, unsigned char selected)
{
    const unsigned char* label = item_label(group, row);
    unsigned char y = KRNL_REQUEST.y + row + 1 + group->inset;

    if (*label) {
        krnl_tui_text_span(group->x + 1, y, KRNL_REQUEST.style - 2,
                          selected ? KRNL_TUI_POPUP | 0x80 : KRNL_TUI_POPUP, label);
    } else {
        gotoxy(group->x, y);
        textcolor(KRNL_TUI_POPUP);
        cputc(0xAB); /* PETSCII left junction */
        chline(KRNL_REQUEST.style - 2);
        cputc(0xB3); /* PETSCII right junction */
    }
}

static void erase_group(const MenuGroup* group)
{
    unsigned char row;

    textcolor(KRNL_TUI_TEXT);
    for (row = 0; row < group->height; ++row)
        cclearxy(group->x, KRNL_REQUEST.y + row, KRNL_REQUEST.style);
}

void tui_menu(const unsigned char* definition, unsigned int size, const char* title)
{
    MenuGroup groups[MAX_GROUPS];
    register MenuGroup* menu;
    register const unsigned char* next;
    const unsigned char* end;
    unsigned char group_count, item, first = 1;
    register unsigned char index, selected;
    unsigned char previous, key, y = KRNL_REQUEST.y, width = KRNL_REQUEST.style;

    KRNL_REQUEST.result = 0;
    next = definition;
    if (!size ||
        KRNL_REQUEST.y >= 24 || KRNL_REQUEST.style < 3 ||
        KRNL_REQUEST.style > KRNL_TUI_WIDTH) return;
    end = next + size;
    group_count = *next++;
    if (!group_count || group_count > MAX_GROUPS) return;

    for (index = 0; index < group_count; ++index) {
        menu = &groups[index];
        if (end - next < 2) return;
        menu->x = *next++;
        menu->count = *next++;
        menu->first_item = first;
        menu->rows = next;
        menu->inset = title ? 2 : 0;
        menu->height = menu->count + (title ? 6 : 2);
        if (!menu->count || next == end || !*next || menu->count > MAX_ROWS || menu->x > KRNL_TUI_WIDTH - KRNL_REQUEST.style ||
            menu->height > 24 - KRNL_REQUEST.y) return;
        for (item = 0; item < menu->count; ++item) {
            while (next < end && *next) ++next;
            if (next == end) return;
            ++next;
        }
        first += menu->count;
    }
    if (next != end) return;

    index = 0;
    for (;;) {
        menu = &groups[index];
        selected = 0;
        krnl_tui_box(menu->x, KRNL_REQUEST.y, KRNL_REQUEST.style, menu->height, title,
                     title ? TXT_PICK_KEYS : "");
        for (item = 0; item < menu->count; ++item) draw_item(menu, item, item == selected);

        for (;;) {
            key = tui_application_key();
            if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) return;
            KRNL_REQUEST.y = y;
            KRNL_REQUEST.style = width;
            if (key == CH_ENTER || key == 10 || key == CH_ESC) {
                if (key == CH_ENTER || key == 10)
                    KRNL_REQUEST.result = menu->first_item + selected;
                erase_group(menu);
                return;
            }
            if (group_count > 1 && (key == CH_CURS_LEFT || key == CH_CURS_RIGHT)) {
                erase_group(menu);
                if (key == CH_CURS_LEFT) index = index ? index - 1 : group_count - 1;
                else if (++index == group_count) index = 0;
                break;
            }
            previous = selected;
            if (key == CH_CURS_UP) {
                do { selected = selected ? selected - 1 : menu->count - 1; }
                while (!*item_label(menu, selected));
            } else if (key == CH_CURS_DOWN) {
                do { if (++selected == menu->count) selected = 0; }
                while (!*item_label(menu, selected));
            }
            if (selected != previous) {
                draw_item(menu, previous, 0);
                draw_item(menu, selected, 1);
            }
        }
    }
}
