#include "../lib/tui.h"
#include "../locale/locale.h"
#include "../kernel/deskosk-abi.h"
#include "basic-code.h"
#include <cbm.h>
#include <stdlib.h>
#include <string.h>

#define CODE_ERROR "Invalid BASIC p-code or runtime error."
#ifdef DESKOS_BASIC_EDITOR
#define RETURN_TIP "Press Enter or Esc to return to the BASIC editor."
#define ARRAY_ERROR "The editor supports up to 7 arrays per run. Use BASRUN."
#else
#define RETURN_TIP "Press Enter or Esc to return to DESK-OS."
#endif

#ifdef DESKOS_BASIC_EDITOR
#define ARRAY_SLOTS BASIC_EDITOR_ARRAYS
static unsigned char array_slot[26], slots;
static unsigned char array_limit;
#else
#define ARRAY_SLOTS 26
#endif

static const unsigned char* code;
static int variables[26], stack[64];
static unsigned int returns[32], size, pc, random_state;
static unsigned char sp, rp, pending_key, cancelled, fault;
#ifdef DESKOS_BASIC_EDITOR
#define arrays basic_workspace.arrays
#else
static int arrays[ARRAY_SLOTS][BASIC_ARRAY_SIZE];
#endif

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0e00)();
}

static void console(const unsigned char* data, unsigned int count)
{
    unsigned char chunk;
    while (count) {
        chunk = count > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : count;
        memcpy(KRNL_REQUEST.data, data, chunk);
        KRNL_REQUEST.style = 1;
        KRNL_REQUEST.count = chunk;
        call(KRNL_CONSOLE_WRITE);
        data += chunk;
        count -= chunk;
    }
}

static void newline(void)
{
    KRNL_REQUEST.data[0] = '\r';
    KRNL_REQUEST.data[1] = '\n';
    KRNL_REQUEST.style = 0;
    KRNL_REQUEST.count = 2;
    call(KRNL_CONSOLE_WRITE);
}

void basic_vm_message(const char* text)
{
    console((const unsigned char*)text, strlen(text));
    newline();
}

void basic_vm_wait(void)
{
    KRNL_REQUEST.style = 0;
    call(KRNL_CONSOLE_POSITION);
    KRNL_REQUEST.x = 0;
    KRNL_REQUEST.style = KRNL_TUI_TEXT;
    KRNL_REQUEST.count = sizeof(RETURN_TIP) - 1;
    memcpy(KRNL_REQUEST.data, RETURN_TIP, sizeof(RETURN_TIP));
    krnl_tui_text_span(KRNL_REQUEST.x, KRNL_REQUEST.y, KRNL_REQUEST.count,
                       KRNL_REQUEST.style, KRNL_REQUEST.data);
    do {
        call(KRNL_KEY_READ);
    } while (KRNL_REQUEST.result != 13 && KRNL_REQUEST.result != 27);
}

static void poll(void)
{
    unsigned char key;
    call(KRNL_KEY_POLL);
    key = KRNL_REQUEST.result;
    if (key == 27) cancelled = 1;
    else if (key) pending_key = key;
}

static unsigned char fetch(void)
{
    if (pc >= size) {
        fault = 1;
        return 0;
    }
    return code[pc++];
}

static unsigned int word(void)
{
    unsigned int low = fetch();
    return low | ((unsigned int)fetch() << 8);
}

static int pop(void)
{
    if (sp) return stack[--sp];
    fault = 1;
    return 0;
}

static void push(int value)
{
    if (sp < sizeof(stack) / sizeof(stack[0])) stack[sp++] = value;
    else fault = 1;
}

static void arithmetic(unsigned char op)
{
    int b = pop();
    int a = pop();
    switch (op) {
        case BC_ADD: push((unsigned int)a + b); break;
        case BC_SUB: push((unsigned int)a - b); break;
        case BC_MUL: push((unsigned int)a * b); break;
        case BC_DIV: case BC_MOD:
            if (!b) fault = 1;
            else if (a == (-32767 - 1) && b == -1) push(op == BC_DIV ? a : 0);
            else push(op == BC_DIV ? a / b : a % b);
            break;
        case BC_EQ: push(a == b); break;
        case BC_NE: push(a != b); break;
        case BC_LT: push(a < b); break;
        case BC_LE: push(a <= b); break;
        case BC_GT: push(a > b); break;
        case BC_GE: push(a >= b); break;
    }
}

