#include <string.h>
#include <conio.h>
#include "deskosk-internal.h"
#include "deskosk-swap.h"
#include "deskosk-memory.h"
#include "reu.h"
#include "../locale/locale.h"

#define HEADER_SIZE 16
#define SWAP_LAYOUT (3 + DESKOS_LANGUAGE_ID)
#define PROGRESS_X 16
#define PROGRESS_WIDTH 46

static unsigned char progress_pages, progress_width;

/* KSWP identifies snapshots tied to the kernel ABI. */
static const unsigned char signature[] = {0x4B, 0x53, 0x57, 0x50, KRNL_ABI_VERSION};
static const unsigned long build_tag = DESKOS_BUILD_TAG;

static void show_transfer(const char* title, unsigned int size)
{
    progress_pages = (size + 255) >> 8;
    progress_width = 0;
    krnl_tui_box(PROGRESS_X, 10, PROGRESS_WIDTH + 2, 6, title, "");
    textcolor(COLOR_GRAY2);
    chlinexy(PROGRESS_X + 1, 13, PROGRESS_WIDTH);
}

void __fastcall__ krnl_swap_progress(unsigned int remaining)
{
    unsigned char pages = (remaining + 255) >> 8;
    unsigned char width = (progress_pages - pages) * PROGRESS_WIDTH / progress_pages;

    if (width == progress_width) return;
    textcolor(COLOR_LIGHTBLUE);
    revers(1);
    cclearxy(PROGRESS_X + 1 + progress_width, 13, width - progress_width);
    revers(0);
    progress_width = width;
}

unsigned char krnl_swap_save(const char* name, const void* context,
                             unsigned int context_size, unsigned int ram_size)
{
    unsigned char header[HEADER_SIZE], slot, count;
    unsigned int offset = HEADER_SIZE + context_size;

    if (!mounted || !ram_size || ram_size > CMDP_BANK1_SIZE ||
        context_size > REU_BLOCK_SIZE - HEADER_SIZE ||
        krnl_reu_find(name) || !(slot = krnl_reu_find(""))) return 1;
    show_transfer(TXT_SESSION_SAVING, ram_size);
    memcpy(header, signature, sizeof(signature));
    header[5] = context_size;
    header[6] = context_size >> 8;
    header[7] = header[8] = 0;
    header[9] = ram_size;
    header[10] = ram_size >> 8;
    header[11] = SWAP_LAYOUT;
    memcpy(header + 12, &build_tag, sizeof(build_tag));

    if (!krnl_reu_file_transfer(slot, 0, header, HEADER_SIZE, 0x90) ||
        !krnl_reu_file_transfer(slot, HEADER_SIZE, (void*)context, context_size, 0x90))
        goto failed;

    /* The first block holds only metadata. Pad it so either device can
     * transfer the payload directly from the following block. */
    memset(KRNL_REQUEST.data, 0, KRNL_BUFFER_SIZE);
    while (offset < REU_BLOCK_SIZE) {
        count = REU_BLOCK_SIZE - offset > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : REU_BLOCK_SIZE - offset;
        if (!krnl_reu_file_transfer(slot, offset, KRNL_REQUEST.data, count, 0x90)) goto failed;
        offset += count;
    }
    if (krnl_reu_swap_payload(slot, ram_size, 0x90) &&
        krnl_reu_publish(slot, name, REU_BLOCK_SIZE + ram_size, KRNL_SWAP_TYPE)) return 0;
failed:
    krnl_reu_delete(slot);
    return 1;
}

static unsigned int read_swap_size(unsigned char slot, unsigned int context_size)
{
    unsigned char header[HEADER_SIZE];
    unsigned int ram_size;

    if (reu_dir_size <= REU_BLOCK_SIZE ||
        !krnl_reu_file_transfer(slot, 0, header, HEADER_SIZE, 0x91) ||
        memcmp(header, signature, sizeof(signature)) || header[11] != SWAP_LAYOUT ||
        memcmp(header + 12, &build_tag, sizeof(build_tag)) ||
        header[5] != (unsigned char)context_size ||
        header[6] != (unsigned char)(context_size >> 8)) return 0;
    ram_size = header[9] | ((unsigned int)header[10] << 8);
    if (!ram_size || ram_size > CMDP_BANK1_SIZE ||
        reu_dir_size != REU_BLOCK_SIZE + ram_size) return 0;
    return ram_size;
}

unsigned char krnl_swap_available(unsigned char slot, unsigned int context_size)
{
    return read_swap_size(slot + 1, context_size) != 0;
}

unsigned char krnl_swap_restore(const char* name, void* context,
                                unsigned int context_size, unsigned int* ram_size)
{
    unsigned int size;
    unsigned char slot;

    if (!mounted ||
        !(slot = krnl_reu_find(name)) || reu_dir_type != KRNL_SWAP_TYPE) return 1;
    size = read_swap_size(slot, context_size);
    if (!size ||
        !krnl_reu_file_transfer(slot, HEADER_SIZE, context, context_size, 0x91)) return 1;
    show_transfer(TXT_SESSION_LOADING, size);
    if (!krnl_reu_swap_payload(slot, size, 0x91)) return 1;
    *ram_size = size;
    return 0;
}
