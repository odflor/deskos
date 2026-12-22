#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "deskosk-context.h"
#include "deskosk-internal.h"
#include "deskosk-swap.h"
#include "reu.h"

#define SHIFT_FLAGS (*(volatile unsigned char*)0xD3)
#define C128_ALT 0x08
#define C128_TAB 0x09
#define CTRL_Y 0x19
#define MENU_WIDTH 30
#define MENU_X WINDOWS_X
#define SEPARATOR 256
#define SESSION_CANCEL 257
#define SESSION_DESKTOP 258
#define WINDOW_FLAGS deskosk_context[KRNL_CONTEXT_DEVICE + 1 + 4]
#define WINDOW_FIRST 259
#define WINDOW_MINIMIZE (WINDOW_FIRST + 3)

/* Leave A-D and M available for drive selection. */
const char menu_keys[] = "1234567890efghij";
static const char digits[] = "0123456789abcdef";
static unsigned int pending_target;
static unsigned int active_ram_size;
static char active_root[12];

void krnl_session_set_program(const char* name, unsigned int size)
{
    unsigned char length = strcspn(name, ".");

    if (length >= sizeof(active_root)) length = sizeof(active_root) - 1;
    krnl_window_reset();
    memcpy(active_root, name, length);
    active_root[length] = 0;
    active_ram_size = size;
}

unsigned char krnl_session_hotkey(unsigned char key)
{
    return key == CTRL_Y || (key == C128_TAB && (SHIFT_FLAGS & C128_ALT));
}

static unsigned char session_disk_busy(void)
{
    if (!krnl_disk_busy()) return 0;
    krnl_status_error(TXT_SESSION_CLOSE_FILES);
    return 1;
}

static unsigned char session_entry(unsigned char slot)
{
    krnl_reu_dir_read(slot);
    return *reu_dir_name && reu_dir_type == KRNL_SWAP_TYPE;
}

static void remove_session(unsigned char slot)
{
    krnl_reu_delete(slot + 1);
}

static void draw_session(unsigned int target, unsigned char y, unsigned char selected, unsigned char first)
{
    char name[29];
    unsigned char length;
    const char* label = "Desktop                  [d]";
    if (target == SEPARATOR) {
        textcolor(KRNL_TUI_POPUP);
        gotoxy(MENU_X, y);
        cputc(0xAB);
        chline(MENU_WIDTH - 2);
        cputc(0xB3);
        return;
    }

    if (target >= WINDOW_FIRST) label = krnl_window_label(target - WINDOW_FIRST);
    else if (target != SESSION_DESKTOP) {
        krnl_reu_dir_read(target);
        strcpy(name, reu_dir_name);
        length = strcspn(name, ".");
        memset(name + length, ' ', 25 - length);
        name[25] = '[';
        name[26] = menu_keys[y - 2 - first];
        name[27] = ']';
        name[28] = 0;
        label = name;
    }
    krnl_tui_text_span(MENU_X + 1, y, MENU_WIDTH - 2,
                      KRNL_TUI_POPUP | (selected ? 0x80 : 0), (const unsigned char*)label);
}

/* Cache only verified slots. The names and payloads remain on M:. */
unsigned char sessions_dirty = 1;
static unsigned char slots[16], slot_count;

void krnl_index_sessions(void)
{
    unsigned char slot, i, kept = 0;
    if (!sessions_dirty) return;
    /* Keep the stacking order even when M: reuses a lower directory slot. */
    for (i = 0; i < slot_count; ++i) {
        slot = slots[i];
        if (slot < reu_slots && session_entry(slot) && krnl_swap_available(slot, KRNL_CONTEXT_SIZE))
            slots[kept++] = slot;
    }
    slot_count = kept;
    for (slot = 0; slot < reu_slots && slot_count < 16; ++slot)
        if (session_entry(slot) && !memchr(slots, slot, kept) && krnl_swap_available(slot, KRNL_CONTEXT_SIZE))
            slots[slot_count++] = slot;
    sessions_dirty = 0;
}

/* Compose only the saved rectangle, never its former neighbours. */
extern unsigned char krnl_top;
void krnl_paint_sessions(void)
{
    unsigned char i, slot;
    krnl_index_sessions();
    for (i = 0; i < slot_count; ++i) {
        slot = slots[i] + 1;
        if (!krnl_reu_file_transfer(slot, 16 + KRNL_CONTEXT_DEVICE + 1, krnl_menu_planes, 5, 0x91) ||
            (krnl_menu_planes[4] & KRNL_WIN_MINIMIZED) || !krnl_menu_planes[1] ||
            krnl_menu_planes[0] + krnl_menu_planes[2] > 78 || krnl_menu_planes[1] + krnl_menu_planes[3] > 22) continue;
        if (!krnl_image(slot, 0x91)) continue;
        krnl_top = krnl_menu_planes[1];
        krnl_erase_menu(krnl_menu_planes[0], krnl_menu_planes[2] + 2, krnl_menu_planes[3] + 2);
    }
}

