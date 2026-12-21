#ifndef DESKOS_BOOT_H
#define DESKOS_BOOT_H

#define DESKOS_KERNEL_ADDRESS 0x1400u
#define DESKOS_BOOT_LOAD_SHELL ((unsigned char (*)(void))0xB383)
#define DESKOS_BOOT_STATUS ((unsigned int (*)(void))0xB386)

#endif
