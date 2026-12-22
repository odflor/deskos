#include <conio.h>
#include <string.h>
#include "deskosk-internal.h"
#include "deskosk-context.h"
#include "../locale/locale.h"
#include "../runtime/deskos-version.h"

#define APP_BAR " [=]  Windows  Help                                                  F7 Menu"
unsigned char krnl_menu_arrow, windows_x;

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
    cgetc();
}

/* Legacy console programs write at the current cursor. Give them the
 * workspace only after the last byte has been read and the file closed. */
void krnl_console_start(const char* name)
{
    unsigned char y;
    windows_x = FILE_X;
    bar(0, APP_BAR);
    krnl_tui_text_span(51, 0, 17, COLOR_CYAN | 128, (const unsigned char*)name);
    krnl_status("");
    textcolor(KRNL_TUI_TEXT);
    for (y = 1; y < KRNL_STATUS_ROW; ++y) cclearxy(0, y, 80);
    gotoxy(0, 1);
}

/* Frame coordinates are physical. Window dimensions exclude the borders. */
void krnl_window_frame(unsigned char kind)
{
    static const char* const titles[] = {
        " Command shell ", " Text editor ", " BASIC editor ", " COMPOSE ",
        " BASIC program ", " PLAY ", " HELLO ", " Control Panel "
    };
    const char* title;
    unsigned char x = 0, y = 1, width = 80, height = 23;

    if (kind >= sizeof(titles) / sizeof(titles[0])) return;
    title = titles[kind];
    cursor(0);
    revers(0);
    bgcolor(KRNL_TUI_BACKGROUND);
    bar(0, APP_BAR);
    windows_x = kind == KRNL_FRAME_EDITOR ? RUN_X + 5 :
                (kind == KRNL_FRAME_EDIT || kind == KRNL_FRAME_COMPOSE) ? RUN_X : FILE_X;
    if (kind != KRNL_FRAME_BASIC && kind != KRNL_FRAME_PLAY) {
        krnl_window_info();
        x = KRNL_REQUEST.data[2] - 1;
        y = KRNL_REQUEST.data[3] - 1;
        width = KRNL_REQUEST.x + 2;
        height = KRNL_REQUEST.y + 2;
        if (width != 80 || height != 23) krnl_draw_workspace();
    }
    krnl_tui_box(x, y, width, height, 0, "");
    textcolor(COLOR_WHITE);
    cputsxy(x + (width - strlen(title)) / 2, y, title);
    if (((kind >= KRNL_FRAME_EDIT && kind <= KRNL_FRAME_COMPOSE) || kind == KRNL_FRAME_CONTROL) && krnl_window_enabled()) krnl_window_icons();
    krnl_status(kind == KRNL_FRAME_BASIC ? " Running BASIC program" : "");
    textcolor(KRNL_TUI_TEXT);
    gotoxy(x + 1, y + 1);
}

/* Scroll whole interior rows, including their identical side rails. The
 * temporary menu buffer is idle while a foreground program emits text. */

static void scroll_frame(void)
{
    unsigned char* cells = krnl_menu_planes + 2 * KRNL_TUI_WIDTH;
    krnl_menu_save();
    memmove(cells, cells + KRNL_TUI_WIDTH, (KRNL_VIEW_HEIGHT - 1) * KRNL_TUI_WIDTH);
    cells += KRNL_TUI_WIDTH * 25;
    memmove(cells, cells + KRNL_TUI_WIDTH, (KRNL_VIEW_HEIGHT - 1) * KRNL_TUI_WIDTH);
    krnl_menu_restore();
    cclearxy(1, KRNL_VIEW_HEIGHT + 1, KRNL_VIEW_WIDTH);
}

void krnl_frame_write(void)
{
    unsigned char i, ch, x = wherex(), y = wherey();
    if (KRNL_REQUEST.count > KRNL_BUFFER_SIZE) return;
    if (x < 1 || x > KRNL_VIEW_WIDTH) x = 1;
    if (y < 2 || y > KRNL_VIEW_HEIGHT + 1) y = 2;
    gotoxy(x, y);
    for (i = 0; i < KRNL_REQUEST.count; ++i) {
        ch = KRNL_REQUEST.data[i];
        if (ch == '\r') {
            x = 1;
            gotoxy(x, y);
            continue;
        }
        if (ch != '\n') {
            if ((ch & 127) < 32) continue;
            cputc(ch);
            if (++x <= KRNL_VIEW_WIDTH) continue;
        }
        x = 1;
        if (y == KRNL_VIEW_HEIGHT + 1) scroll_frame();
        else ++y;
        gotoxy(x, y);
    }
}

