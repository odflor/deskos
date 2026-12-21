#ifndef DESKOS_FILE_PROGRESS_H
#define DESKOS_FILE_PROGRESS_H

void file_progress_start(const char* name, unsigned char saving);
void file_progress_tick(void);
/* A null device edits a subtitle. Returns 2 for file list or subtitle removal. */
unsigned char file_name_input(char* name, unsigned char* device);

#endif
