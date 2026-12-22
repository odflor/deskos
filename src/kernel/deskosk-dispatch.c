#include "../locale/locale.h"
#include <conio.h>
#include <cbm.h>
#include <string.h>
#include "deskosk-internal.h"
#include "deskosk-context.h"

void __fastcall__ krnl_aux_fetch(unsigned int address);
void __fastcall__ krnl_aux_store(unsigned int address);

static unsigned int clipboard_length;

static void memory_service(void)
{
    unsigned int address = KRNL_REQUEST.x | ((unsigned int)KRNL_REQUEST.y << 8);
    unsigned char count = KRNL_REQUEST.count;
    unsigned char op = KRNL_REQUEST.operation;

    if (count > KRNL_BUFFER_SIZE) return;
    if (op == KRNL_CLIP_READ || op == KRNL_CLIP_WRITE) {
        KRNL_REQUEST.style = 0;
        if (op == KRNL_CLIP_READ) {
            if (!count) {
                KRNL_REQUEST.x = clipboard_length;
                KRNL_REQUEST.y = clipboard_length >> 8;
            } else {
                if (address > clipboard_length) return;
                if (count > clipboard_length - address)
                    count = clipboard_length - address;
                KRNL_REQUEST.count = count;
                if (count) krnl_aux_fetch(0xC000u + address);
            }
        } else {
            if ((address && address != clipboard_length) ||
                address > KRNL_CLIP_CAPACITY - count) return;
            if (count) krnl_aux_store(0xC000u + address);
            clipboard_length = address + count;
        }
    } else {
        if (!count || KRNL_REQUEST.style > 1) return;
        if (address >= (KRNL_REQUEST.style ? 0xC000u : 0xC200u) && address < 0xD000u) {
            if (count > 0xD000u - address) return;
        } else if (address < 0xE000u || address >= 0xFF00u ||
                   count > 0xFF00u - address) return;
        if (op == KRNL_AUX_READ) krnl_aux_fetch(address);
        else krnl_aux_store(address);
    }
    KRNL_REQUEST.result = 1;
}

static void native_stage(void)
{
    static const unsigned int destination[] = {0x1300, 0x9000, 0x9080};
    unsigned char step = KRNL_REQUEST.x;

    if (step <= KRNL_NATIVE_64_SECOND && KRNL_REQUEST.count <= KRNL_BUFFER_SIZE) {
        memcpy((void*)destination[step], KRNL_REQUEST.data, KRNL_REQUEST.count);
    } else if (step == KRNL_NATIVE_128_ENTER) {
        ((void (*)(void))0x1300)();
    } else if (step == KRNL_NATIVE_64_ENTER) {
        memcpy((void*)0x8000, (const void*)0x9000, 9);
        ((void (*)(void))0xFF4D)();
    }
}

