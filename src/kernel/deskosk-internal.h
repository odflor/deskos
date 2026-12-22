#ifndef DESKOSK_INTERNAL_H
#define DESKOSK_INTERNAL_H

#include "deskosk-abi.h"
#include "deskosk-memory.h"
#include "disk-api.h"

extern unsigned char reu_detected, reu_slots, mounted;
extern unsigned char expanded_hardware;
extern const char* cmdp_arguments;
extern unsigned char cmdp_basic_drive;
extern unsigned char current_drive;
extern unsigned char shell_active;

#define KRNL_BANK1_COMMON_SAVE_SIZE 0x1F7
void krnl_bank1_prepare(unsigned char device);
void krnl_bank1_finish(void);
void krnl_bank1_store(unsigned int address);
void __fastcall__ krnl_bank1_fetch(unsigned int address);
int krnl_bank1_run(unsigned int address);
void krnl_keyboard_editor_keys(unsigned char enable);

#include "../lib/tui.h"
#define DESKTOP_APPLICATION 5
unsigned char krnl_desktop(char* selected);
unsigned char krnl_cmd_name(const char* name);
unsigned char krnl_applications(char* selected);
void krnl_browse_from_shell(void);
void krnl_shell_frame(void);
void krnl_status(const char* text);
void krnl_status_error(const char* text);
void krnl_console_start(const char* name);
void krnl_transfer_begin(const char* title, unsigned int size);
void krnl_shell_menu(void);
void krnl_service_dispatch(void);
unsigned char krnl_disk_send_command(unsigned char device, const char* command);
void krnl_disk_dispatch(void);
void krnl_directory_dispatch(void);
void krnl_directory_close(void);
unsigned char krnl_shell_dispatch(void);
void krnl_disk_finish(void);
unsigned char krnl_disk_busy(void);
void krnl_disk_copy(void);

#endif
