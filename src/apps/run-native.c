#include "utility.h"
#include <cbm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "../locale/locale.h"

#define NATIVE_LINE ((char*)0x0B00)
#define IEC_STATUS (*(volatile unsigned char*)0x90)

#ifdef DESKOS_RUN64
#define BASIC_LOAD_ADDRESS 0x0801
#define RAW_MIN_ADDRESS BASIC_LOAD_ADDRESS
#define NATIVE_USAGE TXT_RUN64_USAGE
#define NATIVE_PRG TXT_RUN64_PRG
extern const unsigned char deskos_native64[], deskos_native64_size[];
#else
#define BASIC_LOAD_ADDRESS 0x1C01
#define RAW_MIN_ADDRESS 0x1300
#define NATIVE_USAGE TXT_RUN128_USAGE
#define NATIVE_PRG TXT_RUN128_PRG
extern const unsigned char deskos_native128[], deskos_native128_size[];
#endif

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static void stage(unsigned char step, const unsigned char* bytes, unsigned char size)
{
    KRNL_REQUEST.x = step;
    KRNL_REQUEST.count = size;
    if (size) memcpy(KRNL_REQUEST.data, bytes, size);
    call(KRNL_NATIVE_STAGE);
}

int main(void)
{
    char name[17], *args, *start, *end;
    unsigned char device, length, quoted, force_basic = 0, header[4];
    unsigned int address, count;
    unsigned long entry = 0;

    call(KRNL_ARGS);
    device = KRNL_REQUEST.y;
    args = (char*)KRNL_REQUEST.data;
    if (*args && args[1] == ':') {
        if (*args >= 'a' && *args <= 'd') device = *args - 'a' + 8;
        else if (*args >= 'A' && *args <= 'D') device = *args - 'A' + 8;
        else if (*args != '.') device = 0;
        args += 2;
    }
    quoted = *args == '"';
    start = args + quoted;
    length = strcspn(start, quoted ? "\"" : " \t");
    if (!length || length > 16 || (quoted && start[length] != '"')) goto usage;
    memcpy(name, start, length);
    name[length] = 0;
    /* A leading dollar sign opens the directory in CBM DOS. */
    if (name[0] == '$' || strpbrk(name, "\"*?:,")) goto usage;
    args = start + length + quoted;
    args += strspn(args, " \t");
    if (!stricmp(args, "BASIC")) {
        force_basic = 1;
    } else if (*args) {
        entry = strtoul(args, &end, 10);
        if (end == args || *end || entry < RAW_MIN_ADDRESS || entry > 0xffffu) goto usage;
    }
    if (device < 8 || device > 11) {
        utility_write(TXT_RUN_NATIVE_IEC "\r\n");
        return 1;
    }
    IEC_STATUS = 0;
    strcpy((char*)KRNL_REQUEST.data, name);
    if (cbm_open(3, device, CBM_READ, (const char*)KRNL_REQUEST.data)) goto bad_file;
    IEC_STATUS = 0;
    count = cbm_read(3, header, sizeof(header));
    cbm_close(3);
    if (count != sizeof(header) || !memcmp(header, "cmdp", sizeof(header))) goto bad_file;
    address = header[0] | ((unsigned int)header[1] << 8);
    if (!force_basic && !entry && address != BASIC_LOAD_ADDRESS) {
        if (address < RAW_MIN_ADDRESS) goto bad_file;
        entry = address;
    }
    if (entry && (address < RAW_MIN_ADDRESS || entry < address)) goto bad_file;
#ifdef DESKOS_RUN64
    if (entry >= 0xD000u) goto bad_file;
#endif

    utility_flush();
    call(KRNL_NATIVE_EXIT);
    if (!KRNL_REQUEST.result) return 1;
#ifdef DESKOS_RUN64
    NATIVE_LINE[0] = device;
    NATIVE_LINE[1] = length;
    NATIVE_LINE[2] = (unsigned char)entry;
    NATIVE_LINE[3] = (unsigned int)entry >> 8;
    memcpy(NATIVE_LINE + 4, name, length);
    stage(KRNL_NATIVE_64_FIRST, deskos_native64, KRNL_BUFFER_SIZE);
    stage(KRNL_NATIVE_64_SECOND, deskos_native64 + KRNL_BUFFER_SIZE,
          (unsigned int)deskos_native64_size - KRNL_BUFFER_SIZE);
    stage(KRNL_NATIVE_64_ENTER, 0, 0);
#else
    if (entry) {
        sprintf(NATIVE_LINE, "bload\"%s\",u%u,b0:bank%u:sys%u",
                name, device, entry < 0x4000 ? 15 : 0, (unsigned int)entry);
    } else {
        sprintf(NATIVE_LINE, "run\"%s\",u%u", name, device);
    }
    stage(KRNL_NATIVE_128_CODE, deskos_native128, (unsigned int)deskos_native128_size);
    stage(KRNL_NATIVE_128_ENTER, 0, 0);
#endif
    return 0;

usage:
    utility_write(NATIVE_USAGE "\r\n");
    return 1;
bad_file:
    utility_write(NATIVE_PRG "\r\n");
    return 1;
}
