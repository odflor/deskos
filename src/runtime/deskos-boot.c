#include <c128.h>
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "deskos-boot.h"
#include "deskos-branding.h"
#include "../kernel/deskosk-abi.h"
#include "../kernel/deskosk-memory.h"
#include "../kernel/reu.h"
#include "../locale/locale.h"

#define BOOT_LFN 3
#define BOOT_CHUNK 256u
#define BAR_X ((KRNL_TUI_WIDTH - BAR_WIDTH) / 2)
#define BAR_Y 21
#define BAR_WIDTH DESKOS_PROGRESS_WIDTH
#define BAR_COLOR_WIDTH DESKOS_PROGRESS_STRIPE
#define KERNAL_IO_STATUS (*(volatile unsigned char*)0x90)

static unsigned char phase;
static unsigned char expansion_banks, expansion_hardware;
void boot_bind_keys(void);

static void splash(void)
{
    unsigned char row, column;

    videomode(VIDEOMODE_80COL);
    (*(volatile unsigned char*)0xD011) &= 0x6f;
    (*(volatile unsigned char*)0xD030) |= 1;
    bgcolor(COLOR_BLACK);
    bordercolor(COLOR_BLACK);
    cursor(0);
    clrscr();
    textcolor(COLOR_CYAN);
    for (row = 0; row < sizeof(deskos_logo) / sizeof(deskos_logo[0]); ++row) {
        gotoxy(19, 9 + row);
        for (column = 0; deskos_logo[row][column]; ++column) {
            cputc(deskos_logo[row][column] == '#' ? DESKOS_LOGO_PIXEL : ' ');
        }
    }
    textcolor(COLOR_GRAY2);
    cputcxy(BAR_X - 1, BAR_Y, '[');
    chline(BAR_WIDTH);
    cputc(']');
    phase = 0;
}

static void boot_tick(void)
{
    unsigned char i, x, cell;

    x = phase ? phase - 1 : BAR_WIDTH - 1;
    textcolor(COLOR_GRAY2);
    chlinexy(BAR_X + x, BAR_Y, 1);
    revers(1);
    x = phase;
    gotoxy(BAR_X + x, BAR_Y);
    for (i = 0; i < sizeof(deskos_colors); ++i) {
        textcolor(deskos_colors[i]);
        for (cell = 0; cell < BAR_COLOR_WIDTH; ++cell) {
            cputc(' ');
            if (++x == BAR_WIDTH) {
                x = 0;
                gotoxy(BAR_X, BAR_Y);
            }
        }
    }
    revers(0);
    if (++phase == BAR_WIDTH) phase = 0;
}

static unsigned char load_image(const char* name, unsigned int address,
                                unsigned int size, const unsigned char* prefix,
                                unsigned char prefix_size)
{
    unsigned char header[2];
    unsigned int offset = 0, chunk;

    if (cbm_open(BOOT_LFN, 8, CBM_READ, name)) return 0;
    if (cbm_read(BOOT_LFN, header, prefix_size) == prefix_size &&
        !memcmp(header, prefix, prefix_size)) {
        while (offset < size) {
            chunk = size - offset;
            if (chunk > BOOT_CHUNK) chunk = BOOT_CHUNK;
            if (cbm_read(BOOT_LFN, (void*)(address + offset), chunk) != (int)chunk)
                break;
            offset += chunk;
            boot_tick();
        }
    }
    cbm_close(BOOT_LFN);
    return offset == size;
}

unsigned char boot_load_shell(void)
{
    static const unsigned char language = DESKOS_LANGUAGE_ID;
    return load_image("shell", DESKOS_SHELL_START, SHELL_IMAGE_SIZE, &language, 1);
}

unsigned int boot_status(void)
{
    unsigned char reu = expansion_banks;
    unsigned char device, status;
    char capacity[5];

    for (device = 8; device <= 11; ++device) {
        cputc('A' + device - 8);
        cputc(':');
        KERNAL_IO_STATUS = 0;
        cbm_k_listen(device);
        cbm_k_second(0x6f);
        status = cbm_k_readst();
        cbm_k_unlsn();
        if (status) {
            cputs(TXT_BOOT_DRIVE_MISSING);
        } else {
            cputs(" IEC ");
            cputs(utoa(device, capacity, 10));
            cputs(".\r\n");
        }
    }
    KERNAL_IO_STATUS = 0;
    if (reu) {
        cputs(expansion_hardware == KRNL_EXPANDED_REU ? TXT_REU_DETECTED
                                                      : TXT_GEORAM_DETECTED);
        if (reu >= 16) {
            cputs(utoa(reu == KRNL_REU_16MIB ? 16 : reu >> 4, capacity, 10));
            cputs(" MB.\r\n");
        } else {
            cputs(utoa((unsigned int)reu << 6, capacity, 10));
            cputs(" KB.\r\n");
        }
    }
    boot_bind_keys();
    return reu | ((unsigned int)expansion_hardware << 8);
}

static void load_expansion(void)
{
    static const unsigned char header[] = {
        (unsigned char)EXPANDED_DRIVER_ADDRESS, EXPANDED_DRIVER_ADDRESS >> 8
    };
    static const unsigned char probe_header[] = {
        (unsigned char)DESKOS_SHELL_START, DESKOS_SHELL_START >> 8
    };
    unsigned int detected;

retry:
    if (!load_image("ramprobe", DESKOS_SHELL_START, EXPANDED_PROBE_SIZE,
                    probe_header, sizeof(probe_header))) goto failed;
    detected = ((unsigned int (*)(void))DESKOS_SHELL_START)();
    expansion_hardware = detected >> 8;
    expansion_banks = detected;
    if (expansion_hardware == KRNL_EXPANDED_REU) {
        if (load_image("reu.drv", EXPANDED_DRIVER_ADDRESS, REU_DRIVER_SIZE,
                       header, sizeof(header))) return;
    } else if (expansion_hardware == KRNL_EXPANDED_GEO) {
        if (load_image("geo.drv", EXPANDED_DRIVER_ADDRESS, GEO_DRIVER_SIZE,
                       header, sizeof(header))) return;
    } else {
        volatile unsigned int delay;
        textcolor(COLOR_WHITE);
        cputsxy(14, 18, TXT_REU_REQUIRED);
        for (;;) {
            boot_tick();
            for (delay = 4000; delay; --delay) {}
        }
    }

failed:
    cputsxy(8, 23, TXT_EXPANSION_LOAD_ERROR);
    cgetc();
    splash();
    goto retry;
}

void main(void)
{
    static const unsigned char kernel_address[] = {
        (unsigned char)DESKOS_KERNEL_ADDRESS, DESKOS_KERNEL_ADDRESS >> 8
    };

    splash();
    boot_tick();
    while (!load_image("kernel", DESKOS_KERNEL_ADDRESS, KERNEL_IMAGE_SIZE,
                       kernel_address, sizeof(kernel_address))) {
        textcolor(COLOR_LIGHTRED);
        cputsxy(8, 23, TXT_BOOT_LOAD_ERROR);
        cgetc();
        splash();
        boot_tick();
    }
    load_expansion();
    ((void (*)(void))DESKOS_KERNEL_ADDRESS)();
}
