/* Bank 1 backing store. It travels with the CMDP when the kernel swaps it.
 * Accumulate output until input is needed, sending only changed spans. */
#define COLS KRNL_VIEW_WIDTH
#define ROWS KRNL_VIEW_HEIGHT
/* The Shell's private copy is swapped with its session. During a utility
 * call the top 4 KiB of Bank 1 survive both program loads. Applications
 * may overwrite that space, so only import it after a utility returns. */
typedef struct {
    unsigned char chars[ROWS][COLS], ink[ROWS][COLS], x, y;
} ShellSurface;
typedef char surface_fits[sizeof(ShellSurface) <= CMDP_BANK1_END - SHELL_SURFACE_START ? 1 : -1];
#define shared_surface (*(ShellSurface*)SHELL_SURFACE_START)
#ifdef SHELL_UTILITY
#define surface shared_surface
#else
static ShellSurface surface;
#endif
#define cells (surface.chars)
#define colors (surface.ink)
#define cx (surface.x)
#define cy (surface.y)
static unsigned char left[ROWS], right[ROWS], cursor_on;

static void invalidate_view(void)
{
    memset(left, 0, ROWS);
    memset(right, COLS, ROWS);
}

static void clear_view(void)
{
    cx = cy = 0;
    memset(cells, ' ', sizeof(cells));
    memset(colors, KRNL_TUI_TEXT, sizeof(colors));
    invalidate_view();
}

static void next_row(void)
{
    cx = 0;
    if (++cy < ROWS) return;
    --cy;
    memmove(cells, cells[1], sizeof(cells) - COLS);
    memmove(colors, colors[1], sizeof(colors) - COLS);
    memset(cells[cy], ' ', COLS);
    memset(colors[cy], KRNL_TUI_TEXT, COLS);
    invalidate_view();
}

static void emit_cell(unsigned char ch, unsigned char style)
{
    if (cx < left[cy]) left[cy] = cx;
    cells[cy][cx] = ch;
    colors[cy][cx] = style;
    if (++cx > right[cy]) right[cy] = cx;
    if (cx == COLS) next_row();
}

static void flush_view(void)
{
    unsigned char x, y, end, style;

    for (y = 0; y < ROWS; ++y) {
        for (x = left[y]; x < right[y]; x = end) {
            style = colors[y][x];
            end = x + 1;
            while (end < right[y] && colors[y][end] == style) ++end;
            KRNL_REQUEST.x = x;
            KRNL_REQUEST.y = y;
            KRNL_REQUEST.style = style;
            KRNL_REQUEST.count = end - x;
            memcpy(KRNL_REQUEST.data, cells[y] + x, end - x);
            gate(KRNL_VIEW_DRAW);
        }
        left[y] = COLS;
        right[y] = 0;
    }
    KRNL_REQUEST.style = 1;
    KRNL_REQUEST.x = cx + 1;
    KRNL_REQUEST.y = cy + 2;
    gate(KRNL_CONSOLE_POSITION);
    KRNL_REQUEST.style = 2;
    KRNL_REQUEST.x = cursor_on;
    gate(KRNL_CONSOLE_POSITION);
}

#ifndef SHELL_UTILITY
static void repaint(void)
{
    gate(KRNL_SHELL_FRAME);
    invalidate_view();
}

static void call(unsigned char op)
{
    unsigned char i, ch;
    switch (op) {
        case KRNL_CONSOLE_CLEAR:
            clear_view();
            return;
        case KRNL_CONSOLE_POSITION:
            if (!KRNL_REQUEST.style) {
                KRNL_REQUEST.x = cx;
                KRNL_REQUEST.y = cy;
            } else if (KRNL_REQUEST.style == 2) cursor_on = KRNL_REQUEST.x;
            else if (KRNL_REQUEST.x < COLS && KRNL_REQUEST.y < ROWS) {
                cx = KRNL_REQUEST.x;
                cy = KRNL_REQUEST.y;
            }
            return;
        case KRNL_CONSOLE_DRAW:
            if (KRNL_REQUEST.x >= COLS || KRNL_REQUEST.y >= ROWS) return;
            cx = KRNL_REQUEST.x;
            cy = KRNL_REQUEST.y;
            for (i = 0; i < KRNL_REQUEST.count; ++i) {
                ch = KRNL_REQUEST.data[i];
                emit_cell((ch & 127) < 32 ? ' ' : ch, KRNL_REQUEST.style);
            }
            return;
        case KRNL_CONSOLE_WRITE:
            for (i = 0; i < KRNL_REQUEST.count; ++i) {
                ch = KRNL_REQUEST.data[i];
                if (!KRNL_REQUEST.style && ch == '\r') cx = 0;
                else if (!KRNL_REQUEST.style && ch == '\n') next_row();
                else if ((ch & 127) >= 32) emit_cell(ch, KRNL_TUI_TEXT);
            }
            return;
        case KRNL_KEY_READ:
        case KRNL_SHELL_KEY:
            for (;;) {
                flush_view();
                gate(KRNL_SHELL_KEY);
                if (!KRNL_REQUEST.count) return;
                repaint();
            }
        default:
            gate(op);
    }
}

#endif
