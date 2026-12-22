#include "../lib/tui.h"
#include <cbm.h>
#include <conio.h>
#include <stdio.h>
#include <string.h>
#include "../kernel/filename.h"
#include "../locale/locale.h"
#include "music.h"

#define VERTICAL_HIGH (*(volatile unsigned char*)0xD011 & 0x80)
#define RASTER_LOW (*(volatile unsigned char*)0xD012)

#define METER_WIDTH 18
static const char* const modes[] = {
    "mono", "d420", "d440", "d460", "d480", "d4a0", "d4c0", "d4e0", "de00"
};
static const unsigned int sid_addresses[] = {
    0, 0xD420, 0xD440, 0xD460, 0xD480, 0xD4A0, 0xD4C0, 0xD4E0, 0xDE00
};
static const unsigned char meter_colors[MUS_TRACKS] = {
    COLOR_LIGHTGREEN, COLOR_LIGHTRED, COLOR_LIGHTBLUE,
    COLOR_YELLOW, COLOR_PURPLE, COLOR_WHITE
};
static unsigned char sound_mode, meter_tracks, meter_y, meter_spacing, meter_x, lyric_y;
static unsigned char meter_level[MUS_TRACKS], meter_peak[MUS_TRACKS], meter_drawn[MUS_TRACKS], meter_tick;
#ifdef MUS_PLAYER
static unsigned char silent_sid[25];
#else
static unsigned char mute_mask[MUS_TRACKS], voice_control[MUS_TRACKS];
#endif

void mus_call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

void mus_draw(unsigned char x, unsigned char y, unsigned char width,
              unsigned char style, const char* text)
{
    krnl_tui_text_span(x, y, width, style, (const unsigned char*)text);
}

unsigned char mus_name(char* name, unsigned char add_extension)
{
    char* dot;

    if (!krnl_valid_filename(name)) return 0;
    dot = strchr(name, '.');
    if (dot) return stricmp(dot, ".mus") == 0;
    if (!add_extension || strlen(name) > 12) return 0;
    strcat(name, ".mus");
    return 1;
}

#ifndef MUS_PLAYER
void mus_new(struct mus_song* song)
{
    unsigned char i;

    memset(song, 0, sizeof(*song));
    song->tempo = 120;
    song->orders = 1;
    for (i = 0; i < MUS_CUES; ++i) song->cues[i].order = MUS_CUE_UNUSED;
}
#endif

unsigned char mus_open(const char* name, unsigned char device, unsigned char type, unsigned char op)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = type;
    mus_call(op);
    return KRNL_REQUEST.x;
}

unsigned char mus_close(unsigned char handle, unsigned char abort)
{
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = abort;
    mus_call(KRNL_DISK_CLOSE);
    return KRNL_REQUEST.result;
}


#ifndef MUS_PLAYER
unsigned char mus_disk_command(const char* command, const char* name,
                                  const char* source, unsigned char device)
{
    char* data = (char*)KRNL_REQUEST.data;

    strcpy(data, command);
    strcat(data, name);
    if (source) {
        strcat(data, "=0:");
        strcat(data, source);
    }
    KRNL_REQUEST.device = device;
    mus_call(KRNL_DISK_COMMAND);
    return KRNL_REQUEST.result;
}

#endif

const char* mus_sound_name(unsigned char mode)
{
    return modes[mode];
}

#ifdef MUS_PLAYER
void mus_print(const char* text)
{
    unsigned char count = strlen(text);
    memcpy(KRNL_REQUEST.data, text, count);
    KRNL_REQUEST.count = count;
    KRNL_REQUEST.style = 0;
    mus_call(KRNL_FRAME_WRITE);
}

unsigned char mus_sound_mode(const char* name)
{
    unsigned char mode;

    for (mode = 0; mode < MUS_SOUND_MODES; ++mode) {
        if (!stricmp(name, modes[mode])) return mode;
    }
    return 255;
}
#endif

