#ifndef DESKOS_SIDPLAYER_H
#define DESKOS_SIDPLAYER_H

#include "music.h"

unsigned char sidplayer_load(const char* name, unsigned char device);
void sidplayer_play(unsigned char mode);
#ifndef MUS_PLAYER
/* Imports the available rows and returns nonzero if the grid was too short. */
unsigned char sidplayer_import(struct mus_song* song);
unsigned char sidplayer_save(const struct mus_song* song, const char* name,
                             unsigned char device, unsigned char replace);
#endif

#endif
