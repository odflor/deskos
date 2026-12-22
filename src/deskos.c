#include "locale/locale.h"
#include <c128.h>
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "kernel/deskosk-context.h"
#include "kernel/deskosk-swap.h"
#include "kernel/deskosk-internal.h"
#include "kernel/reu.h"
#include "kernel/filename.h"
#include "kernel/deskosk-memory.h"
#include "runtime/deskos-boot.h"
#include "apps/basic-code.h"

#define DIR_LFN      2
#define PROGRAM_LFN  3

#define CMDP_HEADER_SIZE 16
#define CMDP_FLAG_BANK1  0x02
#define CMDP_FLAG_KEEP_SCREEN 0x04
unsigned char utility_active;

unsigned char current_drive = 8;
static unsigned char program_drive;
unsigned char shell_active;
static unsigned char caller_slot, keep_output;
static unsigned char shell_action, shell_run_flags;
static int last_exit_code;
static char shell_name[17], shell_arguments[KRNL_SHELL_ARGUMENT_SIZE];
const char* cmdp_arguments = "";
unsigned char cmdp_basic_drive = KRNL_ARGS_DEFAULT;

static void queue_basic(unsigned char device, const char* name)
{
    cmdp_basic_drive = device;
    strcpy(shell_arguments, name);
    shell_action = KRNL_SHELL_BASIC;
}

static unsigned int little_endian_word(const unsigned char* bytes)
{
    return (unsigned int)bytes[0] |
           ((unsigned int)bytes[1] << 8);
}

static void directory_error(unsigned char error)
{
    char line[48], number[4], drive[] = "A:";
    drive[0] = program_drive ? 'A' + program_drive - 8 : 'M';
    strcpy(line, TXT_ERROR_PREFIX);
    strcat(line, utoa(error, number, 10));
    strcat(line, TXT_ERROR_ACTION "RUN" TXT_ERROR_DRIVE);
    krnl_status_error(strcat(line, drive));
}

static unsigned char same_prg_name(const char* left, const char* right);

unsigned char krnl_cmd_name(const char* name)
{
    unsigned char i;
    unsigned int length = strlen(name);
    if (length <= 4 || length > KRNL_FILENAME_MAX ||
        (!same_prg_name(name + length - 4, ".cmd") &&
         !same_prg_name(name + length - 4, ".prg"))) return 0;
    /* Use the literal directory spelling, never an IEC command or pattern. */
    if (*name == '$' || *name == '@' || strpbrk(name, "\"*?:,")) return 0;
    for (i = 0; i < length; ++i)
        if (((unsigned char)name[i] & 127) < 32) return 0;
    return 1;
}

static unsigned char make_program_name(const char* requested, char* name)
{
    unsigned int length = (unsigned int)strlen(requested);

    if (!krnl_valid_filename(requested) && !krnl_cmd_name(requested)) {
        return 1;
    }
    strcpy(name, requested);
    if (!strchr(name, '.')) {
        if (length + 4 > KRNL_FILENAME_MAX) {
            return 1;
        }
        strcat(name, ".cmd");
    }
    return 0;
}

static unsigned char program_slot;
static unsigned int program_position, program_size;

static int read_program(void* buffer, unsigned int size)
{
    if (program_drive) return cbm_read(PROGRAM_LFN, buffer, size);
    if (size > program_size - program_position) return -1;
    if (!krnl_reu_file_transfer(program_slot, program_position, buffer, size, 0x91)) return -1;
    program_position += size;
    return (int)size;
}

static void close_program(void)
{
    /* The IEC device must receive CLOSE before control passes to the CMDP. */
    if (program_drive) cbm_close(PROGRAM_LFN);
}

static unsigned char open_program(const char* name)
{
    if (program_drive) return cbm_open(PROGRAM_LFN, program_drive, CBM_READ, name);
    program_slot = krnl_reu_find(name);
    program_position = 0;
    program_size = reu_dir_size;
    return program_slot ? 0 : 4;
}

/* Probe only the signature and flags after closing the directory channel. */
unsigned char krnl_is_application(const char* name)
{
    unsigned char header[6];
    int n;
    program_drive = current_drive;
    if (open_program(name)) return 0;
    n = read_program(header, sizeof(header));
    close_program();
    return n == sizeof(header) &&
        (!memcmp(header, BASIC_HEADER, BASIC_HEADER_SIZE) ||
         (!memcmp(header, "\x43\x4d\x44\x50\x01", 5) &&
          (header[5] == CMDP_FLAG_BANK1 || header[5] == (CMDP_FLAG_BANK1 | CMDP_FLAG_KEEP_SCREEN))));
}

