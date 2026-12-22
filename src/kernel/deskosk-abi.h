#ifndef DESKOSK_ABI_H
#define DESKOSK_ABI_H

#include <c128.h>

#define KRNL_TUI_BACKGROUND COLOR_BLACK
#define KRNL_TUI_TEXT COLOR_CYAN
#define KRNL_TUI_ACCENT COLOR_CYAN
#define KRNL_TUI_POPUP COLOR_YELLOW
#define KRNL_TUI_WIDTH 80
#define KRNL_ABI_VERSION 1
#include "desktop-abi.h"
#define KRNL_BUFFER_SIZE 128

/* CONSOLE_WRITE: count bytes from data, style nonzero for raw PETSCII.
 * CONSOLE_POSITION: style 0 queries x/y, 1 moves, 2 sets cursor from x.
 * DIR_OPEN/NEXT/CLOSE: y selects unit on open; NEXT returns result
 * 0 for entry, 2 for end, otherwise an error. style is the type;
 * data contains the name, followed by a little-endian size at byte 17.
 * DIR_OPEN returns count bytes of raw IEC header in data, or REU slots in count.
 * At end of M:, data[17..18] is the allocated block count and data[19..20]
 * is the total data block count (512 bytes per block).
 * SHELL_STATE returns drive in y and signed exit status in data[0..1] and VRAM KiB in data[2].
 * SHELL_ACTION suspends the caller before launching another CMDP.
 * On return result is CMDP_FLAG_UTILITY only for a shared console update.
 * RUN uses y for device, style for flags, and two strings in data
 * (name at 0 and argument tail at 17). */
enum deskosk_shell_operation {
    KRNL_CONSOLE_WRITE = 0x27, KRNL_CONSOLE_POSITION = 0x28,
    KRNL_SHELL_KEY = 0x32,
    KRNL_DIR_OPEN = 0x48, KRNL_DIR_NEXT, KRNL_DIR_CLOSE,
    KRNL_SHELL_STATE = 0x61, KRNL_SHELL_ACTION, KRNL_SHELL_DRIVE,
    KRNL_SHELL_FORMAT, KRNL_SHELL_FRAME = 0x67 /* $65/$66 retired */
};
enum deskosk_shell_action {
    KRNL_SHELL_RUN = 1, KRNL_SHELL_SESSIONS, KRNL_SHELL_EXIT, KRNL_SHELL_BASIC
};
/* ARGS returns the exact source device in x when the kernel delegates to
 * BASRUN, or KRNL_ARGS_DEFAULT for ordinary calls. */
#define KRNL_ARGS_DEFAULT 255
/* Private per-instance batch stack in Bank 1. */
enum deskosk_batch_operation {
    KRNL_BATCH_GET, KRNL_BATCH_PUT, KRNL_BATCH_PUSH, KRNL_BATCH_POP, KRNL_BATCH_CLEAR
};
#define KRNL_BATCH_DEPTH 3
struct deskosk_batch_frame {
    unsigned int position;
    unsigned char device, echo, shift;
    char name[17], arguments[80];
};

#define CMDP_FLAG_UTILITY 0x08
#define KRNL_RUN_IMPLICIT 1
#define KRNL_RUN_QUIET_STATUS 2
#define KRNL_SHELL_ARGUMENT_OFFSET 17
#define KRNL_SHELL_ARGUMENT_SIZE 80
#define KRNL_DIR_END 2
#define KRNL_SWAP_TYPE 0x80


/* Byte-oriented ABI. No pointers into an application's bank cross the gate. */
#define KRNL_REQUEST (*(struct deskosk_request*)0x0F70)
struct deskosk_request {
    unsigned char operation, x, y, style, count, result, device;
    unsigned char data[KRNL_BUFFER_SIZE];
};

