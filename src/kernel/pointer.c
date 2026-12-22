#include <conio.h>
#include <time.h>
#include <cbm.h>
#include "deskosk-internal.h"

extern unsigned char ports[4];
void sample_ports(void);
void __fastcall__ invert_cell(unsigned offset);
unsigned char px = 40, py = 12;
static unsigned char devices = 3;
static unsigned char held, active, tick, old[2], started;

static signed char motion(unsigned char axis)
{
    unsigned char v = (ports[axis+2] >> 1) & 63;
    unsigned char d = (v - old[axis]) & 63;
    old[axis] = v;
    if (!started || ports[axis+2] >= 128) return 0;
    return d >= 32 ? d - 64 : d;
}

static unsigned char axis_pos(int v, unsigned char limit)
{
    if (v < 0) return 0;
    if (v > limit) return limit;
    return v;
}

/* Return zero on button press. In drag mode return on movement or release. */
unsigned char krnl_input(unsigned char drag)
{
    static unsigned char x = 120, y = 36;
    unsigned char now, joy, down, press, key = 0, nx, ny;
    unsigned pos = py * 80 + px;
    if (active) invert_cell(pos);
    for (;;) {
        if (kbhit()) {
            key = cgetc();
            if (!drag || key == CH_ESC) break;
        }
        now = (unsigned char)clock();
        if (now == tick) continue;
        tick = now;
        if (!devices) return cgetc();
        sample_ports();
        if (!(devices & 2)) ports[0] = 255;
        if (!(devices & 1)) ports[1] = ports[2] = ports[3] = 255;
        joy = ~ports[0];
        down = (joy | ~ports[1]) & 16;
        x = axis_pos((int)x + motion(0), 239);
        y = axis_pos((int)y - motion(1), 74);
        started = 1;
        if (!(now & 1)) {
            if (joy & 4) x = axis_pos((int)x - 3, 239);
            if (joy & 8) x = axis_pos((int)x + 3, 239);
            if (joy & 1) y = axis_pos((int)y - 3, 74);
            if (joy & 2) y = axis_pos((int)y + 3, 74);
        }
        nx = x / 3;
        ny = y / 3;
        if (nx != px || ny != py || down != held) {
            if (active) invert_cell(pos);
            px = nx;
            py = ny;
            pos = py * 80 + px;
            active = 1;
            invert_cell(pos);
            press = down && !held;
            held = down;
            if (drag || press) {
                key = down ? 0 : CH_ENTER;
                break;
            }
        }
    }
    if (active) invert_cell(pos);
    if (key && !drag) active = 0;
    return key;
}

unsigned char krnl_pick(unsigned char left, unsigned char width,
                        unsigned char count, unsigned char* item)
{
    unsigned char k = krnl_input(0);
    if (k) return k;
    if (px <= left || px >= left + width - 1 || py < 2 || py >= count + 2)
        return CH_ESC;
    *item = py - 2;
    return CH_ENTER;
}

void krnl_input_mode(void)
{
    if (KRNL_REQUEST.style == 1 && KRNL_REQUEST.x <= 3) {
        devices = KRNL_REQUEST.x;
        started = active = 0;
    } else if (KRNL_REQUEST.style) return;
    KRNL_REQUEST.x = devices;
    KRNL_REQUEST.result = 1;
}

void krnl_load_preferences(void)
{
    unsigned char status, data[5];
    unsigned char handle = krnl_file_open(8, "control.cfg", CBM_T_SEQ, 0, &status);
    if (!handle) return;
    if (krnl_file_transfer(handle, data, sizeof(data), 0) == 4 &&
        data[0] == 0x43 && data[1] == 0x50 && data[2] == 1 && data[3] <= 3)
        devices = data[3];
    krnl_file_close(handle, 0);
}
