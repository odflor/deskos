#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"

#define FIRST_ROW 2
#define SAVE_ROW 7
#define SAVE_ITEM 4
#define LIST_WIDTH 26

static const char* const modes[] = {
    "Keyboard only", "1351 mouse (port 1)", "Joystick (port 2)", "Mouse and joystick"
};
static unsigned char selected, mode, left, top;
static const char* status = " Control Panel   Input devices";

static unsigned char call(unsigned char op)
{
    KRNL_REQUEST.operation = op;
    ((void (*)(void))0x0E00)();
    return KRNL_REQUEST.result;
}

static void draw(unsigned char x, unsigned char y, const char* text, unsigned char style)
{
    KRNL_REQUEST.x = x;
    KRNL_REQUEST.y = y;
    KRNL_REQUEST.style = style;
    KRNL_REQUEST.count = strlen(text);
    memcpy(KRNL_REQUEST.data, text, KRNL_REQUEST.count);
    call(y == KRNL_STATUS_ROW ? KRNL_STATUS_DRAW : KRNL_VIEW_DRAW);
}

static void render(unsigned char frame)
{
    unsigned char i;
    char line[LIST_WIDTH + 1];
    char message[41];
    if (frame) {
        KRNL_REQUEST.x = KRNL_FRAME_CONTROL;
        call(KRNL_FRAME_DRAW);
        left = (KRNL_REQUEST.x - LIST_WIDTH) / 2;
        top = (KRNL_REQUEST.y - 9) / 2;
        draw(left, top, "Input devices", COLOR_WHITE);
    }
    for (i = 0; i <= SAVE_ITEM; ++i) {
        memset(line, ' ', LIST_WIDTH);
        line[LIST_WIDTH] = 0;
        if (i == SAVE_ITEM) {
            memcpy(line + 1, "[ Save as default ]", 19);
        } else {
            memcpy(line + 1, i == mode ? "(*) " : "( ) ", 4);
            memcpy(line + 5, modes[i], strlen(modes[i]));
        }
        draw(left, top + (i == SAVE_ITEM ? SAVE_ROW : FIRST_ROW + i), line,
             i == selected ? COLOR_YELLOW | 128 : COLOR_CYAN);
    }
    memset(message, 32, sizeof(message) - 1);
    message[sizeof(message) - 1] = 0;
    memcpy(message, status, strlen(status));
    draw(0, KRNL_STATUS_ROW, message, COLOR_CYAN | 128);
}

static unsigned char file_open(const char* name, unsigned char write)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = 8;
    KRNL_REQUEST.style = CBM_T_SEQ;
    call(write ? KRNL_DISK_WRITE_OPEN : KRNL_DISK_READ_OPEN);
    return KRNL_REQUEST.x;
}

static unsigned char finish(unsigned char handle)
{
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    return call(KRNL_DISK_CLOSE);
}

static unsigned char command(const char* text)
{
    KRNL_REQUEST.device = 8;
    strcpy((char*)KRNL_REQUEST.data, text);
    return call(KRNL_DISK_COMMAND);
}

/* Never replace an unrelated file. Publish a closed temporary file and
 * retain the old settings until the new file has its final name. */
static unsigned char save_default(void)
{
    unsigned char handle, failed, replace;
    handle = file_open("control.cfg", 0);
    replace = handle != 0;
    if (replace) {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = 5;
        failed = call(KRNL_DISK_READ) != 4 || KRNL_REQUEST.data[0] != 0x43 ||
                 KRNL_REQUEST.data[1] != 0x50 || KRNL_REQUEST.data[2] != 1 ||
                 KRNL_REQUEST.data[3] > 3;
        if (finish(handle) || failed) return 0;
    } else if (KRNL_REQUEST.result != KRNL_DISK_NOT_FOUND) return 0;
    handle = file_open("control.new", 1);
    if (!handle) return 0;
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.data[0] = 0x43;
    KRNL_REQUEST.data[1] = 0x50;
    KRNL_REQUEST.data[2] = 1;
    KRNL_REQUEST.data[3] = mode;
    KRNL_REQUEST.count = 4;
    failed = call(KRNL_DISK_WRITE);
    if (finish(handle) || failed) goto error;
    if (replace && command("r0:control.old=0:control.cfg")) goto error;
    if (command("r0:control.cfg=0:control.new")) {
        if (replace) command("r0:control.cfg=0:control.old");
        goto error;
    }
    if (replace) command("s0:control.old");
    return 1;
error:
    command("s0:control.new");
    return 0;
}

int main(void)
{
    unsigned char key, row, frame = 1;
    KRNL_REQUEST.x = 40;
    KRNL_REQUEST.y = 11;
    KRNL_REQUEST.data[0] = 30;
    KRNL_REQUEST.data[1] = 9;
    KRNL_REQUEST.data[2] = KRNL_VIEW_WIDTH;
    KRNL_REQUEST.data[3] = KRNL_VIEW_HEIGHT;
    KRNL_REQUEST.style = KRNL_WIN_RESIZABLE | KRNL_WIN_ADAPTIVE;
    if (!call(KRNL_WINDOW_SET)) return 1;
    KRNL_REQUEST.style = 0;
    if (!call(KRNL_INPUT_MODE)) return 1;
    selected = mode = KRNL_REQUEST.x;
    for (;;) {
        render(frame);
        frame = 0;
        key = call(KRNL_VIEW_KEY);
        if (KRNL_REQUEST.count == KRNL_WINDOW_CLOSE) return 0;
        if (key == CH_F7) {
            KRNL_REQUEST.x = KRNL_BAR_OPEN;
            call(KRNL_BAR_MENU);
        }
        if (key == CH_F7 || KRNL_REQUEST.count == KRNL_SESSION_RESUMED) {
            frame = 1;
            KRNL_REQUEST.style = 0;
            call(KRNL_INPUT_MODE);
            mode = KRNL_REQUEST.x;
            continue;
        }
        if (KRNL_REQUEST.count == KRNL_VIEW_CLICK) {
            if (KRNL_REQUEST.x < left || KRNL_REQUEST.x >= left + LIST_WIDTH) continue;
            row = KRNL_REQUEST.y - top;
            if (row == SAVE_ROW) selected = SAVE_ITEM;
            else if (row >= FIRST_ROW && row < FIRST_ROW + SAVE_ITEM) selected = row - FIRST_ROW;
            else continue;
            key = CH_ENTER;
        }
        if (key == CH_CURS_UP) selected = selected ? selected - 1 : SAVE_ITEM;
        else if (key == CH_CURS_DOWN) selected = selected == SAVE_ITEM ? 0 : selected + 1;
        else if (key == CH_ENTER || key == 10 || key == ' ') {
            if (selected == SAVE_ITEM) {
                status = save_default() ? " Default saved on A:" : " Cannot save control.cfg on A:";
            } else {
                KRNL_REQUEST.x = selected;
                KRNL_REQUEST.style = 1;
                if (call(KRNL_INPUT_MODE)) {
                    mode = selected;
                    status = " Input mode applied";
                }
            }
        }
    }
}
