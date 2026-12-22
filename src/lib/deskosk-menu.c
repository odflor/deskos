#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "tui.h"

#pragma register-vars (on)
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

static unsigned char bar_service(unsigned char command)
{
    KRNL_REQUEST.x = command;
    KRNL_REQUEST.operation = KRNL_BAR_MENU;
    ((void (*)(void))0x0E00)();
    return KRNL_REQUEST.result;
}

void tui_menu(const unsigned char* definition, unsigned int size, const char* title)
{
    MenuGroup groups[MAX_GROUPS];
    register MenuGroup* menu;
    register const unsigned char* next;
    const unsigned char* end;
    static const char* bar;
    static unsigned char group_count, item;
    unsigned char first = 1;
    register unsigned char index, selected;
    static unsigned char previous, key, y, width;

    y = KRNL_REQUEST.y;
    width = KRNL_REQUEST.style;
    bar = 0;

    KRNL_REQUEST.result = 0;
    next = definition;
    if (!size ||
        KRNL_REQUEST.y >= 24 || KRNL_REQUEST.style < 3 ||
        KRNL_REQUEST.style > KRNL_TUI_WIDTH) return;
    end = next + size;
    group_count = *next++;
    if (!group_count || group_count > MAX_GROUPS) return;

    if (group_count > 1) {
        bar = title;
        title = 0;
    }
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

    index = bar ? bar_service(KRNL_BAR_SAVE) : 0;
    if (index >= group_count) index = 0;
    for (;;) {
        menu = &groups[index];
        selected = 0;
        if (bar) krnl_tui_text_span(menu->x, 0, menu->x == 17 ? 5 : 6, KRNL_TUI_POPUP | 128,
                                    (const unsigned char*)bar + menu->x);
        krnl_tui_box(menu->x, KRNL_REQUEST.y, KRNL_REQUEST.style, menu->height, title,
                     title ? TXT_PICK_KEYS : "");
        for (item = 0; item < menu->count; ++item) draw_item(menu, item, item == selected);

        for (;;) {
            if (bar) {
                KRNL_REQUEST.data[0] = menu->x;
                KRNL_REQUEST.data[1] = selected;
                KRNL_REQUEST.count = menu->count;
                key = bar_service(KRNL_BAR_PICK);
                selected = KRNL_REQUEST.data[1];
                KRNL_REQUEST.result = 0;
            } else key = tui_application_key();
            if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) return;
            KRNL_REQUEST.y = y;
            KRNL_REQUEST.style = width;
            if (key >= 'a' && key <= 'z') {
                for (item = 0; item < menu->count; ++item) {
                    next = item_label(menu, item);
                    if (*next == '[' && next[1] == key) {
                        selected = item;
                        key = CH_ENTER;
                        break;
                    }
                }
            }
            if (key == CH_ENTER || key == 10 || key == CH_ESC || key == CH_F7) {
                if (bar) bar_service(KRNL_BAR_RESTORE);
                if (key == CH_ENTER || key == 10)
                    KRNL_REQUEST.result = menu->first_item + selected;
                return;
            }
            if (group_count > 1 && (key == CH_CURS_LEFT || key == CH_CURS_RIGHT)) {
                bar_service(KRNL_BAR_RESTORE);
                if (key == CH_CURS_LEFT ? !index : index + 1 == group_count) {
                    key = bar_service(index ? KRNL_BAR_WINDOWS : KRNL_BAR_SYSTEM);
                    if (!key) return;
                    if (key == 0x84) {
                        KRNL_REQUEST.result = first; /* Help follows the application actions. */
                        return;
                    }
                    KRNL_REQUEST.result = 0;
                    KRNL_REQUEST.y = y;
                    KRNL_REQUEST.style = width;
                    index = key == CH_CURS_LEFT ? group_count - 1 : 0;
                } else if (key == CH_CURS_LEFT) --index;
                else ++index;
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
