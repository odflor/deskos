#ifndef DESKOS_DESKTOP_ABI_H
#define DESKOS_DESKTOP_ABI_H

/* Additive desktop protocol over the ABI 1 mailbox. Query before use.
 * result = 1 on success, 0 for unsupported or invalid requests.
 * Coordinates and offsets are zero based, dimensions exclude borders. */
#define KRNL_DESKTOP_REVISION 1
#define KRNL_VIEW_WIDTH 78
#define KRNL_VIEW_HEIGHT 21
#define KRNL_STATUS_ROW 24
#define KRNL_VIEW_BYTES (2u * KRNL_VIEW_WIDTH * KRNL_VIEW_HEIGHT)

enum deskosk_desktop_operation {
    KRNL_DESKTOP_QUERY = 0x70, /* x/y virtual size, style revision, count capability bits */
    KRNL_VIEW_DRAW,   /* x/y virtual origin, style as CONSOLE_DRAW, count clipped on return */
    KRNL_STATUS_DRAW, /* x column, style and count as VIEW_DRAW, ignores y */
    KRNL_EVENT_POLL,  /* style event, x key/menu ID or width, y height, count = payload size */
    KRNL_WINDOW_INFO, /* x/y visible size, data[0..1] scroll origin, data[2..3] screen origin, style flags */
    KRNL_WINDOW_SET,  /* x/y initial size, data[0..3] minW,minH,maxW,maxH, style flags */
    KRNL_MENU_SET,    /* x group, y command ID, count PETSCII label bytes, 0 clears item */
    KRNL_GAME_ENTER,  /* full screen, no swap, suspend music */
    KRNL_GAME_LEAVE,  /* restore desktop resources */
    KRNL_VIEW_FOCUS   /* x/y: reveal a three-column tracker cell, result: view changed */
};
#define KRNL_CAP_VIEW      0x01
#define KRNL_CAP_STATUS    0x02
#define KRNL_CAP_KEY_EVENT 0x04
#define KRNL_CAP_WINDOWS   0x08
#define KRNL_CAP_MENU      0x10
#define KRNL_CAP_GAME      0x20
#define KRNL_CAP_POINTER   0x40
#define KRNL_CAP_CLIP      0x80
#define KRNL_WIN_RESIZABLE 1
#define KRNL_WIN_ADAPTIVE  2
#define KRNL_WIN_MAXIMIZED 4
#define KRNL_WIN_MINIMIZED 8
enum deskosk_event {
    KRNL_EVENT_NONE, KRNL_EVENT_KEY, KRNL_EVENT_REDRAW, KRNL_EVENT_RESIZE,
    KRNL_EVENT_CLOSE, KRNL_EVENT_MENU, KRNL_EVENT_POINTER, KRNL_EVENT_FOCUS,
    KRNL_EVENT_BLUR, KRNL_EVENT_RESUME, KRNL_EVENT_SCROLL
};

#endif
