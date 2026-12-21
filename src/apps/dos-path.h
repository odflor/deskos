#ifndef DESKOS_DOS_PATH_H
#define DESKOS_DOS_PATH_H

#include <string.h>
#include "../kernel/filename.h"

typedef struct {
    unsigned char device;
    const char* name;
} Path;

static unsigned char dos_pattern(const char* name)
{
    char literal[17];
    unsigned char i, length = strlen(name);

    if (!length || length > 16) return 0;
    for (i = 0; i < length; ++i) {
        literal[i] = name[i] == '*' || name[i] == '?' ? 'a' : name[i];
    }
    literal[i] = 0;
    return krnl_valid_filename(literal);
}

static unsigned char dos_path(const char* text, unsigned char device,
                              unsigned char empty, Path* path)
{
    unsigned char letter = *text;
    if (letter && text[1] == ':') {
        if (letter >= 'a' && letter <= 'z') letter -= 'a' - 'A';
        if (letter == 'M') device = 0;
        else if (letter >= 'A' && letter <= 'D') device = 8 + letter - 'A';
        else if (letter != '.') return 0;
        text += 2;
    }
    if (text[0] == '.' && !text[1]) ++text;
    path->device = device;
    path->name = text;
    return *text ? dos_pattern(text) : empty;
}

static unsigned char dos_wild(const char* name)
{
    return strpbrk(name, "*?") != 0;
}

static unsigned char dos_match_part(const char* pattern, const char* name)
{
    const char* star = 0;
    const char* retry = 0;
    while (*name && *name != '.') {
        if (*pattern == '?' || *pattern == *name) {
            ++name;
            ++pattern;
        } else if (*pattern == '*') {
            star = ++pattern;
            retry = name;
        } else if (star) {
            pattern = star;
            name = ++retry;
        } else {
            return 0;
        }
    }
    while (*pattern == '*') ++pattern;
    return !*pattern || *pattern == '.';
}

static unsigned char dos_match(const char* pattern, const char* name)
{
    const char* pext;
    const char* next;

    if (!dos_wild(pattern)) return !strcmp(pattern, name);
    if (!dos_match_part(pattern, name)) return 0;
    pext = strchr(pattern, '.');
    next = strchr(name, '.');
    if (!pext) return !strcmp(pattern, "*") || !next;
    return dos_match_part(pext + 1, next ? next + 1 : "");
}

static char* dos_fill_part(const char* mask, const char* name, char* out, char* limit)
{
    while (*mask && *mask != '.' && out < limit) {
        if (*mask == '*') {
            while (*name && *name != '.' && out < limit) *out++ = *name++;
        } else if (*mask == '?') {
            if (*name && *name != '.') *out++ = *name++;
        } else {
            *out++ = *mask;
            if (*name && *name != '.') ++name;
        }
        ++mask;
    }
    return out;
}

static unsigned char dos_destination(const char* mask, const char* name, char* dest)
{
    const char* pext;
    const char* next;
    char* end;

    if (!*mask || !strcmp(mask, "*") || !strcmp(mask, "*.*")) {
        strcpy(dest, name);
        return 1;
    }
    if (!dos_wild(mask)) {
        strcpy(dest, mask);
        return 1;
    }
    end = dos_fill_part(mask, name, dest, dest + 17);
    pext = strchr(mask, '.');
    next = strchr(name, '.');
    if (pext && end < dest + 16) {
        char* dot = end++;
        *dot = '.';
        end = dos_fill_part(pext + 1, next ? next + 1 : "", end, dest + 17);
        if (end == dot + 1) end = dot;
    } else if (pext) {
        return 0;
    }
    if (end == dest + 17) return 0;
    *end = 0;
    return krnl_valid_filename(dest);
}

#endif
