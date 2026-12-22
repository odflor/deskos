#ifndef DESKOSK_CONTEXT_H
#define DESKOSK_CONTEXT_H

/* Captured at an app-to-kernel call. The hardware stack contains the
 * saved A/X/Y/P and the return address of the app's call to $0E00. */
#define KRNL_CONTEXT_DEVICE (2 + 26 + 256)
#define KRNL_WINDOW_BYTES 15
#define KRNL_CONTEXT_SIZE (KRNL_CONTEXT_DEVICE + 1 + KRNL_WINDOW_BYTES)
extern unsigned char deskosk_context[KRNL_CONTEXT_SIZE];
extern unsigned char bank1_suspend_pending;
void krnl_bank1_capture_context(void);
int krnl_bank1_resume(void);
unsigned char krnl_session_hotkey(unsigned char key);
void krnl_session_suspend(void);
void krnl_session_desktop(void);
void krnl_minimize(void);
void krnl_paint_sessions(void);
unsigned char krnl_image(unsigned char slot, unsigned char command);
extern unsigned char krnl_menu_planes[];
unsigned char krnl_session_launch(void);
unsigned char krnl_program_slot(const char* root);
void krnl_return_to_shell(unsigned char slot);
void krnl_session_set_program(const char* name, unsigned int size);
unsigned char krnl_session_menu(void);
void krnl_session_switch_pending(void);

void krnl_index_sessions(void);
unsigned char krnl_session_confirm_exit(const char* question);

#endif
