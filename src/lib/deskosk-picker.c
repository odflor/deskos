#include "../locale/locale.h"
#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "tui.h"

#define PICK_ROWS 9

unsigned char __fastcall__ krnl_picker_matches(const char* name);

static void disk_call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static unsigned char read_page(unsigned char device, unsigned char filter,
                               unsigned int skip, char names[][17])
{
    unsigned char count = 0, type, status;

    KRNL_REQUEST.y = device;
    disk_call(KRNL_DIR_OPEN);
    if (KRNL_REQUEST.result) return 255;
    for (;;) {
        disk_call(KRNL_DIR_NEXT);
        status = KRNL_REQUEST.result;
        if (status) break;
        type = KRNL_REQUEST.style;
        KRNL_REQUEST.style = filter;
        if (type != (filter & 0x7f) ||
            !krnl_picker_matches((const char*)KRNL_REQUEST.data)) continue;
        if (skip) --skip;
        else if (count == PICK_ROWS) {
            ++count;
            break;
        } else strcpy(names[count++], (const char*)KRNL_REQUEST.data);
    }
    disk_call(KRNL_DIR_CLOSE);
    return status == 0 || status == KRNL_DIR_END ? count : 255;
}

void krnl_tui_pick_file(void)
{
    char names[PICK_ROWS][17];
    unsigned int skip = 0;
    unsigned char count, row, selected = 0, key, loaded = 0;
    unsigned char device = KRNL_REQUEST.device, filter = KRNL_REQUEST.style;
    const unsigned char* text;

    KRNL_REQUEST.result = 0;
    krnl_tui_box(21, 4, 38, 14, TXT_PICK_TITLE, TXT_PICK_KEYS);
    for (;;) {
        if (!loaded) {
            count = read_page(device, filter, skip, names);
            if (count && count < PICK_ROWS && selected >= count) {
                selected = count - 1;
            }
            loaded = 1;
        }
        for (row = 0; row < PICK_ROWS; ++row) {
            text = (const unsigned char*)"";
            if (count == 255) {
                if (row == 0) text = (const unsigned char*)TXT_PICK_READ_ERROR;
            } else if (row < count) {
                text = (const unsigned char*)names[row];
            } else if (count == 0 && row == 0) {
                text = (const unsigned char*)TXT_PICK_EMPTY;
            }
            krnl_tui_text_span(22, 6 + row, 36, KRNL_TUI_POPUP | ((count && count != 255 && row == selected) ? 0x80 : 0), text);
        }
        key = tui_application_key();
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) return;
        if (key == 27) {
            return;
        }
        if (count == 0 || count == 255) {
            continue;
        }
        if (key == CH_ENTER || key == 10) {
            strcpy((char*)KRNL_REQUEST.data, names[selected]);
            KRNL_REQUEST.result = KRNL_PICK_SELECTED;
            return;
        }
        if (key == CH_CURS_DOWN && selected + 1 < count) {
            if (++selected == PICK_ROWS) {
                skip += PICK_ROWS;
                selected = loaded = 0;
            }
        } else if (key == CH_CURS_UP) {
            if (selected) {
                --selected;
            } else if (skip) {
                skip -= PICK_ROWS;
                selected = PICK_ROWS - 1;
                loaded = 0;
            }
        }
    }
}
