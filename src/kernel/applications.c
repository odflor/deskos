#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "deskosk-internal.h"

/* $D000-$DFFF under I/O in each RAM bank is outside CMDP and AUX
 * ranges. The common gate maps RAM only for each 16-byte transfer. */
#define PAGE_ROWS 16
#define MENU_X APPLICATIONS_X
#define MENU_WIDTH 26
#define MAX_NAMES 512
static unsigned int total;
static unsigned char cached_drive = 255, valid, truncated;

static unsigned int entry_address(unsigned int index)
{
    KRNL_REQUEST.style = index >> 8;
    KRNL_REQUEST.count = 16;
    return 0xD000u + (index & 255) * 16;
}

static const char* entry(unsigned int index)
{
    krnl_aux_fetch(entry_address(index));
    KRNL_REQUEST.data[16] = 0;
    return (const char*)KRNL_REQUEST.data;
}

static void scan(unsigned char drive)
{
    unsigned char result;
    unsigned int index, visible = 0;
    krnl_status(" Reading applications...");
    KRNL_REQUEST.operation = KRNL_DIR_OPEN;
    KRNL_REQUEST.y = drive;
    krnl_directory_dispatch();
    if (KRNL_REQUEST.result) {
        /* An unavailable drive must not evict the active list. */
        if (drive != current_drive) {
            krnl_status_error("Cannot read drive");
            return;
        }
        cached_drive = drive;
        total = valid = truncated = 0;
        return;
    }
    cached_drive = current_drive = drive;
    total = truncated = 0;
    KRNL_REQUEST.operation = KRNL_DIR_NEXT;
    for (;;) {
        krnl_directory_dispatch();
        result = KRNL_REQUEST.result;
        if (result) break;
        if (KRNL_REQUEST.style != CBM_T_PRG ||
            !krnl_cmd_name((const char*)KRNL_REQUEST.data)) continue;
        if (total == MAX_NAMES) {
            truncated = 1;
            break;
        }
        krnl_aux_store(entry_address(total++));
    }
    krnl_directory_close();
    valid = truncated || result == KRNL_DIR_END;
    if (!valid) total = 0;
    /* Compact in place only after closing the IEC directory. */
    for (index = 0; index < total; ++index) {
        if (!krnl_is_application(entry(index))) continue;
        if (index != visible) {
            entry(index);
            krnl_aux_store(entry_address(visible));
        }
        ++visible;
    }
    total = visible;
}

void krnl_refresh_applications(void)
{
    if (cached_drive != current_drive && !krnl_disk_busy()) scan(current_drive);
}

static void draw_entry(unsigned int page, unsigned char index, unsigned char selected)
{
    const char* name = entry(page + index);
    char label[23];
    memset(label, ' ', 22);
    memcpy(label, name, strlen(name));
    label[19] = '[';
    label[20] = menu_keys[index];
    label[21] = ']';
    label[22] = 0;
    krnl_tui_text_span(MENU_X + 2, 2 + index, MENU_WIDTH - 4,
        COLOR_YELLOW | (selected ? 128 : 0), (const unsigned char*)label);
}

unsigned char krnl_applications(char* selected)
{
    unsigned char drive, key, item, i, previous, count, more, height;
    unsigned int skip = 0;
    unsigned char last = 0;
    char title[] = "A:  Applications";

    if (krnl_disk_busy()) {
        krnl_status_error("Close open files before browsing applications.");
        return 0;
    }
    for (;;) {
        title[0] = current_drive ? 'A' + current_drive - 8 : 'M';
        more = total - skip > PAGE_ROWS;
        count = more ? PAGE_ROWS : total - skip;
        height = (count ? count : 1) + (skip || more ? 3 : 2);
        krnl_tui_text_span(MENU_X, 0, 14, COLOR_YELLOW | 128, (const unsigned char*)" Applications");
        krnl_tui_box(MENU_X, 1, MENU_WIDTH, height, 0,
                     skip ? (more ? "More above and below" : "More above")
                          : (more ? "More below" : ""));
        if (!valid || !count) {
            cputsxy(MENU_X + 2, 2, valid ? "No programs" : "Cannot read drive");
        }
        item = last && count ? count - 1 : 0;
        last = 0;
        for (i = 0; i < count; ++i) draw_entry(skip, i, i == item);
        krnl_status(truncated ? " Scanned first 512 program files" : title);
        for (;;) {
            key = krnl_pick(MENU_X, MENU_WIDTH, count, &item);
            if (key == CH_ESC || key == CH_F7 || key == CH_CURS_LEFT || key == CH_CURS_RIGHT) {
                if (key == CH_CURS_LEFT || key == CH_CURS_RIGHT) krnl_menu_arrow = key;
                krnl_erase_menu(MENU_X, MENU_WIDTH, height + 1);
                return 0;
            }
            for (i = 0; i < count; ++i)
                if (key == menu_keys[i]) { item = i; key = CH_ENTER; break; }
            if ((key == CH_ENTER || key == 10) && count) {
                krnl_erase_menu(MENU_X, MENU_WIDTH, height + 1);
                strcpy(selected, entry(skip + item));
                return 1;
            }
            if (key == CH_CURS_UP && !item && skip) {
                last = 1;
                skip -= PAGE_ROWS;
                break;
            }
            if (key == CH_CURS_DOWN && item + 1 == count && more) {
                skip += PAGE_ROWS;
                break;
            }
            if (key >= 'A' && key <= 'Z') key = key - 'A' + 'a';
            if (key == 'm' || (key >= 'a' && key <= 'd')) {
                drive = key == 'm' ? 0 : 8 + key - 'a';
                if (drive == current_drive) continue;
                scan(drive);
                skip = 0;
                break;
            }
            if (!valid || !count) continue;
            previous = item;
            if (key == CH_CURS_UP) item = item ? item - 1 : count - 1;
            if (key == CH_CURS_DOWN && ++item == count) item = 0;
            if (previous != item) {
                draw_entry(skip, previous, 0);
                draw_entry(skip, item, 1);
            }
        }
        krnl_erase_menu(MENU_X, MENU_WIDTH, height + 1);
    }
}
