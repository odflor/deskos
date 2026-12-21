#include "locale/locale.h"
#include <c128.h>
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "kernel/deskosk-context.h"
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

unsigned char current_drive = 8;
static unsigned char program_drive;
unsigned char shell_active;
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

static void print_unsigned(unsigned long value, unsigned char width, char pad)
{
    char digits[11];
    unsigned char length;

    ultoa(value, digits, 10);
    length = strlen(digits);
    while (length < width) {
        cputc(pad);
        ++length;
    }
    cputs(digits);
}

static void directory_error(unsigned char error, const char* action)
{
    cputs(TXT_ERROR_PREFIX);
    print_unsigned(error, 0, ' ');
    cputs(TXT_ERROR_ACTION);
    cputs(action);
    cputs(TXT_ERROR_DRIVE);
    cputc(program_drive ? 'A' + program_drive - 8 : 'M');
    cputs(":.\r\n");
}

static unsigned char make_program_name(const char* requested, char* name)
{
    unsigned int length = (unsigned int)strlen(requested);

    if (!krnl_valid_filename(requested)) {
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

static int run_program(const char* requested)
{
    unsigned char header[CMDP_HEADER_SIZE];
    char name[32];
    unsigned int load_address;
    unsigned int entry_offset;
    unsigned int payload_size, ram_size;
    unsigned char flags;
    int result;
    unsigned int copied, chunk;
    int exit_code;

    if (make_program_name(requested, name) != 0) {
        cputs(TXT_BAD_NAME);
        return 1;
    }

    result = open_program(name);
    if (result != 0) {
        directory_error((unsigned char)result, "RUN");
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
        cputs(TXT_BAD_ABI);
        return 1;
    }
    if (header[15] && header[15] != DESKOS_LANGUAGE_ID) {
        close_program();
        cputs(TXT_BAD_LANGUAGE);
        return 1;
    }

    flags = header[5];
    load_address = little_endian_word(&header[6]);
    entry_offset = little_endian_word(&header[8]);
    payload_size = little_endian_word(&header[10]);
    ram_size = little_endian_word(&header[13]);

    if ((flags != CMDP_FLAG_BANK1 && flags != (CMDP_FLAG_BANK1 | CMDP_FLAG_KEEP_SCREEN)) ||
        entry_offset >= payload_size || ram_size < payload_size ||
        load_address != CMDP_BANK1_START || ram_size > CMDP_BANK1_SIZE)
        goto invalid_cmdp;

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
            cputs(TXT_LOAD_FAILED);
            return 1;
        }
        KRNL_REQUEST.count = (unsigned char)chunk;
        krnl_bank1_store(load_address + copied);
        copied += chunk;
    }
    close_program();
    krnl_keyboard_editor_keys(1);
    krnl_session_set_program(name, ram_size);
    exit_code = krnl_bank1_run(load_address + entry_offset);
    krnl_keyboard_editor_keys(0);
    krnl_bank1_finish();
    if (!(flags & CMDP_FLAG_KEEP_SCREEN)) krnl_tui_reset();
    return exit_code;

invalid_cmdp:
    close_program();
    cputs(TXT_BAD_CMDP);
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

static unsigned char iec_file_type(char* name, unsigned char fold_prg)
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
            if (type == 255 && fold_prg && entry.type == CBM_T_PRG && same_prg_name(entry.name, name)) {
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
unsigned char krnl_reu_mount(void);
void krnl_reu_format(void);
unsigned char mounted;

static unsigned char program_exists(char* name, unsigned char fold_prg)
{
    unsigned char slot;
    if (program_drive) return iec_file_type(name, fold_prg) != 255;
    if (krnl_reu_find(name)) return 1;
    if (fold_prg) {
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
        cputs(shell_run_flags & KRNL_RUN_IMPLICIT ?
              TXT_BAD_COMMAND : TXT_BAD_NAME);
        if (!(shell_run_flags & KRNL_RUN_QUIET_STATUS) &&
            !(shell_run_flags & KRNL_RUN_IMPLICIT)) last_exit_code = 1;
        return 0;
    }
    extension = strchr(name, '.');
    prg = same_prg_name(extension, ".prg");
    if (prg || (shell_run_flags & KRNL_RUN_IMPLICIT) || !strchr(shell_name, '.')) {
        found = program_exists(name, prg);
        if (!found && !strchr(shell_name, '.')) {
            strcpy(extension, ".prg");
            found = program_exists(name, 1);
        }
        if (found) strcpy(shell_name, name);
        else if (shell_run_flags & KRNL_RUN_IMPLICIT) {
            cputs(TXT_BAD_COMMAND);
            return 0;
        }
    }
    cmdp_arguments = shell_arguments;
    return 1;
}

static struct deskosk_batch_frame batch_frames[KRNL_BATCH_DEPTH];
static unsigned char batch_depth;

static void shell_batch_service(void)
{
    struct deskosk_batch_frame* frame;

    switch (KRNL_REQUEST.x) {
        case KRNL_BATCH_CLEAR:
            batch_depth = 0;
            return;
        case KRNL_BATCH_POP:
            if (batch_depth) --batch_depth;
            return;
    }
    if (KRNL_REQUEST.x == KRNL_BATCH_PUSH && batch_depth < KRNL_BATCH_DEPTH) {
        ++batch_depth;
    } else if (!batch_depth || KRNL_REQUEST.x > KRNL_BATCH_PUT) {
        return;
    }
    frame = &batch_frames[batch_depth - 1];
    if (KRNL_REQUEST.x == KRNL_BATCH_GET)
        memcpy(KRNL_REQUEST.data, frame, sizeof(*frame));
    else
        memcpy(frame, KRNL_REQUEST.data, sizeof(*frame));
    KRNL_REQUEST.result = 1;
}

unsigned char krnl_shell_dispatch(void)
{
    unsigned char device = KRNL_REQUEST.y;
    if (!shell_active) return 0;
    switch (KRNL_REQUEST.operation) {
        case KRNL_SHELL_BATCH:
            shell_batch_service();
            break;
        case KRNL_SHELL_MATCH:
            /* The shell runs only while the Bank 1 application window is idle. */
            if (KRNL_REQUEST.x == 255) break;
            KRNL_REQUEST.count = 17;
            if (KRNL_REQUEST.style)
                krnl_bank1_store(CMDP_BANK1_START + (unsigned int)KRNL_REQUEST.x * 17);
            else
                krnl_bank1_fetch(CMDP_BANK1_START + (unsigned int)KRNL_REQUEST.x * 17);
            break;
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
                krnl_reu_format();
                mounted = krnl_reu_mount();
                KRNL_REQUEST.result = mounted;
            }
            break;
        case KRNL_SHELL_KEY:
            KRNL_REQUEST.result = cgetc();
            KRNL_REQUEST.count = 0;
            if (krnl_session_hotkey(KRNL_REQUEST.result))
                KRNL_REQUEST.count = 1 + krnl_session_menu();
            break;
        case KRNL_SHELL_ACTION:
            if (KRNL_REQUEST.x == KRNL_SHELL_RUN) {
                if (device ? (device < 8 || device > 11) : !mounted) break;
                KRNL_REQUEST.data[16] = 0;
                KRNL_REQUEST.data[KRNL_SHELL_ARGUMENT_OFFSET + KRNL_SHELL_ARGUMENT_SIZE - 1] = 0;
                strcpy(shell_name, (char*)KRNL_REQUEST.data);
                strcpy(shell_arguments, (char*)KRNL_REQUEST.data + KRNL_SHELL_ARGUMENT_OFFSET);
                program_drive = device;
                shell_run_flags = KRNL_REQUEST.style;
            }
            shell_action = KRNL_REQUEST.x;
            break;
        default:
            return 0;
    }
    return 1;
}

void main(void)
{
    int result;
    void (*shell)(void) = (void (*)(void))deskos_shell_start;

    while (!DESKOS_BOOT_LOAD_SHELL()) {
        gotoxy(0, 23);
        cputs(TXT_INSERT_DISK);
        cgetc();
    }
    krnl_tui_reset();
    cputs(TXT_BOOT_BANNER);
    vdc_vram_kib = krnl_vdc_vram_kib();
    cputs(vdc_vram_kib == 64 ? "64 KB" : "16 KB");
    cputs(TXT_BOOT_VRAM);
    result = DESKOS_BOOT_STATUS();
    reu_detected = (unsigned char)result;
    expanded_hardware = result >> 8;
    if (reu_detected > 1) {
        reu_slots = reu_detected >= 16 ? 255 : (reu_detected << 4) - 1;
        mounted = krnl_reu_mount();
    }
    krnl_session_boot_notice();
    deskos_shell_history[0] = 0;
    cputs(TXT_BOOT_HELP);

    for (;;) {
        shell_action = 0;
        krnl_bank1_prepare(current_drive);
        shell_active = 1;
        shell();
        shell_active = 0;
        krnl_bank1_finish();

        if (shell_action == KRNL_SHELL_RUN && run_requested()) {
            result = run_program(shell_name);
            if (shell_action == KRNL_SHELL_BASIC) {
                program_drive = 8;
                result = run_program("basrun.cmd");
            }
            if (!(shell_run_flags & KRNL_RUN_QUIET_STATUS)) last_exit_code = result;
            cmdp_arguments = "";
            cmdp_basic_drive = KRNL_ARGS_DEFAULT;
        } else if (shell_action == KRNL_SHELL_SESSIONS) {
            krnl_session_switch_pending();
        } else if (shell_action == KRNL_SHELL_EXIT && krnl_session_confirm_exit(TXT_SESSION_ASK_EXIT)) {
            cputs(TXT_POWER_OFF);
            for (;;) cgetc();
        }
        while (bank1_suspend_pending) {
            bank1_suspend_pending = 0;
            krnl_session_switch_pending();
        }
    }
}
