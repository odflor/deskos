#include "basic-code.h"
#include <string.h>

#define MAX_LABELS BASIC_MAX_LABELS
#ifdef DESKOS_BASIC_EDITOR
union BasicWorkspace basic_workspace;
#define labels basic_workspace.compiler.labels
#define jumps basic_workspace.compiler.jumps
#else
static BasicLabel labels[MAX_LABELS], jumps[MAX_LABELS];
#endif
static unsigned int label_count, jump_count, cursor, source_size, used;
static unsigned char (*source)(unsigned int);
static unsigned char* code;
static unsigned char failed, depth;
unsigned int basic_error_line;
unsigned int basic_error_offset;

static unsigned char peek(void)
{
    return cursor < source_size ? source(cursor) : 0;
}

static unsigned char upper(unsigned char c)
{
    if (c >= 0xc1 && c <= 0xda) return c - 0x80;
    if (c >= 0x61 && c <= 0x7a) return c - 0x20;
    return c;
}

static unsigned char letter(unsigned char c)
{
    c = upper(c);
    return c >= 0x41 && c <= 0x5a;
}

static void space(void)
{
    while (peek() == ' ' || peek() == 9) ++cursor;
}

static unsigned char take(unsigned char c)
{
    space();
    if (peek() != c) return 0;
    ++cursor;
    return 1;
}

static void require(unsigned char c)
{
    if (!take(c)) failed = 1;
}

static unsigned char word(const char* text)
{
    unsigned int start;
    space();
    start = cursor;
    while (*text && upper(peek()) == upper(*text)) {
        ++cursor;
        ++text;
    }
    if (!*text && !letter(peek()) && !(peek() >= '0' && peek() <= '9')) return 1;
    cursor = start;
    return 0;
}

static unsigned int number(unsigned int limit)
{
    unsigned int n = 0;
    unsigned char digit;
    space();
    if (peek() < '0' || peek() > '9') failed = 1;
    while (peek() >= '0' && peek() <= '9') {
        digit = peek() - '0';
        if (n > (limit - digit) / 10) failed = 1;
        else n = n * 10 + digit;
        ++cursor;
    }
    return n;
}

static void emit(unsigned char value)
{
    if (used == BASIC_CODE_LIMIT) failed = 1;
    else code[used++] = value;
}

static void emit_word(unsigned int value)
{
    emit((unsigned char)value);
    emit((unsigned char)(value >> 8));
}

static void expression(void);

static unsigned char variable(void)
{
    unsigned char c;
    space();
    c = peek();
    if (!letter(c)) {
        failed = 1;
        return 0;
    }
    ++cursor;
    return upper(c) - 0x41;
}

static void atom(void)
{
    unsigned char v, indexed;
    if (++depth > 12) {
        failed = 1;
    } else if (take('-')) {
        atom();
        emit(BC_NEG);
    } else if (take('(')) {
        expression();
        require(')');
    } else if (word("key")) {
        require('(');
        require(')');
        emit(BC_KEY);
    } else if (word("rnd")) {
        require('(');
        expression();
        require(')');
        emit(BC_RND);
    } else if (peek() >= '0' && peek() <= '9') {
        emit(BC_PUSH);
        emit_word(number(32768u));
    } else {
        v = variable();
        indexed = take('(');
        if (indexed) {
            expression();
            require(')');
        }
        emit(indexed ? BC_GET : BC_LOAD);
        emit(v);
    }
    --depth;
}

static void product(void)
{
    unsigned char op;
    atom();
    while (!failed) {
        if (take('*')) op = BC_MUL;
        else if (take('/')) op = BC_DIV;
        else if (word("mod")) op = BC_MOD;
        else return;
        atom();
        emit(op);
    }
}

static void sum(void)
{
    unsigned char op;
    product();
    while (!failed) {
        if (take('+')) op = BC_ADD;
        else if (take('-')) op = BC_SUB;
        else return;
        product();
        emit(op);
    }
}

static void expression(void)
{
    unsigned char op;
    sum();
    if (failed) return;
    if (take('=')) op = BC_EQ;
    else if (take('<')) {
        if (take('=')) op = BC_LE;
        else if (take('>')) op = BC_NE;
        else op = BC_LT;
    } else if (take('>')) op = take('=') ? BC_GE : BC_GT;
    else return;
    sum();
    emit(op);
}

