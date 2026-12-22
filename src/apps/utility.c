#include <conio.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "../kernel/deskosk-memory.h"
#include "utility.h"

static void gate(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

#define SHELL_UTILITY
#include "shell-view.h"

void utility_write(const char* text)
{
    unsigned char ch;
    while ((ch = *text++) != 0) {
        if (ch == '\r') cx = 0;
        else if (ch == '\n') next_row();
        else if ((ch & 127) >= 32) emit_cell(ch, KRNL_TUI_TEXT);
    }
}

void utility_clear(void)
{
    clear_view();
}

unsigned char utility_row(void)
{
    return cy;
}

unsigned char utility_key(void)
{
    flush_view();
    gate(KRNL_KEY_READ);
    return KRNL_REQUEST.result;
}

void utility_flush(void)
{
    flush_view();
}