static int run_program(const char* requested, unsigned char from_shell)
{
    unsigned char header[CMDP_HEADER_SIZE];
    char name[32], label[26];
    unsigned int load_address;
    unsigned int entry_offset;
    unsigned int payload_size, ram_size;
    unsigned char flags;
    int result;
    unsigned int copied, chunk;
    int exit_code;

    keep_output = 0;
    if (make_program_name(requested, name) != 0) {
        krnl_status_error(TXT_BAD_NAME);
        return 1;
    }

    strcpy(label, " Loading ");
    strcat(label, name);
    krnl_status(label);
    result = open_program(name);
    if (result != 0) {
        directory_error((unsigned char)result);
        return 1;
    }

    result = read_program(header, BASIC_HEADER_SIZE);
    if (result != BASIC_HEADER_SIZE) goto invalid_cmdp;
    if (cmdp_basic_drive == KRNL_ARGS_DEFAULT && !memcmp(header, BASIC_HEADER, BASIC_HEADER_SIZE)) {
        close_program();
        queue_basic(program_drive, name);
        return 0;
    }
    if (read_program(header + BASIC_HEADER_SIZE, CMDP_HEADER_SIZE - BASIC_HEADER_SIZE) !=
        CMDP_HEADER_SIZE - BASIC_HEADER_SIZE) goto invalid_cmdp;

    /* CMDP is an on-disk binary signature, not a PETSCII C string. */
    if (header[0] != 0x43 || header[1] != 0x4D ||
        header[2] != 0x44 || header[3] != 0x50 || header[4] != 1) {
        goto invalid_cmdp;
    }

    if (header[12] != KRNL_ABI_VERSION) {
        close_program();
        krnl_status_error(TXT_BAD_ABI);
        return 1;
    }
    if (header[15] && header[15] != DESKOS_LANGUAGE_ID) {
        close_program();
        krnl_status_error(TXT_BAD_LANGUAGE);
        return 1;
    }

    flags = header[5];
    load_address = little_endian_word(&header[6]);
    entry_offset = little_endian_word(&header[8]);
    payload_size = little_endian_word(&header[10]);
    ram_size = little_endian_word(&header[13]);

    if ((flags != CMDP_FLAG_BANK1 && flags != (CMDP_FLAG_BANK1 | CMDP_FLAG_KEEP_SCREEN) &&
         !(from_shell && flags == (CMDP_FLAG_BANK1 | CMDP_FLAG_UTILITY) && ram_size <= SHELL_SURFACE_START - CMDP_BANK1_START)) ||
        entry_offset >= payload_size || ram_size < payload_size ||
        load_address != CMDP_BANK1_START || ram_size > CMDP_BANK1_SIZE)
        goto invalid_cmdp;

    krnl_transfer_begin(label, payload_size);
    krnl_bank1_prepare(program_drive);
    copied = 0;
    while (copied < payload_size) {
        chunk = payload_size - copied;
        if (chunk > KRNL_BUFFER_SIZE) {
            chunk = KRNL_BUFFER_SIZE;
        }
        if (read_program(KRNL_REQUEST.data, chunk) != (int)chunk) {
            close_program();
            krnl_bank1_finish();
            krnl_status_error(TXT_LOAD_FAILED);
            return 1;
        }
        KRNL_REQUEST.count = (unsigned char)chunk;
        krnl_bank1_store(load_address + copied);
        copied += chunk;
        krnl_swap_progress(payload_size - copied);
    }
    close_program();
    krnl_keyboard_editor_keys(1);
    krnl_session_set_program(name, ram_size);
    utility_active = flags & CMDP_FLAG_UTILITY;
    krnl_status(utility_active ? " Command shell" : "");
    textcolor(KRNL_TUI_TEXT);
    if (!utility_active) gotoxy(0, 0);
    exit_code = krnl_bank1_run(load_address + entry_offset);
    keep_output = !shell_active && (flags & CMDP_FLAG_KEEP_SCREEN);
    shell_active = 0;
    krnl_keyboard_editor_keys(0);
    krnl_bank1_finish();
    return exit_code;

invalid_cmdp:
    close_program();
    krnl_status_error(TXT_BAD_CMDP);
    return 1;
}

/* The screen editor sends shifted letters as $C1–$DA. Use the directory
 * spelling for the actual OPEN, since the drive can distinguish those bytes. */
static unsigned char fold_filename_letter(unsigned char value)
{
    if (value >= 0xc1 && value <= 0xda) return value - 0x80;
    return value;
}

