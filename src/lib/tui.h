#ifndef DESKOS_TUI_H
#define DESKOS_TUI_H

#include <conio.h>
#include "../kernel/deskosk-abi.h"
#include "../kernel/deskosk-memory.h"

void krnl_tui_reset(void);
#define krnl_tui_clear() do { krnl_tui_reset(); cursor(0); } while (0)
void krnl_tui_text_span(unsigned char x, unsigned char y, unsigned char width,
                       unsigned char style, const unsigned char* text);
void krnl_tui_box(unsigned char x, unsigned char y, unsigned char width,
                  unsigned char height, const char* title, const char* keys);
/* Each group supplies its x coordinate, item count and terminated labels.
 * Pass the system bar for multiple groups, a dialog title for a single group.
 * Empty labels are separators. Result 0 cancels, otherwise it is a 1-based item index. */
void tui_menu(const unsigned char* definition, unsigned int size, const char* title);
void tui_dialog(const char* title, const char* message, const char* keys, unsigned char input);
unsigned char tui_application_key(void);
void krnl_tui_pick_file(void);

#endif
