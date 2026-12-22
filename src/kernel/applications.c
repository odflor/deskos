#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "deskosk-internal.h"

/* Only one page lives in Bank 0. Never keep a directory channel open while
 * waiting for input, suspending a session or loading the selected program. */
#define PAGE_ROWS 16
#define MENU_X 22
#define MENU_WIDTH 26
static char names[PAGE_ROWS][17];
static unsigned char count, more;

static unsigned char scan(unsigned char drive, unsigned int skip)
{
    unsigned char result;
    const char* name = (const char*)KRNL_REQUEST.data;

    count = more = 0;
    KRNL_REQUEST.operation = KRNL_DIR_OPEN;
    KRNL_REQUEST.y = drive;
    krnl_directory_dispatch();
    if (KRNL_REQUEST.result) return 0;
    KRNL_REQUEST.operation = KRNL_DIR_NEXT;
    for (;;) {
        krnl_directory_dispatch();
        result = KRNL_REQUEST.result;
        if (result) break;
        if (KRNL_REQUEST.style != CBM_T_PRG || !krnl_cmd_name(name)) continue;
        if (skip) {
            --skip;
            continue;
        }
        if (count == PAGE_ROWS) {
            more = 1;
            break;
        }
        strcpy(names[count++], name);
    }
    krnl_directory_close();
    return more || result == KRNL_DIR_END;
}

static void draw_entry(unsigned char index, unsigned char selected)
{
    krnl_tui_text_span(MENU_X + 2, 4 + index, MENU_WIDTH - 4,
        COLOR_YELLOW | (selected ? 128 : 0), (const unsigned char*)names[index]);
}

unsigned char krnl_applications(char* selected)
{
    unsigned char drive = current_drive, key, item, i, previous, ok;
    unsigned int skip = 0;
    char title[] = "Applications   A:";

    if (krnl_disk_busy()) {
        krnl_status_error("Close open files before browsing applications.");
        return 0;
    }
    for (;;) {
        title[15] = drive ? 'A' + drive - 8 : 'M';
        krnl_status(" Reading applications...");
        ok = scan(drive, skip);
        if (ok) current_drive = drive;
        krnl_tui_box(MENU_X, 1, MENU_WIDTH, PAGE_ROWS + 6, title,
                     skip ? (more ? "< Previous     Next >" : "< Previous")
                          : (more ? "               Next >" : ""));
        if (!ok || !count) {
            cputsxy(MENU_X + 2, 4, ok ? "No .cmd programs" : "Cannot read drive");
        }
        for (i = 0; i < count; ++i) draw_entry(i, !i);
        krnl_status(" A-D/M Drive   Up/Down Select   Left/Right Page   F5 Reload   Enter Run   Esc");
        item = 0;
        for (;;) {
            key = cgetc();
            if (key == CH_ESC || key == CH_F7) return 0;
            if ((key == CH_ENTER || key == 10) && ok && count) {
                strcpy(selected, names[item]);
                return 1;
            }
            if (key == CH_CURS_LEFT && skip) {
                skip -= PAGE_ROWS;
                break;
            }
            if (key == CH_CURS_RIGHT && more) {
                skip += PAGE_ROWS;
                break;
            }
            if (key >= 'A' && key <= 'Z') key = key - 'A' + 'a';
            if (key == CH_F5 || key == 'm' || (key >= 'a' && key <= 'd')) {
                if (key != CH_F5) drive = key == 'm' ? 0 : 8 + key - 'a';
                skip = 0;
                break;
            }
            if (!ok || !count) continue;
            previous = item;
            if (key == CH_CURS_UP) item = item ? item - 1 : count - 1;
            if (key == CH_CURS_DOWN && ++item == count) item = 0;
            if (previous != item) {
                draw_entry(previous, 0);
                draw_entry(item, 1);
            }
        }
    }
}
