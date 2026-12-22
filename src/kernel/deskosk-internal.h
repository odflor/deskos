#ifndef DESKOSK_INTERNAL_H
#define DESKOSK_INTERNAL_H

#include "deskosk-abi.h"
#include "deskosk-memory.h"
#include "disk-api.h"

extern unsigned char utility_active;
unsigned char krnl_is_application(const char* name);
extern unsigned char reu_detected, reu_slots, mounted;
extern unsigned char expanded_hardware;
extern const char* cmdp_arguments;
extern unsigned char cmdp_basic_drive;
extern unsigned char current_drive;
extern unsigned char shell_active;

#define KRNL_BANK1_COMMON_SAVE_SIZE 0x1F7
void __fastcall__ krnl_aux_fetch(unsigned int address);
void __fastcall__ krnl_aux_store(unsigned int address);
void krnl_bank1_prepare(unsigned char device);
void krnl_bank1_finish(void);
void krnl_bank1_store(unsigned int address);
void __fastcall__ krnl_bank1_fetch(unsigned int address);
int krnl_bank1_run(unsigned int address);
void krnl_keyboard_editor_keys(unsigned char enable);

#include "../lib/tui.h"
#define DESKTOP_APPLICATION 5
#define DESKTOP_CONTROL 6
unsigned char krnl_desktop(char* selected);
unsigned char krnl_cmd_name(const char* name);
unsigned char krnl_applications(char* selected);
void krnl_draw_workspace(void);
void __fastcall__ krnl_erase_menu(unsigned char x, unsigned char width, unsigned char rows);
extern unsigned char sessions_dirty;
void krnl_refresh_applications(void);
void krnl_window_reset(void);
void krnl_window_info(void);
void krnl_window_set(void);
void krnl_window_span(void);
void krnl_window_focus(void);
extern unsigned char px, py, pointer_group;
void krnl_input_mode(void);
void krnl_load_preferences(void);
void __fastcall__ invert_cell(unsigned offset);
unsigned char krnl_input(unsigned char drag);
unsigned char krnl_pick(unsigned char left, unsigned char width, unsigned char count, unsigned char* item);
void krnl_window_icons(void);
unsigned char krnl_window_key(unsigned char caret);
unsigned char krnl_window_enabled(void);
const char* krnl_window_label(unsigned char item);
unsigned char krnl_window_shortcut(unsigned char key);
extern const char menu_keys[];
void krnl_window_change(unsigned char item);
void krnl_window_frame(unsigned char kind);
void krnl_frame_write(void);
void krnl_shell_frame(void);
void krnl_status(const char* text);
void krnl_status_error(const char* text);
void krnl_output_wait(const char* message);
void krnl_console_start(const char* name);
void krnl_transfer_begin(const char* title, unsigned int size);
void krnl_menu_save(void);
void krnl_menu_restore(void);
/* Title spans include one space on each side. */
#define APPLICATIONS_X 9
#define FILE_X 5
#define SECOND_X (FILE_X + 6)
#define RUN_X (SECOND_X + 6)
extern unsigned char windows_x;
#define WINDOWS_X windows_x
#define HELP_X (WINDOWS_X + 9)
#define HELP_END (HELP_X + 6)
extern unsigned char krnl_menu_arrow;
unsigned char krnl_app_menu(unsigned char from_right, unsigned char groups);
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
