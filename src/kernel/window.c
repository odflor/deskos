#include <conio.h>
#include <string.h>
#include "deskosk-internal.h"
#include "deskosk-context.h"

/* This record is part of the suspended instance, immediately after device. */
typedef struct {
    unsigned char x, y, w, h, flags, minw, minh, maxw, maxh;
    unsigned char oldx, oldy, oldw, oldh, sx, sy;
} Window;
#define win (*(Window*)(deskosk_context + KRNL_CONTEXT_DEVICE + 1))
typedef char check_window_size[sizeof(Window) == KRNL_WINDOW_BYTES ? 1 : -1];

static void remember(void)
{
    win.oldx = win.x;
    win.oldy = win.y;
    win.oldw = win.w;
    win.oldh = win.h;
}

static void maximize(void)
{
    remember();
    win.w = win.maxw;
    win.h = win.maxh;
    win.x = (KRNL_VIEW_WIDTH - win.w) / 2;
    win.y = (KRNL_VIEW_HEIGHT - win.h) / 2 + 1;
    win.sx = win.sy = 0;
    win.flags |= KRNL_WIN_MAXIMIZED;
}

static void restore(void)
{
    win.x = win.oldx;
    win.y = win.oldy;
    win.w = win.oldw;
    win.h = win.oldh;
    win.flags &= ~KRNL_WIN_MAXIMIZED;
}

void krnl_window_reset(void)
{
    memset(&win, 0, sizeof(win));
    win.y = 1;
    win.w = KRNL_VIEW_WIDTH;
    win.h = KRNL_VIEW_HEIGHT;
}

void krnl_window_info(void)
{
    KRNL_REQUEST.x = win.w;
    KRNL_REQUEST.y = win.h;
    KRNL_REQUEST.style = win.flags;
    KRNL_REQUEST.data[0] = win.sx;
    KRNL_REQUEST.data[1] = win.sy;
    KRNL_REQUEST.data[2] = win.x + 1;
    KRNL_REQUEST.data[3] = win.y + 1;
    KRNL_REQUEST.result = 1;
}

void krnl_window_set(void)
{
    unsigned char flags = KRNL_REQUEST.style;
    unsigned char* bounds = KRNL_REQUEST.data;
    if ((flags & KRNL_WIN_MINIMIZED) && (flags & KRNL_WIN_MAXIMIZED)) return;
    if (bounds[0] < 18 || bounds[1] < 3 ||
        bounds[2] > KRNL_VIEW_WIDTH || bounds[3] > KRNL_VIEW_HEIGHT ||
        KRNL_REQUEST.x < bounds[0] || KRNL_REQUEST.y < bounds[1] ||
        KRNL_REQUEST.x > bounds[2] || KRNL_REQUEST.y > bounds[3]) return;
    krnl_window_reset();
    memcpy(&win.minw, bounds, 4);
    win.flags = flags & (KRNL_WIN_ADAPTIVE | KRNL_WIN_RESIZABLE);
    win.w = KRNL_REQUEST.x;
    win.h = KRNL_REQUEST.y;
    win.x = (KRNL_VIEW_WIDTH - win.w) / 2;
    win.y = (KRNL_VIEW_HEIGHT - win.h) / 2 + 1;
    if (flags & KRNL_WIN_MAXIMIZED) maximize();
    krnl_window_info();
    if (flags & KRNL_WIN_MINIMIZED) krnl_minimize();
}

unsigned char krnl_window_enabled(void)
{
    return win.flags & KRNL_WIN_RESIZABLE;
}

const char* krnl_window_label(unsigned char item)
{
    if (!item) return win.flags & KRNL_WIN_MAXIMIZED ? "Restore               Ctrl+F" : "Maximize              Ctrl+F";
    if (item == 1) return "Move                  Ctrl+L";
    if (item == 2) return "Resize                Ctrl+E";
    return "Minimize              Ctrl+N";
}

unsigned char krnl_window_shortcut(unsigned char key)
{
    if (key == 6) return 0; /* Ctrl+F */
    if (key == 12) return 1; /* Ctrl+L */
    if (key == 5) return 2;  /* Ctrl+E */
    if (key == 14) return 3; /* Ctrl+N */
    return 255;
}