void krnl_shell_frame(void)
{
    krnl_window_frame(KRNL_FRAME_SHELL);
    bar(24, " Command shell");
}

void krnl_draw_workspace(void)
{
    unsigned char y;
    revers(0);
    bgcolor(KRNL_TUI_BACKGROUND);
    cursor(0);
    textcolor(COLOR_BLUE);
    for (y = 1; y < 24; ++y) {
        gotoxy(0, y);
        cputs(" . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ." + (1 - (y & 1)));
        if (!(y & 1)) cputc(' ');
    }
    krnl_paint_sessions();
}

static void krnl_draw_desktop(void)
{
    krnl_draw_workspace();
    windows_x = APPLICATIONS_X + 14;
    bar(0, " Desktop  Applications  Windows  Help              DESK-OS " DESKOS_VERSION "       F7 Menu");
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

static unsigned char system_menu(unsigned char in_app)
{
    static const char* const labels[] = {"Command shell      [s]", "Return to desktop  [d]"};
    unsigned char item = 0, key, i, previous = 255;
    /* The desktop opens Shell. Inside an application offer Return instead. */
    const unsigned char count = in_app ? 2 : 3;

    krnl_status(in_app ? " System" : " Desktop");

    krnl_tui_text_span(0, 0, in_app ? 5 : 9, COLOR_YELLOW | 128,
                       (const unsigned char*)(in_app ? " [=]" : " Desktop"));
    krnl_tui_box(0, 1, 24, count + 2, 0, "");
    for (;;) {
        for (i = 0; i < count; ++i)
            if (previous == 255 || (previous != item && (i == previous || i == item)))
                krnl_tui_text_span(1, i + 2, 22, COLOR_YELLOW | (i == item ? 128 : 0),
                               (const unsigned char*)(i == count - 1 ? TXT_POWER_MENU : i ? "Control Panel      [c]" : labels[in_app]));
        previous = item;
        key = krnl_pick(0, 24, count, &item);
        if (key == (in_app ? 'd' : 's')) return 1;
        if (!in_app && key == 'c') return DESKTOP_CONTROL;
        if (key == 'p') { item = count - 1; key = CH_ENTER; }
        if (key == CH_ESC || key == CH_F7) return 0;
        if (key == CH_CURS_RIGHT || key == CH_CURS_LEFT) {
            krnl_menu_arrow = key;
            return 0;
        }
        if (key == CH_CURS_UP) item = item ? item - 1 : count - 1;
        if (key == CH_CURS_DOWN && ++item == count) item = 0;
        if (key == CH_ENTER || key == 10) {
            if (!item) return 1;
            if (!in_app && item == 1) return DESKTOP_CONTROL;
            power_off();
            krnl_menu_restore();
            return 0;
        }
    }
}

static void about(void)
{
    krnl_tui_box(19, 8, 42, 10, "About DESK-OS", TXT_RETURN_KEY);
    cputsxy(34, 11, "DESK-OS " DESKOS_VERSION);
    cputsxy(28, 12, "Desktop Operating System");
    cputsxy((80 - strlen(TXT_ABOUT_CREDIT)) / 2, 14, TXT_ABOUT_CREDIT);
    krnl_input(0);
}

/* All menus use the same About dialog. Editors handle their own Help key. */
static unsigned char help_menu(unsigned char app, unsigned char groups)
{
    unsigned char item = 0, key;
    krnl_status(" Help");
    krnl_tui_text_span(HELP_X, 0, 6, COLOR_YELLOW | 128, (const unsigned char*)" Help");
    krnl_tui_box(HELP_X, 1, 22, 4, 0, "");
    for (;;) {
        krnl_tui_text_span(HELP_X + 1, 2, 20, COLOR_YELLOW | (item ? 0 : 128),
                           (const unsigned char*)"Help             [h]");
        krnl_tui_text_span(HELP_X + 1, 3, 20, COLOR_YELLOW | (item ? 128 : 0),
                           (const unsigned char*)"About DESK-OS    [a]");
        key = krnl_pick(HELP_X, 22, 2, &item);
        if (key == 'h' || key == 'a') { item = key == 'a'; key = CH_ENTER; }
        if (key == CH_ESC || key == CH_F7) return 0;
        if (key == CH_CURS_LEFT || key == CH_CURS_RIGHT) {
            krnl_menu_arrow = key;
            return 0;
        }
        if (key == CH_CURS_UP || key == CH_CURS_DOWN) item ^= 1;
        if (key != CH_ENTER && key != 10) continue;
        if (app) krnl_menu_restore();
        else krnl_erase_menu(HELP_X, 22, 5);
        if (item) about();
        else if (groups || shell_active) return 0x84;
        else {
            krnl_tui_box(10, 7, 60, 10, app ? "Application Help" : "Desktop Help",
                         " Press any key to return");
            cputsxy(13, 10, "F7 opens the menu bar. Left/Right changes menus.");
            cputsxy(13, 11, "Up/Down selects an item. Enter opens it.");
            cputsxy(13, 12, "Esc closes a menu. Alt+Tab opens Windows.");
            cputsxy(13, 14, app ? "For the full guide, type HELP in the shell."
                                 : "Select Command shell from the Desktop menu.");
            krnl_input(0);
        }
        if (!app) krnl_menu_restore();
        return 0;
    }
}

/* Once a command has exited, its output can still display Help. */
void krnl_output_wait(const char* message)
{
    krnl_status(message);
    while (cgetc() == CH_F7) {
        krnl_menu_save();
        help_menu(1, 0);
        krnl_menu_restore();
    }
}

enum { SYSTEM_GROUP, WINDOWS_GROUP, HELP_GROUP };

unsigned char krnl_app_menu(unsigned char from_right, unsigned char groups)
{
    unsigned char result = 0, x = wherex(), y = wherey();
    unsigned char menu = from_right == 2 ? HELP_GROUP : from_right ? WINDOWS_GROUP : SYSTEM_GROUP;
    if (!groups) krnl_menu_save();
    for (;;) {
        krnl_menu_arrow = 0;
        if (menu == WINDOWS_GROUP) krnl_session_suspend();
        else if (menu == HELP_GROUP) result = help_menu(1, groups);
        else if (system_menu(1)) krnl_session_desktop();
        krnl_menu_restore();
        gotoxy(x, y);
        if (!krnl_menu_arrow) return result;
        if (groups && ((menu == SYSTEM_GROUP && krnl_menu_arrow == CH_CURS_RIGHT) ||
                       (menu == WINDOWS_GROUP && krnl_menu_arrow == CH_CURS_LEFT)))
            return krnl_menu_arrow;
        if (krnl_menu_arrow == CH_CURS_LEFT) menu = menu ? menu - 1 : HELP_GROUP;
        else if (++menu > HELP_GROUP) menu = SYSTEM_GROUP;
    }
}

enum { DESKTOP_MENU, APPLICATIONS_MENU, WINDOWS_MENU, HELP_MENU };

unsigned char krnl_desktop(char* selected)
{
    unsigned char key, action, menu;
    krnl_draw_desktop();
    krnl_menu_save();
    krnl_refresh_applications();
    for (;;) {
        bar(24, " Ready     Active drive   :");
        revers(1);
        cputcxy(25, 24, current_drive ? 'A' + current_drive - 8 : 'M');
        revers(0);
        key = krnl_input(0);
        if (!key && !py) {
            if (px < APPLICATIONS_X || px >= 69) key = CH_F7;
            else if (px >= APPLICATIONS_X && px < WINDOWS_X) menu = APPLICATIONS_MENU;
            else if (px >= HELP_X && px < HELP_END) key = 0x84;
            else if (px >= WINDOWS_X && px < HELP_X) key = 25;
            else continue;
        } else if (!key) continue;
        if (key == CH_F7 || key == CH_ENTER || key == 10) menu = DESKTOP_MENU;
        else if (key == 0x84) menu = HELP_MENU;
        else if (krnl_session_hotkey(key)) menu = WINDOWS_MENU;
        else if (key) continue;
        do {
            krnl_menu_arrow = 0;
            if (menu == DESKTOP_MENU) {
                action = system_menu(0);
                krnl_erase_menu(0, 24, 6);
                if (action == DESKTOP_CONTROL) return action;
                if (action == 1) return KRNL_SHELL_RUN;
            } else if (menu == HELP_MENU) {
                help_menu(0, 0);
                krnl_erase_menu(HELP_X, 22, 5);
            } else if (menu == APPLICATIONS_MENU) {
                if (krnl_applications(selected)) return DESKTOP_APPLICATION;
            } else {
                KRNL_REQUEST.count = 0;
                if (krnl_session_menu() == 1) return KRNL_SHELL_SESSIONS;
            }
            if (krnl_menu_arrow == CH_CURS_LEFT) menu = menu ? menu - 1 : HELP_MENU;
            else if (krnl_menu_arrow == CH_CURS_RIGHT && ++menu > HELP_MENU) menu = DESKTOP_MENU;
        } while (krnl_menu_arrow);
    }
}