void krnl_service_dispatch(void)
{
    unsigned char i;

    KRNL_REQUEST.result = 0;
    switch (KRNL_REQUEST.operation) {
        case KRNL_DESKTOP_QUERY:
            KRNL_REQUEST.x = KRNL_VIEW_WIDTH;
            KRNL_REQUEST.y = KRNL_VIEW_HEIGHT;
            KRNL_REQUEST.style = KRNL_DESKTOP_REVISION;
            KRNL_REQUEST.count = KRNL_CAP_VIEW | KRNL_CAP_STATUS |
                                 KRNL_CAP_KEY_EVENT | KRNL_CAP_CLIP;
            KRNL_REQUEST.result = 1;
            break;
        case KRNL_EVENT_POLL:
            KRNL_REQUEST.count = 0;
            KRNL_REQUEST.y = 0;
            KRNL_REQUEST.x = cbm_k_getin();
            KRNL_REQUEST.style = KRNL_REQUEST.x ? KRNL_EVENT_KEY : KRNL_EVENT_NONE;
            KRNL_REQUEST.result = 1;
            break;
        case KRNL_VIEW_DRAW:
        case KRNL_STATUS_DRAW:
            /* Transitional maximized viewport. Keep legacy console calls intact. */
            if (KRNL_REQUEST.count > KRNL_BUFFER_SIZE) break;
            if (KRNL_REQUEST.operation == KRNL_VIEW_DRAW) {
                if (KRNL_REQUEST.x >= KRNL_VIEW_WIDTH || KRNL_REQUEST.y >= KRNL_VIEW_HEIGHT) break;
                i = KRNL_VIEW_WIDTH - KRNL_REQUEST.x;
            } else {
                if (KRNL_REQUEST.x >= KRNL_TUI_WIDTH) break;
                i = KRNL_TUI_WIDTH - KRNL_REQUEST.x;
            }
            if (KRNL_REQUEST.count > i) KRNL_REQUEST.count = i;
            /* conio interprets CR/LF and a few other bytes as cursor commands. */
            for (i = 0; i < KRNL_REQUEST.count; ++i) {
                if ((KRNL_REQUEST.data[i] & 0x7f) < 0x20) return;
            }
            if (KRNL_REQUEST.count) {
                i = KRNL_REQUEST.operation == KRNL_VIEW_DRAW;
                krnl_tui_text_span(KRNL_REQUEST.x + i, i ? KRNL_REQUEST.y + 2 : KRNL_STATUS_ROW,
                                   KRNL_REQUEST.count, KRNL_REQUEST.style, KRNL_REQUEST.data);
            }
            KRNL_REQUEST.result = 1;
            break;
        case KRNL_WINDOW_INFO:
        case KRNL_WINDOW_SET:
        case KRNL_MENU_SET:
        case KRNL_GAME_ENTER:
        case KRNL_GAME_LEAVE:
            break; /* Reserved until the respective capability is advertised. */
        case KRNL_AUX_READ:
        case KRNL_AUX_WRITE:
        case KRNL_CLIP_READ:
        case KRNL_CLIP_WRITE:
            memory_service();
            break;
        case KRNL_CONSOLE_WRITE:
            if (KRNL_REQUEST.count > KRNL_BUFFER_SIZE) break;
            for (i = 0; i < KRNL_REQUEST.count; ++i) {
                if (KRNL_REQUEST.style) cbm_k_bsout(KRNL_REQUEST.data[i]);
                else cputc(KRNL_REQUEST.data[i]);
            }
            break;
        case KRNL_CONSOLE_POSITION:
            if (!KRNL_REQUEST.style) {
                KRNL_REQUEST.x = wherex();
                KRNL_REQUEST.y = wherey();
            } else if (KRNL_REQUEST.style == 2) {
                cursor(KRNL_REQUEST.x);
            } else {
                gotoxy(KRNL_REQUEST.x, KRNL_REQUEST.y);
            }
            break;
        case KRNL_CONSOLE_CLEAR:
            krnl_tui_reset();
            cursor(0);
            break;
        case KRNL_CONSOLE_DRAW:
            if (KRNL_REQUEST.y < 25 && KRNL_REQUEST.x < KRNL_TUI_WIDTH &&
                KRNL_REQUEST.count <= KRNL_TUI_WIDTH - KRNL_REQUEST.x) {
                krnl_tui_text_span(KRNL_REQUEST.x, KRNL_REQUEST.y, KRNL_REQUEST.count,
                                   KRNL_REQUEST.style, KRNL_REQUEST.data);
            }
            break;
        case KRNL_DIR_OPEN:
        case KRNL_DIR_NEXT:
        case KRNL_DIR_CLOSE:
            krnl_directory_dispatch();
            break;
        case KRNL_ARGS:
            strcpy((char*)KRNL_REQUEST.data, cmdp_arguments);
            KRNL_REQUEST.y = current_drive;
            KRNL_REQUEST.x = cmdp_basic_drive;
            break;
        case KRNL_NATIVE_EXIT:
            if (krnl_disk_busy()) cputs(TXT_SESSION_CLOSE_FILES "\r\n");
            else KRNL_REQUEST.result = krnl_session_confirm_exit(TXT_SESSION_ASK_NATIVE);
            break;
        case KRNL_NATIVE_STAGE:
            native_stage();
            break;
        case KRNL_KEY_READ:
        case KRNL_KEY_POLL:
        case KRNL_SESSION_KEY:
        case KRNL_KEY_CURSOR:
            KRNL_REQUEST.count = 0;
            if (KRNL_REQUEST.operation == KRNL_KEY_POLL) {
                KRNL_REQUEST.result = cbm_k_getin();
            } else if (!shell_active) {
                i = cursor(KRNL_REQUEST.operation == KRNL_KEY_CURSOR);
                KRNL_REQUEST.result = cgetc();
                cursor(i);
            } else {
                KRNL_REQUEST.result = cgetc();
            }
            if (!shell_active && krnl_session_hotkey(KRNL_REQUEST.result)) {
                krnl_session_suspend();
                KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
                KRNL_REQUEST.result = 0;
            }
            break;
        default:
            if (!krnl_shell_dispatch()) krnl_disk_dispatch();
            break;
    }
}