static unsigned char same_prg_name(const char* left, const char* right)
{
    while (*left && fold_filename_letter(*left) == fold_filename_letter(*right)) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static unsigned char iec_file_type(char* name, unsigned char fold_name)
{
    struct cbm_dirent entry;
    unsigned char type = 255;
    char match[17];

    if (cbm_opendir(DIR_LFN, program_drive) == 0) {
        while (cbm_readdir(DIR_LFN, &entry) == 0) {
            entry.name[16] = '\0';
            if (entry.type != CBM_T_HEADER && !strcmp(entry.name, name)) {
                type = entry.type;
                strcpy(match, entry.name);
                break;
            }
            if (type == 255 && fold_name && entry.type == CBM_T_PRG && same_prg_name(entry.name, name)) {
                type = entry.type;
                strcpy(match, entry.name);
            }
        }
        cbm_closedir(DIR_LFN);
    }
    cbm_k_clall();
    if (type != 255) strcpy(name, match);
    return type;
}

unsigned char reu_detected, reu_slots, expanded_hardware;
static unsigned char vdc_vram_kib;
unsigned char krnl_vdc_vram_kib(void);
unsigned char mounted;

static void require_volume(void)
{
    unsigned char key, status = krnl_reu_mount();
    const char* reason = TXT_VOLUME_READ_ERROR;

    if (status == VOLUME_INCOMPATIBLE) {
        krnl_tui_reset();
        krnl_tui_box(8, 8, 64, 9, TXT_VOLUME_TITLE, TXT_VOLUME_KEYS);
        textcolor(COLOR_WHITE);
        cputsxy(11, 11, TXT_VOLUME_MISSING);
        cputsxy(11, 12, TXT_VOLUME_ERASE);
        cputsxy(11, 14, TXT_VOLUME_ASK);
        do {
            key = cgetc();
        } while (key != DESKOS_YES_LOWER && key != DESKOS_YES_UPPER &&
                 key != 'n' && key != 'N' && key != CH_ESC);
        reason = TXT_VOLUME_CANCEL;
        if (key == DESKOS_YES_LOWER || key == DESKOS_YES_UPPER) {
            cclearxy(11, 14, 58);
            cputsxy(11, 14, TXT_VOLUME_BUSY);
            reason = TXT_FORMAT_FAILED;
            if (krnl_reu_format()) {
                status = krnl_reu_mount();
                if (status == VOLUME_READ_ERROR) reason = TXT_VOLUME_READ_ERROR;
            }
        }
    }
    if (status != VOLUME_READY) {
        krnl_tui_reset();
        krnl_tui_box(8, 9, 64, 7, TXT_VOLUME_TITLE, TXT_VOLUME_STOP);
        cputsxy(11, 12, reason);
        for (;;) cgetc();
    }
    mounted = 1;
}

static unsigned char program_exists(char* name, unsigned char fold_name)
{
    unsigned char slot;
    if (program_drive) return iec_file_type(name, fold_name) != 255;
    if (krnl_reu_find(name)) return 1;
    if (fold_name) {
        for (slot = 0; slot < reu_slots; ++slot) {
            krnl_reu_dir_read(slot);
            if (reu_dir_type == CBM_T_PRG && same_prg_name(reu_dir_name, name)) {
                strcpy(name, reu_dir_name);
                return 1;
            }
        }
    }
    return 0;
}

static unsigned char run_requested(void)
{
    char name[17];
    char* extension;
    unsigned char prg, found;

    if (make_program_name(shell_name, name)) {
        krnl_status_error(shell_run_flags & KRNL_RUN_IMPLICIT ?
              TXT_BAD_COMMAND : TXT_BAD_NAME);
        if (!(shell_run_flags & KRNL_RUN_QUIET_STATUS) &&
            !(shell_run_flags & KRNL_RUN_IMPLICIT)) last_exit_code = 1;
        return 0;
    }
    extension = strchr(name, '.');
    prg = same_prg_name(extension, ".prg");
    if (prg || (shell_run_flags & KRNL_RUN_IMPLICIT) || !strchr(shell_name, '.')) {
        found = program_exists(name, prg || (shell_run_flags & KRNL_RUN_IMPLICIT));
        if (!found && !strchr(shell_name, '.')) {
            strcpy(extension, ".prg");
            found = program_exists(name, 1);
        }
        if (found) strcpy(shell_name, name);
        else if (shell_run_flags & KRNL_RUN_IMPLICIT) {
            krnl_status_error(TXT_BAD_COMMAND);
            return 0;
        }
    }
    cmdp_arguments = shell_arguments;
    return 1;
}


static int launch_selected(unsigned char from_shell)
{
    int result = run_program(shell_name, from_shell);
    if (shell_action == KRNL_SHELL_BASIC) {
        shell_action = 0;
        program_drive = 8;
        cmdp_arguments = shell_arguments;
        result = run_program("basrun.cmd", 0);
        cmdp_arguments = "";
        cmdp_basic_drive = KRNL_ARGS_DEFAULT;
    }
    return result;
}

unsigned char krnl_shell_dispatch(void)
{
    unsigned char device = KRNL_REQUEST.y;
    if (KRNL_REQUEST.operation == KRNL_SHELL_FRAME) {
        shell_active = 1;
        krnl_shell_frame();
        return 1;
    }
    if (!shell_active) return 0;
    switch (KRNL_REQUEST.operation) {
        case KRNL_SHELL_STATE:
            KRNL_REQUEST.y = current_drive;
            KRNL_REQUEST.data[0] = (unsigned char)last_exit_code;
            KRNL_REQUEST.data[1] = (unsigned int)last_exit_code >> 8;
            KRNL_REQUEST.data[2] = vdc_vram_kib;
            KRNL_REQUEST.count = reu_slots;
            KRNL_REQUEST.result = mounted;
            break;
        case KRNL_SHELL_DRIVE:
            if ((device >= 8 && device <= 11) || (!device && mounted)) {
                current_drive = device;
                KRNL_REQUEST.result = 1;
            }
            break;
        case KRNL_SHELL_FORMAT:
            if (reu_slots && (!mounted || KRNL_REQUEST.style)) {
                mounted = krnl_reu_format() && krnl_reu_mount() == VOLUME_READY;
                KRNL_REQUEST.result = mounted;
            }
            break;
        case KRNL_SHELL_KEY:
            KRNL_REQUEST.result = cgetc();
            KRNL_REQUEST.count = 0;
            if (KRNL_REQUEST.result == CH_F7 ||
                krnl_session_hotkey(KRNL_REQUEST.result)) {
                KRNL_REQUEST.result = krnl_app_menu(KRNL_REQUEST.result != CH_F7, 0);
                KRNL_REQUEST.count = !KRNL_REQUEST.result;
            }
            break;
        case KRNL_SHELL_ACTION:
            if (shell_active && KRNL_REQUEST.x == KRNL_SHELL_RUN) {
                if (device ? (device < 8 || device > 11) : !mounted) break;
                KRNL_REQUEST.data[16] = 0;
                KRNL_REQUEST.data[KRNL_SHELL_ARGUMENT_OFFSET + KRNL_SHELL_ARGUMENT_SIZE - 1] = 0;
                strcpy(shell_name, (char*)KRNL_REQUEST.data);
                strcpy(shell_arguments, (char*)KRNL_REQUEST.data + KRNL_SHELL_ARGUMENT_OFFSET);
                program_drive = device;
                shell_run_flags = KRNL_REQUEST.style;
                caller_slot = krnl_session_launch();
                if (caller_slot) shell_action = KRNL_SHELL_RUN;
            }
            break;
        default:
            return 0;
    }
    return 1;
}

/* A successful launch has parked the calling interpreter in M:. Drain
 * requests iteratively so nested commands never nest Bank 1 gateways. */
void main(void)
{
    int result;
    unsigned char action, slot, parent, flags;

    krnl_tui_reset();
    vdc_vram_kib = krnl_vdc_vram_kib();
    result = DESKOS_BOOT_STATUS();
    reu_detected = (unsigned char)result;
    expanded_hardware = result >> 8;
    reu_slots = reu_detected >= 16 ? 255 : (reu_detected << 4) - 1;
    require_volume();
    krnl_load_preferences();

    for (;;) {
        if (!mounted) require_volume();
        krnl_bank1_prepare(current_drive);
        krnl_keyboard_editor_keys(1);
        action = krnl_desktop(shell_name);
        krnl_keyboard_editor_keys(0);
        slot = action == KRNL_SHELL_RUN ? krnl_program_slot("shell") :
               action == DESKTOP_CONTROL ? krnl_program_slot("control") : 0;
        krnl_bank1_finish();
        shell_action = bank1_suspend_pending = 0;
        if (action == KRNL_SHELL_SESSIONS) krnl_session_switch_pending();
        else if (slot) krnl_return_to_shell(slot);
        else if (action == DESKTOP_APPLICATION) {
            program_drive = current_drive;
            last_exit_code = launch_selected(0);
            if (!bank1_suspend_pending && keep_output) {
                krnl_output_wait(" Program finished");
            }
        }
        else {
            program_drive = 8;
            run_program(action == DESKTOP_CONTROL ? "control.cmd" : "shell.cmd", 0);
        }

        while (bank1_suspend_pending) {
            bank1_suspend_pending = 0;
            if (shell_action != KRNL_SHELL_RUN) {
                krnl_session_switch_pending();
                continue;
            }
            parent = caller_slot;
            flags = shell_run_flags;
            shell_action = 0;
            krnl_status(" Looking up program...");
            keep_output = 0;
            if (run_requested()) {
                result = launch_selected(1);
                if (!(flags & KRNL_RUN_QUIET_STATUS)) last_exit_code = result;
                cmdp_arguments = "";
                cmdp_basic_drive = KRNL_ARGS_DEFAULT;
            }
            if (!bank1_suspend_pending) {
                if (keep_output) {
                    krnl_output_wait(" Program finished");
                }
                krnl_return_to_shell(parent);
                utility_active = 0;
            }
        }
    }
}