static void drag_outline(unsigned char x, unsigned char y, unsigned char w, unsigned char h);

void krnl_window_change(unsigned char item)
{
    Window before;
    unsigned char key, size = item == 2;
    if (!item) {
        if (win.flags & KRNL_WIN_MAXIMIZED) restore();
        else maximize();
        return;
    }
    before = win;
    if (win.flags & KRNL_WIN_MAXIMIZED) {
        if (size) win.flags &= ~KRNL_WIN_MAXIMIZED;
        else restore();
    }
    /* Dismiss Windows once, then toggle only the dotted preview. */
    krnl_menu_restore();
    krnl_status(size ? " Resizing window" : " Moving window");
    for (;;) {
        drag_outline(win.x, win.y, win.w, win.h);
        key = cgetc();
        drag_outline(win.x, win.y, win.w, win.h);
        if (key == CH_ESC) { win = before; return; }
        if (key == CH_ENTER || key == 10) break;
        if (size) {
            if (key == CH_CURS_LEFT && win.w > win.minw) --win.w;
            if (key == CH_CURS_UP && win.h > win.minh) --win.h;
            if (key == CH_CURS_RIGHT && win.w < win.maxw) ++win.w;
            if (key == CH_CURS_DOWN && win.h < win.maxh) ++win.h;
        } else {
            if (key == CH_CURS_LEFT && win.x) --win.x;
            if (key == CH_CURS_UP && win.y > 1) --win.y;
            if (key == CH_CURS_RIGHT) ++win.x;
            if (key == CH_CURS_DOWN) ++win.y;
        }
        if (win.x + win.w > KRNL_VIEW_WIDTH) win.x = KRNL_VIEW_WIDTH - win.w;
        if (win.y + win.h > KRNL_VIEW_HEIGHT + 1) win.y = KRNL_VIEW_HEIGHT + 1 - win.h;
    }
    if (size) win.sx = win.sy = 0;
}

/* A fixed grid scrolls to keep the selected cell in view. */
void krnl_window_focus(void)
{
    unsigned char x = KRNL_REQUEST.x, y = KRNL_REQUEST.y;
    unsigned char sx = win.sx, sy = win.sy;
    if (x > KRNL_VIEW_WIDTH - 3 || y >= KRNL_VIEW_HEIGHT) return;
    if (x < sx) sx = x;
    if (x + 3 > sx + win.w) sx = x + 3 - win.w;
    if (y < sy) sy = y;
    if (y >= sy + win.h) sy = y + 1 - win.h;
    KRNL_REQUEST.result = sx != win.sx || sy != win.sy;
    win.sx = sx;
    win.sy = sy;
}

void krnl_window_span(void)
{
    int x = (int)KRNL_REQUEST.x - win.sx;
    int y = (int)KRNL_REQUEST.y - win.sy;
    unsigned char count = KRNL_REQUEST.count, skip = 0, i;
    KRNL_REQUEST.count = 0;
    if (count > KRNL_BUFFER_SIZE || y < 0 || y >= win.h || x >= win.w) return;
    if (x < 0) {
        skip = -x;
        if (skip >= count) return;
        count -= skip;
        x = 0;
    }
    if (count > win.w - x) count = win.w - x;
    for (i = 0; i < count; ++i)
        if ((KRNL_REQUEST.data[skip+i] & 127) < 32) return;
    krnl_tui_text_span(win.x + 1 + x, win.y + 1 + y, count,
                      KRNL_REQUEST.style, KRNL_REQUEST.data + skip);
    KRNL_REQUEST.count = count;
    KRNL_REQUEST.result = 1;
}

void krnl_window_icons(void)
{
    textcolor(COLOR_CYAN);
    revers(1);
    cputsxy(win.x + 1, win.y, "[X]");
    cputsxy(win.x + win.w - 5, win.y,
            win.flags & KRNL_WIN_MAXIMIZED ? "[-][=]" : "[-][+]");
    cputcxy(win.x + win.w + 1, win.y + win.h + 1, '/');
    revers(0);
}

static unsigned char bound(int v, unsigned char lo, unsigned char hi)
{
    if (v < lo) return lo;
    return v > hi ? hi : v;
}

/* Invert alternating cells twice to erase the outline without repainting
 * the application or changing its viewport during a drag or keyboard preview. */
