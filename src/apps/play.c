#include <string.h>
#include "../locale/locale.h"
#include "music.h"
#include "sidplayer.h"

int main(void)
{
    char name[17], *args, *mode_name;
    unsigned char device, mode = 0, size, result;

    KRNL_REQUEST.x = KRNL_FRAME_PLAY;
    mus_call(KRNL_FRAME_DRAW);
    mus_call(KRNL_ARGS);
    device = KRNL_REQUEST.y;
    args = (char*)KRNL_REQUEST.data;
    if (*args && args[1] == ':') {
        if (*args >= 'a' && *args <= 'd') device = *args - 'a' + 8;
        else if (*args >= 'A' && *args <= 'D') device = *args - 'A' + 8;
        else if (*args == 'm' || *args == 'M') device = 0;
        else if (*args != '.') goto usage;
        args += 2;
    }
    size = strcspn(args, " \t");
    if (!size || size > 16) goto usage;
    memcpy(name, args, size);
    name[size] = 0;
    if (!mus_name(name, 1)) goto usage;
    mode_name = args + size;
    mode_name += strspn(mode_name, " \t");
    if (*mode_name) {
        mode = mus_sound_mode(mode_name);
        if (mode == 255) goto usage;
    }
    result = sidplayer_load(name, device);
    if (result) {
        mus_print(result == MUS_INVALID ? TXT_MUS_INVALID "\r\n" : TXT_MUS_READ_FAILED "\r\n");
        return 1;
    }
    mus_print(name);
    mus_print("\r\n");
    sidplayer_play(mode);
    return 0;

usage:
    mus_print(TXT_MUS_USAGE "\r\n");
    mus_print(TXT_PLAY_HELP "\r\n");
    return 1;
}
