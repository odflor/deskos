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
#define MENU_X ((KRNL_TUI_WIDTH - MENU_WIDTH) / 2)
#define SESSION_DISCARD 256
#define SESSION_CANCEL 257
#define SESSION_DESKTOP 258

static const char digits[] = "0123456789abcdef";
static unsigned int pending_target;
static unsigned int active_ram_size;
static char active_root[12];

void krnl_session_set_program(const char* name, unsigned int size)
{
    unsigned char length = strcspn(name, ".");

    if (length >= sizeof(active_root)) length = sizeof(active_root) - 1;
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

static void draw_session(unsigned int target, unsigned char y, unsigned char selected)
{
    char name[17];
    const char* label = "Desktop";

    if (target == SESSION_DISCARD) label = TXT_SESSION_DISCARD;
    else if (target != SESSION_DESKTOP) {
        krnl_reu_dir_read(target);
        strcpy(name, reu_dir_name);
        name[strcspn(name, ".")] = 0;
        label = name;
    }
    krnl_tui_text_span(MENU_X + 1, y, MENU_WIDTH - 2,
                      KRNL_TUI_POPUP | (selected ? 0x80 : 0), (const unsigned char*)label);
}

static unsigned int choose_session(unsigned char from_app, unsigned char discard)
{
    unsigned int targets[18];
    unsigned char slot, count = 0;
    unsigned char selected = 0, previous, key, y;

    if (from_app) {
        targets[count++] = SESSION_DESKTOP;
    }
    for (slot = 0; slot < reu_slots; ++slot) {
        if (!session_entry(slot) ||
            (!discard && !krnl_swap_available(slot, KRNL_CONTEXT_SIZE))) continue;
        if (count == 17) break;
        targets[count++] = slot;
    }
    if (!discard) {
        targets[count++] = SESSION_DISCARD;
    }
    if (!count) {
        cputs("\r\n" TXT_SESSION_EMPTY);
        KRNL_REQUEST.count = 1;
        return SESSION_CANCEL;
    }

    y = (24 - count - 6) / 2;
    krnl_tui_box(MENU_X, y, MENU_WIDTH, count + 6,
                 discard ? TXT_SESSION_DISCARD_TITLE : TXT_SESSION_SWITCH_TITLE, TXT_PICK_KEYS);
    for (slot = 0; slot < count; ++slot)
        draw_session(targets[slot], y + 3 + slot, slot == selected);

    for (;;) {
        key = cgetc();
        if (key == CH_ENTER || key == 10) return targets[selected];
        if (key == CH_ESC) return SESSION_CANCEL;
        previous = selected;
        if (key == CH_CURS_UP) selected = selected ? selected - 1 : count - 1;
        if (key == CH_CURS_DOWN && ++selected == count) selected = 0;
        if (previous != selected) {
            draw_session(targets[previous], y + 3 + previous, 0);
            draw_session(targets[selected], y + 3 + selected, 1);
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

static unsigned int select_session(unsigned char from_app)
{
    unsigned int slot = choose_session(from_app, 0);

    if (slot != SESSION_DISCARD) return slot;
    slot = choose_session(0, 1);
    if (slot < reu_slots && session_entry(slot)) {
        krnl_tui_box(MENU_X, 10, MENU_WIDTH, 5, TXT_SESSION_ASK_DISCARD, TXT_YES_NO_KEYS);
        if (confirm()) remove_session(slot);
    }
    return SESSION_CANCEL;
}

void krnl_session_boot_notice(void)
{
    unsigned char slot;

    if (!mounted) return;
    for (slot = 0; slot < reu_slots; ++slot) {
        if (session_entry(slot) && krnl_swap_available(slot, KRNL_CONTEXT_SIZE)) {
            cputs(TXT_SESSION_RECOVERABLE);
            return;
        }
    }
}

unsigned char krnl_session_confirm_exit(const char* question)
{
    unsigned char slot, found = 0;

    if (!mounted) return 1;
    for (slot = 0; slot < reu_slots; ++slot) {
        if (!session_entry(slot)) continue;
        if (!found) cputs(TXT_SESSION_SUSPENDED);
        found = 1;
        cputs(reu_dir_name);
        cputs("\r\n");
    }
    if (!found) return 1;
    cputs(TXT_SESSION_EXIT_WARNING);
    cputs(question);
    found = confirm();
    cputs("\r\n");
    return found;
}

enum destination { CHOOSE, CHILD, DESKTOP };

static void suspend_to(unsigned char dest)
{
    char name[17], *suffix;
    unsigned char i, slot, count = 0;
    unsigned int target;

    if (!mounted) {
        krnl_status_error(reu_slots ? TXT_SESSION_UNFORMATTED
                                     : TXT_SESSION_REU_REQUIRED);
        return;
    }
    if (session_disk_busy()) return;
    target = dest == CHOOSE ? select_session(1) : SESSION_DESKTOP;
    if (target == SESSION_CANCEL) return;
    for (slot = 0; slot < reu_slots; ++slot) {
        if (session_entry(slot)) ++count;
    }
    strcpy(name, active_root);
    suffix = name + strlen(name);
    strcpy(suffix, "0.swp");
    for (i = 0; count < 16 && i < 16; ++i) {
        *suffix = digits[i];
        if (!krnl_reu_find(name)) {
            krnl_bank1_capture_context();
            deskosk_context[KRNL_CONTEXT_DEVICE] = KRNL_REQUEST.device;
            if (!krnl_swap_save(name, deskosk_context, KRNL_CONTEXT_SIZE, active_ram_size)) {
                pending_target = dest == CHILD ? krnl_reu_find(name) - 1 : target;
                bank1_suspend_pending = 1;
                return;
            }
            break;
        }
    }
    krnl_status_error(TXT_SESSION_CHECK_SPACE);
}

void krnl_session_suspend(void)
{
    suspend_to(CHOOSE);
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

unsigned char krnl_shell_slot(void)
{
    unsigned char slot;
    if (mounted) {
        for (slot = 0; slot < reu_slots; ++slot)
            if (session_entry(slot) && !strncmp(reu_dir_name, "shell", 5) &&
                strlen(reu_dir_name) == 10 && krnl_swap_available(slot, KRNL_CONTEXT_SIZE))
                return slot + 1;
    }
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
    device = deskosk_context[KRNL_CONTEXT_DEVICE];
    if (device && (device < 8 || device > 11)) {
        krnl_bank1_finish();
        krnl_status_error(TXT_SESSION_INVALID);
        return;
    }
    name[length - 1] = 0;
    strcpy(active_root, name);
    remove_session(slot);
    KRNL_REQUEST.device = device;
    KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
    krnl_keyboard_editor_keys(1);
    KRNL_REQUEST.result = 0;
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