static unsigned char line_end(void)
{
    return cursor >= source_size || peek() == 13 || peek() == 10;
}

static void jump(unsigned char op)
{
    if (jump_count == MAX_LABELS) {
        failed = 1;
        return;
    }
    emit(op);
    jumps[jump_count].offset = used;
    jumps[jump_count++].line = number(65535u);
    emit_word(0);
}

static void print_statement(void)
{
    unsigned int size_offset, start;
    space();
    if (line_end() || peek() == '\'') {
        emit(BC_NEWLINE);
        return;
    }
    do {
        space();
        if (line_end() || peek() == '\'') return;
        if (take('"')) {
            emit(BC_TEXT);
            size_offset = used;
            emit_word(0);
            start = used;
            while (!line_end() && peek() != '"' && !failed) emit(source(cursor++));
            if (failed) return;
            require('"');
            code[size_offset] = (unsigned char)(used - start);
            code[size_offset + 1] = (unsigned char)((used - start) >> 8);
        } else {
            expression();
            emit(BC_PRINT);
        }
    } while (!failed && take(';'));
    emit(BC_NEWLINE);
}

static void statement(void)
{
    unsigned char v, indexed;
    if (word("rem") || take('\'')) {
        while (!line_end()) ++cursor;
    } else if (word("print") || take('?')) print_statement();
    else if (word("goto")) jump(BC_JUMP);
    else if (word("gosub")) jump(BC_CALL);
    else if (word("return")) emit(BC_RETURN);
    else if (word("if")) {
        expression();
        if (!word("then")) failed = 1;
        jump(BC_IF);
    } else if (word("cls")) emit(BC_CLEAR);
    else if (word("end") || word("stop")) emit(BC_END);
    else if (word("locate")) {
        expression();
        require(',');
        expression();
        emit(BC_LOCATE);
    } else if (word("wait")) {
        expression();
        emit(BC_WAIT);
    } else {
        word("let");
        v = variable();
        indexed = take('(');
        if (indexed) {
            expression();
            require(')');
        }
        require('=');
        expression();
        emit(indexed ? BC_PUT : BC_STORE);
        emit(v);
    }
}

unsigned int basic_compile(unsigned char (*read_byte)(unsigned int),
                           unsigned int size, unsigned char* output,
                           void (*progress)(void))
{
    unsigned int label, i, j, offset;
    source = read_byte;
    source_size = size;
    code = output;
    memcpy(code, BASIC_HEADER, BASIC_HEADER_SIZE);
    used = BASIC_HEADER_SIZE;
    cursor = label_count = jump_count = basic_error_line = failed = depth = 0;
    basic_error_offset = 0;
    while (cursor < source_size && !failed) {
        basic_error_offset = cursor;
        space();
        if (!line_end()) {
            label = number(65535u);
            basic_error_line = label;
            if (!label || label_count == MAX_LABELS ||
                (label_count && label <= labels[label_count - 1].line)) return 0;
            labels[label_count].line = label;
            labels[label_count++].offset = used;
            if (progress && !(label_count & 15)) progress();
            space();
            if (!line_end()) statement();
            space();
            if (take('\'')) while (!line_end()) ++cursor;
            if (!line_end()) return 0;
        }
        if (cursor < source_size) ++cursor;
    }
    emit(BC_END);
    if (failed) return 0;
    for (i = 0; i < jump_count; ++i) {
        for (j = 0; j < label_count && labels[j].line != jumps[i].line; ++j) {}
        offset = jumps[i].offset;
        if (j == label_count) {
            for (j = 0; j + 1 < label_count && labels[j + 1].offset < offset; ++j) {}
            basic_error_line = labels[j].line;
            cursor = 0;
            while (cursor < source_size) {
                basic_error_offset = cursor;
                space();
                if (!line_end() && number(65535u) == basic_error_line) break;
                while (!line_end()) ++cursor;
                if (cursor < source_size) ++cursor;
            }
            return 0;
        }
        code[offset] = (unsigned char)labels[j].offset;
        code[offset + 1] = (unsigned char)(labels[j].offset >> 8);
    }
    return used;
}