static unsigned int select_session(unsigned char from_app)
{
    unsigned int targets[21];
    unsigned char slot, count = 0;
    unsigned char selected = 0, previous, key, y, first;

    if (from_app && krnl_window_enabled()) {
        for (slot = 0; slot < 4; ++slot) targets[count++] = WINDOW_FIRST + slot;
    } else if (from_app) targets[count++] = SESSION_DESKTOP;
    krnl_index_sessions();
    if (count && slot_count) targets[count++] = SEPARATOR;
    first = count;
    for (slot = 0; slot < slot_count; ++slot) targets[count++] = slots[slot];
    y = 1;
    krnl_tui_text_span(MENU_X, 0, 9, COLOR_YELLOW | 128, (const unsigned char*)" Windows");
    if (!count) {
        krnl_tui_box(MENU_X, y, MENU_WIDTH, 3, 0, "");
        cputsxy(MENU_X + 2, 2, "No open windows");
        krnl_status(" No open windows");
    } else {
        krnl_status(" Windows");
        krnl_tui_box(MENU_X, y, MENU_WIDTH, count + 2, 0, "");
        for (slot = 0; slot < count; ++slot)
            draw_session(targets[slot], y + 1 + slot, slot == selected, first);
    }

    for (;;) {
        previous = selected;
        key = krnl_pick(MENU_X, MENU_WIDTH, count, &selected);
        if (count && targets[selected] == SEPARATOR) { selected = previous; continue; }
        if (from_app && krnl_window_enabled()) {
            slot = krnl_window_shortcut(key);
            if (slot != 255) return WINDOW_FIRST + slot;
        } else if (from_app && key == 'd') return SESSION_DESKTOP;
        for (slot = 0; slot < slot_count; ++slot)
            if (key == menu_keys[slot]) return targets[first + slot];
        if (key == CH_CURS_LEFT || key == CH_CURS_RIGHT) {
            krnl_menu_arrow = key;
            return SESSION_CANCEL;
        }
        if (key == CH_ESC || key == CH_F7) return SESSION_CANCEL;
        if (!count) continue;
        if (key == CH_ENTER || key == 10) return targets[selected];
        do {
            if (key == CH_CURS_UP) selected = selected ? selected - 1 : count - 1;
            if (key == CH_CURS_DOWN && ++selected == count) selected = 0;
        } while (targets[selected] == SEPARATOR);
        if (previous != selected) {
            draw_session(targets[previous], y + 1 + previous, 0, first);
            draw_session(targets[selected], y + 1 + selected, 1, first);
        }
    }
}

static unsigned char confirm(void)
{
    unsigned char key;

    do {
        key = cgetc();
    } while (key != DESKOS_YES_LOWER && key != DESKOS_YES_UPPER && key != 'n' && key != 'N' && key != CH_ESC);
    return key == DESKOS_YES_LOWER || key == DESKOS_YES_UPPER;
}

static void exit_text(const char* text)
{
    if (!utility_active) { cputs(text); return; }
    KRNL_REQUEST.count = strlen(text);
    memcpy(KRNL_REQUEST.data, text, KRNL_REQUEST.count);
    krnl_frame_write();
}

unsigned char krnl_session_confirm_exit(const char* question)
{
    unsigned char slot, found = 0;

    if (!mounted) return 1;
    for (slot = 0; slot < reu_slots; ++slot) {
        if (!session_entry(slot)) continue;
        if (!found) exit_text(TXT_SESSION_SUSPENDED);
        found = 1;
        exit_text(reu_dir_name);
        exit_text("\r\n");
    }
    if (!found) return 1;
    exit_text(TXT_SESSION_EXIT_WARNING);
    exit_text(question);
    found = confirm();
    exit_text("\r\n");
    return found;
}

enum destination { CHOOSE, CHILD, DESKTOP, MINIMIZE };

