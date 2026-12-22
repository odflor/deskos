#include "../locale/locale.h"
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "utility.h"

int main(void)
{
    char arguments[KRNL_SHELL_ARGUMENT_SIZE];

    KRNL_REQUEST.operation = KRNL_ARGS;
    ((void (*)(void))0x0E00)();
    strcpy(arguments, (const char*)KRNL_REQUEST.data);
    utility_write(TXT_HELLO_TITLE);
    utility_write(TXT_HELLO_LOADED);
    utility_write(TXT_HELLO_RETURN);
    if (*arguments) {
        utility_write(TXT_HELLO_ARGUMENTS);
        utility_write(arguments);
        utility_write("\r\n");
    }
    return 0;
}
