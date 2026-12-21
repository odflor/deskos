#include "../lib/tui.h"
#include <conio.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "../locale/locale.h"
#include "../runtime/deskos-progress.h"
#include "file-progress.h"

#define BOX_Y 9
#define BAR_Y (BOX_Y + 3)
#define BOX_WIDTH (DESKOS_PROGRESS_WIDTH + 2)
#define BOX_X ((KRNL_TUI_WIDTH - BOX_WIDTH) / 2)
#define BAR_X (BOX_X + 1)

static unsigned char phase;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static void draw_bar(unsigned char x, unsigned char width,
                     unsigned char style, const char* text)
{
    krnl_tui_text_span(x, BAR_Y, width, style, (const unsigned char*)text);
}

static unsigned char next_drive(unsigned char device)
{
    unsigned char candidate = device;

    do {
        candidate = candidate == 11 ? 0 : candidate ? candidate + 1 : 8;
        if (candidate == device) break;
        KRNL_REQUEST.y = candidate;
        call(KRNL_DIR_OPEN);
        if (!KRNL_REQUEST.result) {
            call(KRNL_DIR_CLOSE);
            return candidate;
        }
    } while (1);
    return device;
}

unsigned char file_name_input(char* name, unsigned char* device)
{
    char drive[] = "M:";
    unsigned char size = strlen(name), key;
    unsigned char suggested = device ? size : 0, limit = device ? 16 : 40;
    unsigned char left = device ? 21 : 17;

    for (;;) {
        if (device) {
            drive[0] = *device ? 'A' + *device - 8 : 'M';
            draw_bar(17, 2, KRNL_TUI_POPUP | 0x80, drive);
        }
        draw_bar(left, limit + 1, KRNL_TUI_POPUP | 0x80, name);
        gotoxy(left + size, BAR_Y);
        call(KRNL_KEY_CURSOR);
        key = KRNL_REQUEST.result;
        if (key == CH_ESC) return 0;
        if (key == (device ? CH_F1 : CH_F2)) return 2;
        if (key == CH_ENTER || key == 10) return 1;
        if (device && key == CH_F2) {
            *device = next_drive(*device);
        } else if (key == CH_DEL && size) {
            name[--size] = 0;
            suggested = 0;
        } else if (((key >= 32 && key < 127) || key >= 160) && (size < limit || suggested)) {
            if (suggested) size = 0;
            name[size++] = key;
            name[size] = 0;
            suggested = 0;
        }
    }
}

void file_progress_tick(void)
{
    unsigned char i, width, style, x = phase;

    draw_bar(BAR_X + (x ? x - 1 : DESKOS_PROGRESS_WIDTH - 1), 1, COLOR_GRAY2, "\xC0");
    for (i = 0; i < sizeof(deskos_colors); ++i) {
        style = deskos_colors[i] | 0x80;
        width = DESKOS_PROGRESS_WIDTH - x;
        if (width > DESKOS_PROGRESS_STRIPE) width = DESKOS_PROGRESS_STRIPE;
        draw_bar(BAR_X + x, width, style, "   ");
        x += DESKOS_PROGRESS_STRIPE;
        if (x >= DESKOS_PROGRESS_WIDTH) {
            x -= DESKOS_PROGRESS_WIDTH;
            if (x) draw_bar(BAR_X, x, style, "   ");
        }
    }
    if (++phase == DESKOS_PROGRESS_WIDTH) phase = 0;
}

void file_progress_start(const char* name, unsigned char saving)
{
    const char* title = saving ? TXT_FILE_SAVING : TXT_FILE_OPENING;
    unsigned char width = DESKOS_PROGRESS_WIDTH;

#ifdef DESKOS_BASIC_EDITOR
    if (saving == 2) title = " Compiling BASIC";
    if (saving == 3) title = " Writing PRG file";
#endif
    krnl_tui_box(BOX_X, BOX_Y, BOX_WIDTH, 6, title, "");
    krnl_tui_text_span(BAR_X + 1, BOX_Y + 2, strlen(name), KRNL_TUI_POPUP,
                      (const unsigned char*)name);
    gotoxy(BAR_X, BAR_Y);
    textcolor(COLOR_GRAY2);
    while (width--) cputc(0xC0);
    phase = 0;
    file_progress_tick();
}