static void suspend_to(unsigned char dest)
{
    char name[17], *suffix;
    unsigned char i, count;
    unsigned int target;

    if (utility_active) return;
    if (!mounted) {
        krnl_status_error(reu_slots ? TXT_SESSION_UNFORMATTED
                                     : TXT_SESSION_REU_REQUIRED);
        return;
    }
    if (session_disk_busy()) return;
    target = dest == CHOOSE ? select_session(1) : SESSION_DESKTOP;
    if (target == SESSION_CANCEL) return;
    if (target == WINDOW_MINIMIZE) { dest = MINIMIZE; target = SESSION_DESKTOP; }
    else if (target >= WINDOW_FIRST) {
        krnl_window_change(target - WINDOW_FIRST);
        return;
    }
    krnl_index_sessions();
    count = slot_count;
    if (dest == CHILD) krnl_menu_save();
    strcpy(name, active_root);
    suffix = name + strlen(name);
    strcpy(suffix, "0.swp");
    for (i = 0; count < 16 && i < 16; ++i) {
        *suffix = digits[i];
        if (!krnl_reu_find(name)) {
            krnl_bank1_capture_context();
            if (dest == MINIMIZE) WINDOW_FLAGS |= KRNL_WIN_MINIMIZED;
            deskosk_context[KRNL_CONTEXT_DEVICE] = KRNL_REQUEST.device;
            if (!krnl_swap_save(name, deskosk_context, KRNL_CONTEXT_SIZE, active_ram_size)) {
                pending_target = dest == CHILD ? krnl_reu_find(name) - 1 : target;
                bank1_suspend_pending = 1;
                return;
            }
            WINDOW_FLAGS &= ~KRNL_WIN_MINIMIZED;
            break;
        }
    }
    krnl_status_error(TXT_SESSION_CHECK_SPACE);
}

void krnl_session_suspend(void)
{
    suspend_to(CHOOSE);
}

void krnl_minimize(void)
{
    suspend_to(MINIMIZE);
}

void krnl_session_desktop(void)
{
    suspend_to(DESKTOP);
}

unsigned char krnl_session_launch(void)
{
    suspend_to(CHILD);
    return bank1_suspend_pending ? pending_target + 1 : 0;
}

unsigned char krnl_program_slot(const char* root)
{
    unsigned char slot, length = strlen(root);
    if (!mounted) return 0;
    krnl_index_sessions();
    for (slot = 0; slot < slot_count; ++slot)
        if (session_entry(slots[slot]) && !strncmp(reu_dir_name, root, length) &&
            strlen(reu_dir_name) == length + 5) return slots[slot] + 1;
    return 0;
}

static void resume_session(unsigned int slot)
{
    unsigned char device, length;
    char name[17];

    if (slot >= reu_slots || session_disk_busy()) return;
    krnl_reu_dir_read(slot);
    if (!*reu_dir_name || reu_dir_type != KRNL_SWAP_TYPE) return;
    strcpy(name, reu_dir_name);
    length = strcspn(name, ".");
    if (length < 2 || length > sizeof(active_root)) return;

    krnl_bank1_prepare(8);
    if (krnl_swap_restore(name, deskosk_context, KRNL_CONTEXT_SIZE, &active_ram_size) ||
        deskosk_context[1] != 0x4e) {
        krnl_bank1_finish();
        krnl_status_error(TXT_SESSION_INVALID);
        return;
    }
    WINDOW_FLAGS &= ~KRNL_WIN_MINIMIZED;
    device = deskosk_context[KRNL_CONTEXT_DEVICE];
    if (device && (device < 8 || device > 11)) {
        krnl_bank1_finish();
        krnl_status_error(TXT_SESSION_INVALID);
        return;
    }
    name[length - 1] = 0;
    strcpy(active_root, name);
    remove_session(slot);
    krnl_index_sessions();
    KRNL_REQUEST.device = device;
    KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
    krnl_keyboard_editor_keys(1);
    /* A utility leaves the caller frame intact. Only its client area and
     * the transfer status need refreshing before the next prompt. */
    if (utility_active) {
        shell_active = 1;
        krnl_status(" Command shell");
    }
    KRNL_REQUEST.result = utility_active;
    utility_active = 0;
    /* Shell resumes its saved bar. Editors redraw their own frame. */
    windows_x = FILE_X;
    krnl_bank1_resume();
    shell_active = 0;
    krnl_keyboard_editor_keys(0);
    krnl_bank1_finish();
}

unsigned char krnl_session_menu(void)
{
    if (session_disk_busy()) return 2;
    if (!mounted) {
        krnl_status_error(TXT_SESSION_NOT_MOUNTED);
        return 2;
    }
    pending_target = select_session(0);
    krnl_erase_menu(MENU_X, MENU_WIDTH, slot_count ? slot_count + 3 : 4);
    if (KRNL_REQUEST.count) return 2;
    return pending_target < reu_slots;
}

void krnl_session_switch_pending(void)
{
    resume_session(pending_target);
}

void krnl_return_to_shell(unsigned char slot)
{
    if (slot) resume_session(slot - 1);
}
