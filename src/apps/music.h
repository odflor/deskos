#ifndef DESKOS_MUSIC_H
#define DESKOS_MUSIC_H

#include "../kernel/deskosk-abi.h"

#define MUS_TRACKS 6
#define MUS_PATTERNS 16
#define MUS_ORDERS 16
#define MUS_CUT 97
#define MUS_ROWS 32
#define MUS_CUES 24
#define MUS_CUE_WIDTH 40
#define MUS_CUE_UNUSED 255
#define MUS_MIN_BPM 32
#define MUS_MAX_BPM 250
#define MUS_SOUND_MODES 9
#define MUS_START_VOLUME 15

#define MUS_OK 0
#define MUS_ERROR 1
#define MUS_INVALID 2
#define MUS_RECOVER 3
#define MUS_BACKUP 4

#ifndef MUS_PLAYER
struct mus_cue {
    unsigned char order, row;
    char text[MUS_CUE_WIDTH + 1];
};

/* In-memory editor grid. Saved songs use SIDPlayer voice streams. */
struct mus_song {
    unsigned char tempo, orders;
    unsigned char order[MUS_ORDERS], wave[MUS_TRACKS];
    unsigned char notes[MUS_PATTERNS][MUS_ROWS][MUS_TRACKS];
    struct mus_cue cues[MUS_CUES];
};
void mus_new(struct mus_song* song);
void mus_play(const struct mus_song* song, unsigned char mode);
#endif

void mus_call(unsigned char operation);
void mus_draw(unsigned char x, unsigned char y, unsigned char width,
              unsigned char style, const char* text);
unsigned char mus_name(char* name, unsigned char add_extension);
unsigned char mus_open(const char* name, unsigned char device, unsigned char type, unsigned char op);
unsigned char mus_close(unsigned char handle, unsigned char abort);
#ifndef MUS_PLAYER
unsigned char mus_disk_command(const char* command, const char* name,
                              const char* source, unsigned char device);
#endif
const char* mus_sound_name(unsigned char mode);
#ifdef MUS_PLAYER
unsigned char mus_sound_mode(const char* name);
void mus_print(const char* text);
#endif
unsigned int mus_frequency(unsigned char note, unsigned char fps);
unsigned char mus_audio_start(unsigned char mode, unsigned char tracks);
unsigned char mus_audio_frame(void);
void mus_audio_stop(void);
volatile unsigned char* mus_sid(unsigned char chip);
#ifdef MUS_PLAYER
#define MUS_CONTROL(reg, track, value) ((reg)[4] = (value))
#else
void mus_control(unsigned char track, unsigned char value);
#define MUS_CONTROL(reg, track, value) mus_control(track, value)
#endif
void mus_level(unsigned char voice, unsigned char level);
void mus_attack(unsigned char voice);
void mus_lyric(const char* text);

#endif