enum deskosk_operation {
    KRNL_CONSOLE_CLEAR       = 0x20,
    KRNL_CONSOLE_DRAW        = 0x21,
    KRNL_KEY_READ        = 0x30,
    KRNL_SESSION_KEY     = 0x31,
    KRNL_KEY_POLL        = 0x33, /* Returns a pending key or zero. */
    KRNL_KEY_CURSOR      = 0x34, /* Wait with the cursor visible. */
    KRNL_BAR_MENU        = 0x35, /* x: KRNL_BAR_* below. Result: arrow or 0. */
    KRNL_FRAME_DRAW      = 0x36, /* x: KRNL_FRAME_* maximized window */
    KRNL_FRAME_WRITE     = 0x37, /* count: printable PETSCII plus CR/LF */
    KRNL_WINDOW_KEY      = 0x38, /* Editor caret and window controls. */
    KRNL_VIEW_KEY        = 0x39, /* Window key or KRNL_VIEW_CLICK with client x/y. */
    KRNL_INPUT_MODE      = 0x3A, /* style 0 reads, 1 sets x (bit 0 mouse, bit 1 joystick). */
    KRNL_DISK_READ_OPEN  = 0x40,
    KRNL_DISK_WRITE_OPEN = 0x41,
    KRNL_DISK_READ       = 0x42,
    KRNL_DISK_WRITE      = 0x43,
    KRNL_DISK_CLOSE      = 0x44,
    KRNL_DISK_COMMAND    = 0x45,
    KRNL_COPY            = 0x47,
    KRNL_REU_STATUS      = 0x50,
    KRNL_NATIVE_EXIT     = 0x51, /* Checks open disk channels and suspended sessions. */
    KRNL_REU_RESCAN     = 0x52, /* Invalidate allocation and file caches after maintenance. */
    KRNL_EXPANDED_RAW   = 0x53,
    KRNL_NATIVE_STAGE   = 0x54,
    KRNL_AUX_READ       = 0x55,
    KRNL_AUX_WRITE      = 0x56,
    KRNL_CLIP_READ      = 0x57,
    KRNL_CLIP_WRITE     = 0x58,
    KRNL_ARGS            = 0x60
};
/* AUX: x/y = little-endian address, style = bank (0 or 1).
 * Accessible ranges are $C000-$CFFF and $E000-$FEFF. Bank 0's first
 * 512 bytes are reserved for the clipboard. Transfers use data and count
 * (1..128); result is 1 on success. No pointers cross the gate.
 * CLIP: x/y = offset. Read with count 0 returns length in x/y.
 * Reads return actual count, including 0 at EOF. Write at offset 0
 * replaces the text (count 0 clears it); append at the current length.
 * Send consecutive chunks without yielding. All 512 bytes are raw PETSCII. */
#define KRNL_CLIP_CAPACITY 512u
enum deskosk_native_stage {
    KRNL_NATIVE_128_CODE, KRNL_NATIVE_64_FIRST, KRNL_NATIVE_64_SECOND,
    KRNL_NATIVE_128_ENTER, KRNL_NATIVE_64_ENTER
};
enum deskosk_frame {
    KRNL_FRAME_SHELL, KRNL_FRAME_EDIT, KRNL_FRAME_EDITOR, KRNL_FRAME_COMPOSE,
    KRNL_FRAME_BASIC, KRNL_FRAME_PLAY, KRNL_FRAME_HELLO, KRNL_FRAME_CONTROL
};
/* KRNL_BAR_MENU uses a single temporary screen copy during a menu loop. */
enum deskosk_bar_operation {
    KRNL_BAR_SYSTEM, KRNL_BAR_WINDOWS, KRNL_BAR_SAVE, KRNL_BAR_RESTORE,
    KRNL_BAR_BASIC, KRNL_BAR_OPEN, KRNL_BAR_GUIDE, KRNL_BAR_MEMORY, KRNL_BAR_PICK
};
/* Application key services report a session event in count. */
#define KRNL_VIEW_CLICK 0x12
#define KRNL_WINDOW_CLOSE 0x11
#define KRNL_SESSION_RESUMED 0x10
#define KRNL_PICK_SELECTED 0x20
/* OR with the picker file type in style to list only .mus names. */
#define KRNL_PICK_MUS 0x80
/* OPEN takes the device in y, style (CBM_T_*), and a filename in data.
 * On success x contains the handle. READ, WRITE, and CLOSE take the handle
 * in x. CLOSE with nonzero count aborts publication of a write to M:. */
#define KRNL_DISK_NOT_FOUND 62
#define KRNL_DISK_ERROR 0xFE

/* REU_STATUS returns 64 KiB banks in result, with $FF for 16 MiB.
 * x is nonzero if M: is mounted, count is the directory slots, style is hardware.
 * EXPANDED_RAW uses x/y/device for the 24-bit offset, count for 1..128 bytes,
 * style $90/$91 for write/read, and returns a nonzero result on success. */
#define KRNL_REU_16MIB 0xFF
#define KRNL_EXPANDED_REU 1
#define KRNL_EXPANDED_GEO 2

/* KRNL_COPY: x and y are source and destination devices (0 means M:).
 * data holds two NUL-terminated names at offsets 0 and 17. */
#define KRNL_COPY_DESTINATION 17
enum deskosk_copy_result {
    KRNL_COPY_OK = 0x30, KRNL_COPY_INVALID, KRNL_COPY_UNMOUNTED, KRNL_COPY_SOURCE,
    KRNL_COPY_TYPE, KRNL_COPY_DEST, KRNL_COPY_IO, KRNL_COPY_PARTIAL,
    KRNL_COPY_UNSUPPORTED = 0x3F
};

/* KRNL_ARGS returns the NUL-terminated PETSCII argument tail in data. */

#endif
