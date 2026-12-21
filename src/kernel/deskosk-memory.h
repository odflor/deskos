#ifndef DESKOSK_MEMORY_H
#define DESKOSK_MEMORY_H

extern unsigned char deskos_shell_start[];
#define DESKOS_SHELL_HISTORY_SIZE 80
extern char deskos_shell_history[DESKOS_SHELL_HISTORY_SIZE];
#define CMDP_BANK1_START 0x1000u
#define CMDP_BANK1_END   0xC000u
#define CMDP_BANK1_SIZE  (CMDP_BANK1_END - CMDP_BANK1_START)

#endif