static void sid_setup(volatile unsigned char* sid, unsigned char volume)
{
    unsigned char i;

    sid[24] = 0;
    /* Clear the voices and filter registers before enabling output. */
    for (i = 0; i < 24; ++i) sid[i] = 0;
    sid[24] = volume;
}

unsigned int mus_frequency(unsigned char note, unsigned char fps)
{
    /* Octave 6 frequency words for the PAL and NTSC SID clocks. */
    static const unsigned int pal[] = {17820,18880,20003,21192,22452,23787,25202,26700,28288,29970,31752,33640u};
    static const unsigned int ntsc[] = {17167,18188,19270,20415,21629,22916,24278,25722,27251,28872,30589,32407};
    unsigned int frequency = (fps == 50 ? pal : ntsc)[note % 12];
    unsigned char octave = note / 12;

    if (octave < 7) return frequency >> (6 - octave);
    return frequency <= 32767u ? frequency << 1 : 65535u;
}

#ifndef MUS_PLAYER
static void sid_event(unsigned char track, unsigned char note,
                      unsigned char wave, unsigned char fps)
{
    unsigned int frequency;
    volatile unsigned char* voice;

    if (!note) return;
    voice = mus_sid(track / 3) + (track % 3) * 7;
    MUS_CONTROL(voice, track, 0);
    if (note == MUS_CUT) return;
    frequency = mus_frequency(note - 1, fps);
    voice[0] = (unsigned char)frequency;
    voice[1] = frequency >> 8;
    voice[2] = 0;
    voice[3] = 8;
    voice[5] = 0x26;
    voice[6] = 0xA5;
    MUS_CONTROL(voice, track, (0x10 << wave) | 1);
}
#endif

static void next_frame(void)
{
    while (VERTICAL_HIGH) { }
    while (!VERTICAL_HIGH) { }
}

static unsigned char video_rate(void)
{
    next_frame();
    while (VERTICAL_HIGH) {
        if (RASTER_LOW >= 32) return 50;
    }
    return 60;
}

volatile unsigned char* mus_sid(unsigned char chip)
{
#ifdef MUS_PLAYER
    if (chip && !sound_mode) return silent_sid;
#endif
    return (volatile unsigned char*)(chip ? sid_addresses[sound_mode] : 0xD400);
}

#ifndef MUS_PLAYER
void mus_control(unsigned char track, unsigned char value)
{
    voice_control[track] = value;
    mus_sid(track / 3)[(track % 3) * 7 + 4] = value & mute_mask[track];
}
#endif

void mus_level(unsigned char voice, unsigned char level)
{
    meter_level[voice] = level ? (level >> 1) + 3 : 0;
}

void mus_attack(unsigned char voice)
{
    meter_peak[voice] = METER_WIDTH;
}

void mus_lyric(const char* text)
{
    mus_draw(meter_x, lyric_y, MUS_CUE_WIDTH, KRNL_TUI_POPUP, text);
}

unsigned char mus_audio_start(unsigned char mode, unsigned char tracks)
{
    unsigned char i;
    char label[] = "SID1-1";

    sound_mode = mode;
    sid_setup(mus_sid(0), MUS_START_VOLUME);
    if (mode) sid_setup(mus_sid(1), MUS_START_VOLUME);
    meter_tracks = tracks;
    meter_tick = 0;
    memset(meter_level, 0, sizeof(meter_level));
    memset(meter_peak, 0, sizeof(meter_peak));
    memset(meter_drawn, 0, sizeof(meter_drawn));
#ifdef MUS_PLAYER
    mus_print(TXT_MUS_PLAY_TITLE);
    mus_print(" (");
    mus_print(mus_sound_name(mode));
    mus_print(")\r\n");
    mus_print(TXT_MUS_STOP "\r\n");
    for (i = 0; i <= tracks; ++i) mus_print("\r\n");
    KRNL_REQUEST.style = 0;
    mus_call(KRNL_CONSOLE_POSITION);
    lyric_y = KRNL_REQUEST.y - 1;
    meter_y = lyric_y - tracks;
    meter_spacing = 1;
    meter_x = 10;
#else
    memset(mute_mask, 255, sizeof(mute_mask));
    memset(voice_control, 0, sizeof(voice_control));
    KRNL_REQUEST.x = KRNL_FRAME_PLAY;
    mus_call(KRNL_FRAME_DRAW);
    mus_draw(8, 3, 20, KRNL_TUI_TEXT, mus_sound_name(mode));
    mus_draw(0, KRNL_STATUS_ROW, 79, KRNL_TUI_ACCENT | 128, TXT_MUS_PREVIEW_STATUS);
    meter_y = 6;
    meter_spacing = 2;
    meter_x = 18;
    lyric_y = 19;
#endif
    for (i = 0; i < tracks; ++i) {
        label[3] = '1' + i / 3;
        label[5] = '1' + i % 3;
        mus_draw(meter_x - 8, meter_y + i * meter_spacing, 6, KRNL_TUI_TEXT, label);
    }
    return video_rate();
}

