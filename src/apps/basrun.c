#include "../locale/locale.h"
#include "../kernel/deskosk-abi.h"
#include "../kernel/filename.h"
#include "basic-code.h"
#include <cbm.h>
#include <stdlib.h>
#include <string.h>

#define USAGE "Usage: BASRUN [drive:]name[.prg]"
#define FILE_ERROR "Could not read the PRG file."

static unsigned char code[BASIC_CODE_LIMIT];
static unsigned int size;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0e00)();
}

static unsigned char load(unsigned char device, const char* name)
{
    unsigned char handle, count, valid = 1;
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = CBM_T_PRG;
    call(KRNL_DISK_READ_OPEN);
    handle = KRNL_REQUEST.x;
    if (!handle) return 0;
    for (;;) {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        call(KRNL_DISK_READ);
        count = KRNL_REQUEST.result;
        if (count > KRNL_BUFFER_SIZE || count > sizeof(code) - size) {
            valid = 0;
            break;
        }
        if (!count) break;
        memcpy(code + size, KRNL_REQUEST.data, count);
        size += count;
    }
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    call(KRNL_DISK_CLOSE);
    return valid && !KRNL_REQUEST.result;
}

int main(void)
{
    char name[KRNL_FILENAME_MAX + 1];
    const char* argument;
    unsigned char device, drive, valid = 1;
    KRNL_REQUEST.x = KRNL_BAR_BASIC;
    call(KRNL_BAR_MENU);
    call(KRNL_ARGS);
    device = KRNL_REQUEST.y;
    argument = (const char*)KRNL_REQUEST.data;
    if (KRNL_REQUEST.x != KRNL_ARGS_DEFAULT) {
        device = KRNL_REQUEST.x;
        strcpy(name, argument);
        goto execute_file;
    }
    if (argument[0] && argument[1] == ':') {
        drive = ((unsigned char)argument[0] & 0x7f) | 0x20;
        if (drive >= 0x61 && drive <= 0x64) device = 8 + drive - 0x61;
        else if (drive == 0x6d) device = 0;
        else if (drive != '.') valid = 0;
        argument += 2;
    }
    if (!valid || !krnl_valid_filename(argument)) {
        basic_vm_message(USAGE);
        basic_vm_wait();
        return 0;
    }
    strcpy(name, argument);
    if (!strchr(name, '.') && strlen(name) <= KRNL_FILENAME_MAX - 4) strcat(name, ".prg");
    if (!strchr(name, '.') || strcasecmp(strchr(name, '.'), ".prg")) {
        basic_vm_message(USAGE);
        basic_vm_wait();
        return 0;
    }
execute_file:
    if (!load(device, name)) {
        basic_vm_message(FILE_ERROR);
        basic_vm_wait();
    } else basic_vm_run(code, size);
    return 0;
}
