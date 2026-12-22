#include <conio.h>
#include "deskosk-internal.h"
#include "deskosk-context.h"
#include "../locale/locale.h"
#include "../runtime/deskos-version.h"

static void bar(unsigned char row, const char* text)
{
    krnl_tui_text_span(0, row, 80, COLOR_CYAN | 0x80, (const unsigned char*)text);
}

void krnl_status(const char* text)
{
    cursor(0);
    bar(KRNL_STATUS_ROW, text);
}

void krnl_status_error(const char* text)
{
    char line[59];
    unsigned char i = 0;

    /* Console diagnostics often end in CR/LF. Never scroll the VDC. */
    while (i < sizeof(line) - 1 && (unsigned char)text[i] >= 32) {
        line[i] = text[i];
        ++i;
    }
    line[i] = 0;
    krnl_status(line);
    krnl_tui_text_span(60, KRNL_STATUS_ROW, 20, COLOR_YELLOW | 128,
                       (const unsigned char*)" Press any key");
    cgetc();
}

/* Legacy console programs write at the current cursor. Give them the
 * workspace only after the last byte has been read and the file closed. */
void krnl_console_start(const char* name)
{
    unsigned char y;
    bar(0, name);
    krnl_status("");
    textcolor(KRNL_TUI_TEXT);
    for (y = 1; y < KRNL_STATUS_ROW; ++y) cclearxy(0, y, 80);
    gotoxy(0, 1);
}

void krnl_shell_frame(void)
{
    cursor(0);
    bar(0, " [=]  DESK-OS     Command shell       F5 Applications             F7 System");
    krnl_tui_box(0, 1, 80, 23, "", "");
    textcolor(COLOR_WHITE);
    cputsxy(31, 1, "  Command shell  ");
    bar(24, " F3 Recall    HELP Commands    Esc Close    Alt+Tab Switch");
}

static void desktop(void)
{
    unsigned char y;
    revers(0);
    bgcolor(KRNL_TUI_BACKGROUND);
    cursor(0);
    textcolor(COLOR_BLUE);
    for (y = 1; y < 24; ++y) {
        gotoxy(0, y);
        cputs(y & 1 ? " . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ."
                    : ". . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ");
    }
    bar(0, " [=] DESK-OS " DESKOS_VERSION "   F7 System   F5 Applications   F3 Shell   Alt+Tab Sessions");
    bar(24, " Ready     M: mounted      Active drive   :");
    revers(1);
    cputcxy(41, 24, current_drive ? 'A' + current_drive - 8 : 'M');
    revers(0);
}

static void power_off(void)
{
    unsigned char row;
    if (krnl_disk_busy()) {
        bar(24, TXT_SESSION_CLOSE_FILES);
        cgetc();
        return;
    }
    cursor(0);
    textcolor(COLOR_WHITE);
    for (row = 1; row < 24; ++row) cclearxy(0, row, 80);
    bar(24, " Power off");
    gotoxy(0, 1);
    if (!krnl_session_confirm_exit(TXT_SESSION_ASK_EXIT)) return;
    krnl_tui_reset();
    cursor(0);
    krnl_tui_box(20, 9, 40, 6, "DESK-OS", "");
    textcolor(COLOR_WHITE);
    cputsxy(28, 12, TXT_POWER_OFF);
    for (;;) cgetc();
}

static unsigned char system_menu(void)
{
    static const char* const labels[] = {"Command shell", "Applications       >", "Sessions", "About DESK-OS", "Return to desktop"};
    unsigned char item = 0, key, i, count = shell_active ? 6 : 5;

    krnl_tui_box(0, 1, 24, count + 4, "System", "");
    for (;;) {
        for (i = 0; i < count; ++i)
            krnl_tui_text_span(1, i + 3, 22, COLOR_YELLOW | (i == item ? 128 : 0),
                               (const unsigned char*)(i == count - 1 ? TXT_POWER_MENU : labels[i]));
        key = cgetc();
        if (key == CH_ESC || key == CH_F7) return 0;
        if (key == CH_CURS_RIGHT && item == 1) return 2;
        if (key == CH_CURS_UP) item = item ? item - 1 : count - 1;
        if (key == CH_CURS_DOWN && ++item == count) item = 0;
        if (key == CH_ENTER || key == 10) {
            if (item != count - 1) return item + 1;
            power_off();
            return 0;
        }
    }
}

static void about(void)
{
    krnl_tui_box(20, 8, 40, 8, "DESK-OS " DESKOS_VERSION, " Press any key");
    cputsxy(23, 11, "Commodore 128   /   80 columns");
    cputsxy(23, 12, expanded_hardware == KRNL_EXPANDED_REU ? "REU" : "GeoRAM");
    cgetc();
}

void krnl_shell_menu(void)
{
    unsigned char action = system_menu();
    if (action == 2) krnl_browse_from_shell();
    if (action == 3) krnl_session_suspend();
    if (action == 4) about();
    if (action == 5) krnl_session_desktop();
}

unsigned char krnl_desktop(char* selected)
{
    unsigned char key, action;
    for (;;) {
        desktop();
        do {
            key = cgetc();
        } while (key != CH_F7 && key != CH_F5 && key != CH_F3 && key != CH_ENTER && key != 10 && !krnl_session_hotkey(key));
        if (key == CH_F7 || key == CH_ENTER || key == 10) action = system_menu();
        else if (key == CH_F3) action = 1;
        else if (key == CH_F5) action = 2;
        else if (krnl_session_hotkey(key)) action = 3;
        else continue;
        if (action == 1) {
            if (key != CH_F3) desktop();
            return KRNL_SHELL_RUN;
        }
        if (action == 2) {
            if (key != CH_F5) desktop();
            if (krnl_applications(selected)) {
                desktop();
                return DESKTOP_APPLICATION;
            }
        }
        if (action == 3) {
            KRNL_REQUEST.count = 0;
            if (krnl_session_menu() == 1) return KRNL_SHELL_SESSIONS;
        }
        if (action == 4) about();
    }
}