static void variable(unsigned char op)
{
    unsigned char v = fetch();
    int index, value;
    if (v >= 26) {
        fault = 1;
        return;
    }
    if (op == BC_LOAD) push(variables[v]);
    else if (op == BC_STORE) variables[v] = pop();
    else {
        value = op == BC_PUT ? pop() : 0;
        index = pop();
        if (index < 0 || index >= BASIC_ARRAY_SIZE) fault = 1;
        else {
#ifdef DESKOS_BASIC_EDITOR
            if (!array_slot[v]) {
                if (slots == ARRAY_SLOTS) {
                    array_limit = 1;
                    fault = 1;
                    return;
                }
                array_slot[v] = ++slots;
            }
            v = array_slot[v] - 1;
#endif
            if (op == BC_PUT) arrays[v][index] = value;
            else push(arrays[v][index]);
        }
    }
}

static void wait_frames(int frames)
{
    volatile unsigned char* raster_high = (volatile unsigned char*)0xd011;
    while (frames-- > 0 && !cancelled) {
        while (*raster_high & 0x80) {}
        while (!(*raster_high & 0x80)) {}
        poll();
    }
}

static unsigned char execute(void)
{
    unsigned char op, instructions = 0;
    unsigned int operand;
    int x, y;
    char digits[8];

    pc = BASIC_HEADER_SIZE;
    while (!fault && !cancelled) {
        if (!(instructions++ & 15)) poll();
        if (cancelled) break;
        op = fetch();
        if (fault) break;
        if (op >= BC_ADD && op <= BC_GE && op != BC_NEG) {
            arithmetic(op);
            continue;
        }
        switch (op) {
            case BC_END: return !sp && !fault;
            case BC_PUSH: push(word()); break;
            case BC_LOAD: case BC_STORE: case BC_GET: case BC_PUT: variable(op); break;
            case BC_NEG: x = pop(); push(0u - (unsigned int)x); break;
            case BC_JUMP: case BC_IF: case BC_CALL:
                operand = word();
                if (operand < BASIC_HEADER_SIZE || operand >= size) {
                    fault = 1;
                    break;
                }
                if (op == BC_CALL) {
                    if (rp >= sizeof(returns) / sizeof(returns[0])) {
                        fault = 1;
                        break;
                    }
                    returns[rp++] = pc;
                }
                if (op != BC_IF || pop()) pc = operand;
                break;
            case BC_RETURN:
                if (rp) pc = returns[--rp];
                else fault = 1;
                break;
            case BC_PRINT:
                itoa(pop(), digits, 10);
                console((const unsigned char*)digits, strlen(digits));
                break;
            case BC_TEXT:
                operand = word();
                if (operand > size - pc) fault = 1;
                else {
                    console(code + pc, operand);
                    pc += operand;
                }
                break;
            case BC_NEWLINE: newline(); break;
            case BC_CLEAR: krnl_tui_clear(); break;
            case BC_LOCATE:
                x = pop();
                y = pop();
                if (x < 1 || x > 80 || y < 1 || y > 25) fault = 1;
                else {
                    KRNL_REQUEST.x = x - 1;
                    KRNL_REQUEST.y = y - 1;
                    KRNL_REQUEST.style = 1;
                    call(KRNL_CONSOLE_POSITION);
                }
                break;
            case BC_KEY:
                poll();
                push(pending_key);
                pending_key = 0;
                break;
            case BC_RND:
                x = pop();
                if (x <= 0) fault = 1;
                else {
                    random_state = random_state * 25173u + 13849u;
                    push((random_state >> 1) % x);
                }
                break;
            case BC_WAIT: x = pop(); if (x > 0) wait_frames(x); break;
            default: fault = 1; break;
        }
    }
    return !fault;
}

void basic_vm_run(const unsigned char* program, unsigned int length)
{
    code = program;
    size = length;
    sp = rp = pending_key = cancelled = fault = 0;
    random_state = 0x9127;
    memset(variables, 0, sizeof(variables));
    memset(arrays, 0, sizeof(arrays));
#ifdef DESKOS_BASIC_EDITOR
    slots = 0;
    array_limit = 0;
    memset(array_slot, 0, sizeof(array_slot));
#endif
    if (size <= BASIC_HEADER_SIZE || memcmp(code, BASIC_HEADER, BASIC_HEADER_SIZE) || !execute()) {
        newline();
#ifdef DESKOS_BASIC_EDITOR
        basic_vm_message(array_limit ? ARRAY_ERROR : CODE_ERROR);
#else
        basic_vm_message(CODE_ERROR);
#endif
    } else newline();
    if (!cancelled) basic_vm_wait();
}
