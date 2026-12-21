#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"

/* First external DESK-OS application prototype. */
int main(void)
{
    char arguments[KRNL_SHELL_ARGUMENT_SIZE];

    KRNL_REQUEST.operation = KRNL_ARGS;
    ((void (*)(void))0x0E00)();
    strcpy(arguments, (const char*)KRNL_REQUEST.data);
    for (;;) {
        cputs(TXT_HELLO_TITLE);
        cputs(TXT_HELLO_LOADED);
        cputs(TXT_HELLO_RETURN);
        if (*arguments) {
            cputs(TXT_HELLO_ARGUMENTS);
            cputs(arguments);
            cputs("\r\n");
        }
        cputs(TXT_HELLO_WAIT);
        KRNL_REQUEST.operation = KRNL_KEY_READ;
        ((void (*)(void))0x0E00)();
        if (KRNL_REQUEST.count != KRNL_SESSION_RESUMED) break;
        KRNL_REQUEST.operation = KRNL_CONSOLE_CLEAR;
        ((void (*)(void))0x0E00)();
    }
    return 0;
}