unsigned char mus_audio_frame(void)
{
    char bar[METER_WIDTH + 1];
    unsigned char i, last, level, low, width, style;

    next_frame();
    i = meter_tick;
    if (++meter_tick == meter_tracks) meter_tick = 0;
    last = meter_drawn[i];
    level = meter_level[i];
    if (meter_peak[i] > level) {
        level = meter_peak[i];
    }
    if (meter_peak[i]) meter_peak[i] -= 3;
#ifndef MUS_PLAYER
    level &= mute_mask[i];
#endif
    if (last != level) {
        style = meter_colors[i];
        if (last < level) {
            low = last;
            width = level - last;
            style |= 0x80;
        } else {
            width = last - level;
            low = level;
        }
        memset(bar, ' ', width);
        bar[width] = 0;
        meter_drawn[i] = level;
        mus_draw(meter_x + low, meter_y + i * meter_spacing, width, style, bar);
    }
    mus_call(KRNL_KEY_POLL);
#ifndef MUS_PLAYER
    i = KRNL_REQUEST.result - '1';
    if (i < meter_tracks) {
        mute_mask[i] ^= 255;
        mus_control(i, voice_control[i]);
    }
#endif
    return KRNL_REQUEST.result == 27 || KRNL_REQUEST.result == 3;
}

void mus_audio_stop(void)
{
    sid_setup(mus_sid(0), 0);
    if (sound_mode) sid_setup(mus_sid(1), 0);
#ifdef MUS_PLAYER
    mus_draw(0, lyric_y + 1, 0, KRNL_TUI_TEXT, "");
#else
    krnl_tui_clear();
#endif
}

#ifndef MUS_PLAYER
void mus_play(const struct mus_song* song, unsigned char mode)
{
    unsigned char tracks = mode ? MUS_TRACKS : 3;
    unsigned char fps = mus_audio_start(mode, tracks), order, row, track, i, stop = 0, note;
    unsigned int phase = 0, threshold = fps * 60u, step = song->tempo * 4u;
    const unsigned char (*pattern)[MUS_TRACKS];
    const struct mus_cue* cue;
    for (order = 0; order < song->orders && !stop; ++order) {
        pattern = song->notes[song->order[order]];
        for (row = 0; row < MUS_ROWS && !stop; ++row) {
            for (track = 0; track < tracks; ++track) {
                note = pattern[row][track];
                sid_event(track, note, song->wave[track], fps);
                if (note) {
                    if (note != MUS_CUT) mus_attack(track);
                    mus_level(track, note == MUS_CUT ? 0 : 16);
                }
            }
            for (i = 0; i < MUS_CUES; ++i) {
                cue = &song->cues[i];
                if (cue->order == order && cue->row == row) {
                    mus_lyric(cue->text);
                    break;
                }
            }
            do {
                phase += step;
                stop = mus_audio_frame();
            } while (phase < threshold && !stop);
            if (phase >= threshold) phase -= threshold;
        }
    }
    mus_audio_stop();
}
#endif