static void drag_outline(unsigned char x, unsigned char y, unsigned char w, unsigned char h)
{
    unsigned top = y * 80 + x;
    unsigned bottom = top + (h + 1) * 80;
    unsigned char i;
    for (i = 0; i <= w + 1; i += 2) {
        invert_cell(top + i);
        invert_cell(bottom + i);
    }
    for (top += 80; top < bottom; top += 160) {
        invert_cell(top);
        invert_cell(top + w + 1);
    }
}

static void drag_resize(void)
{
    unsigned char w = win.w, h = win.h, key;
    unsigned char maxw = KRNL_VIEW_WIDTH - win.x;
    unsigned char maxh = KRNL_VIEW_HEIGHT + 1 - win.y;
    if (maxw > win.maxw) maxw = win.maxw;
    if (maxh > win.maxh) maxh = win.maxh;
    for (;;) {
        drag_outline(win.x, win.y, w, h);
        key = krnl_input(1);
        drag_outline(win.x, win.y, w, h);
        if (key == CH_ESC) return;
        /* The release sample may also include the final movement. */
        w = bound((int)px - win.x - 1, win.minw, maxw);
        h = bound((int)py - win.y - 1, win.minh, maxh);
        if (key == CH_ENTER) break;
    }
    if (w == win.w && h == win.h) return;
    win.flags &= ~KRNL_WIN_MAXIMIZED;
    win.w = w;
    win.h = h;
    win.sx = win.sy = 0;
}

static void drag_move(void)
{
    unsigned char offset = px - win.x;
    unsigned char x = win.x, y = win.y, key;
    if (win.flags & KRNL_WIN_MAXIMIZED) return;
    for (;;) {
        drag_outline(x, y, win.w, win.h);
        key = krnl_input(1);
        drag_outline(x, y, win.w, win.h);
        if (key == CH_ESC) return;
        x = bound((int)px - offset, 0, KRNL_VIEW_WIDTH - win.w);
        y = bound(py, 1, KRNL_VIEW_HEIGHT + 1 - win.h);
        if (key == CH_ENTER) break;
    }
    win.x = x;
    win.y = y;
}

unsigned char pointer_group;

unsigned char krnl_window_key(unsigned char caret)
{
    unsigned char key, dx;
    unsigned pos = wherey() * 80 + wherex();
    pointer_group = 0;
    for (;;) {
        if (caret) invert_cell(pos);
        key = krnl_input(0);
        if (caret) invert_cell(pos);
        /* Ctrl+W activates the same close button as pointer input. */
        if (key == 0x17) break;
        dx = krnl_window_shortcut(key);
        if (dx != 255) {
            if (dx == 3) krnl_minimize();
            else {
                if (dx) krnl_menu_save();
                krnl_window_change(dx);
            }
            KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
            return 0;
        }
        if (key) return key;
        if (!py) {
            if (px < FILE_X) return 7;
            if (px >= WINDOWS_X && px < HELP_X) return 25;
            if (px >= HELP_X && px < HELP_END) krnl_app_menu(2, 0);
            else if ((px >= FILE_X && px < WINDOWS_X) || px >= 69) {
                if (px >= SECOND_X && px < WINDOWS_X) pointer_group = px >= RUN_X ? 2 : 1;
                return CH_F7;
            }
            else continue;
        } else {
            dx = px - win.x;
            if (KRNL_REQUEST.operation == KRNL_VIEW_KEY && dx && dx <= win.w &&
                py > win.y && py <= win.y + win.h) {
                KRNL_REQUEST.x = dx - 1;
                KRNL_REQUEST.y = py - win.y - 1;
                KRNL_REQUEST.count = KRNL_VIEW_CLICK;
                return 0;
            }
            if (py == win.y && dx && dx <= win.w) {
                if (dx <= 3) break;
                if (dx >= win.w - 2) krnl_window_change(0);
                else if (dx >= win.w - 5) krnl_minimize();
                else drag_move();
            } else if (dx == win.w + 1 && py == win.y + win.h + 1)
                drag_resize();
            else continue;
        }
        KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
        return 0;
    }
    KRNL_REQUEST.count = KRNL_WINDOW_CLOSE;
    return 0;
}
