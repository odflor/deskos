#include <cbm.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "../kernel/filename.h"
#include "../kernel/reu.h"
#include "chkdsk-reu.h"

#define DMA_READ 0x91
#define DMA_WRITE 0x90
#define FAT_PAGE_LINKS 64

static unsigned char name_hashes[REU_MAX_SLOTS];
static unsigned char owned[REU_MAX_BLOCKS / 8];
static unsigned int fat_page[FAT_PAGE_LINKS];
static unsigned int total_blocks, first_data, fat_base, page_start;

static unsigned char dma(unsigned int address, unsigned char bank, void* buffer,
                         unsigned int length, unsigned char command)
{
    KRNL_REQUEST.x = address;
    KRNL_REQUEST.y = address >> 8;
    KRNL_REQUEST.device = bank;
    KRNL_REQUEST.style = command;
    KRNL_REQUEST.count = length;
    if (command == DMA_WRITE) memcpy(KRNL_REQUEST.data, buffer, length);
    KRNL_REQUEST.operation = KRNL_EXPANDED_RAW;
    ((void (*)(void))0x0E00)();
    if (!KRNL_REQUEST.result) return 0;
    if (command == DMA_READ) memcpy(buffer, KRNL_REQUEST.data, length);
    return 1;
}

static unsigned char directory_io(unsigned int index, ReuRecord* entry,
                                  unsigned char command)
{
    return dma((index + 1) * REU_DIRECTORY_STRIDE, 0, entry,
               sizeof(ReuRecord), command);
}

static unsigned char fat_io(unsigned int block, void* buffer, unsigned int length,
                            unsigned char command)
{
    unsigned int address = fat_base + (block << 1);
    return dma(address, address < fat_base, buffer, length, command);
}

static unsigned char read_fat_page(unsigned int block)
{
    unsigned int start = block & ~(FAT_PAGE_LINKS - 1u);
    if (start == page_start) return 1;
    if (!fat_io(start, fat_page, sizeof(fat_page), DMA_READ)) return 0;
    page_start = start;
    return 1;
}

static unsigned char block_mask(unsigned int block)
{
    return 1u << (block & 7);
}

static unsigned char name_hash(const char* name)
{
    unsigned char i, hash = 0;
    for (i = 0; i < 16 && name[i]; ++i) hash = (hash << 1) + name[i];
    return hash;
}

static unsigned char name_exists(const char* name, unsigned int limit)
{
    unsigned int i;
    unsigned char hash = name_hash(name);
    ReuRecord entry;
    for (i = 0; i < limit; ++i) {
        if (hash != name_hashes[i]) continue;
        if (!directory_io(i, &entry, DMA_READ)) return 2;
        if (!strncmp(name, entry.name, sizeof(entry.name))) return 1;
    }
    return 0;
}

static unsigned char recover_name(ReuRecord* entry, unsigned int slots)
{
    char name[17] = "lost-";
    unsigned int serial = 0;
    unsigned char result;
    do {
        utoa(++serial, name + 5, 10);
        strcat(name, ".chk");
        result = name_exists(name, slots);
    } while (result == 1);
    if (result) return 0;
    strncpy(entry->name, name, sizeof(entry->name));
    return 1;
}

/* Each block has one owner. A later file that hits a claimed block keeps
 * its own readable prefix. Freeing unclaimed blocks waits for a full scan. */
static unsigned char scan(unsigned int index, unsigned int slots,
                           struct chkdsk_report* report)
{
    ReuRecord entry;
    unsigned int block, tail = 0, seen = 0, expected, end = REU_END_OF_CHAIN;
    unsigned char changed = 0, duplicate;
    char name[17];

    if (!directory_io(index, &entry, DMA_READ)) return 0;
    if (!entry.name[0]) {
        if (entry.first || entry.size || entry.type) {
            memset(&entry, 0, sizeof(entry));
            if (!directory_io(index, &entry, DMA_WRITE)) return 0;
            ++report->repaired;
        }
        return 1;
    }

    ++report->files;
    memcpy(name, entry.name, 16);
    name[16] = 0;
    duplicate = name_exists(name, index);
    if (duplicate == 2) return 0;
    if (!krnl_valid_filename(name) || duplicate) {
        if (!recover_name(&entry, slots)) return 0;
        name_hashes[index] = name_hash(entry.name);
        changed = 1;
    }
    if (entry.type != CBM_T_PRG && entry.type != CBM_T_SEQ &&
        entry.type != CBM_T_USR && entry.type != KRNL_SWAP_TYPE) {
        entry.type = CBM_T_USR;
        changed = 1;
    }

    expected = (entry.size >> 9) + ((entry.size & (REU_BLOCK_SIZE - 1)) != 0);
    block = entry.first;
    while (seen < expected && block >= first_data && block < total_blocks &&
           !(owned[block >> 3] & block_mask(block))) {
        if (!read_fat_page(block)) return 0;
        owned[block >> 3] |= block_mask(block);
        tail = block;
        ++seen;
        block = fat_page[block & (FAT_PAGE_LINKS - 1)];
    }
    if (seen < expected) {
        entry.size = seen << 9;
        changed = 1;
        ++report->shortened;
    }
    if (!seen && entry.first) {
        entry.first = 0;
        changed = 1;
    }
    if (tail && block != REU_END_OF_CHAIN) {
        if (!fat_io(tail, &end, sizeof(end), DMA_WRITE)) return 0;
        if (!changed) ++report->repaired;
    }
    if (changed) {
        if (!directory_io(index, &entry, DMA_WRITE)) return 0;
        ++report->repaired;
    }
    return 1;
}

static unsigned char reclaim(struct chkdsk_report* report)
{
    unsigned int block, index, count;
    unsigned char dirty;
    page_start = REU_END_OF_CHAIN;
    for (block = first_data; block < total_blocks; ++block) {
        if (!read_fat_page(block)) return 0;
        dirty = 0;
        do {
            index = block & (FAT_PAGE_LINKS - 1);
            if (fat_page[index] && !(owned[block >> 3] & block_mask(block))) {
                fat_page[index] = 0;
                ++report->reclaimed;
                dirty = 1;
            }
            ++block;
        } while (block < total_blocks && (block & (FAT_PAGE_LINKS - 1)));
        count = block - page_start;
        if (dirty && !fat_io(page_start, fat_page, count * sizeof(*fat_page), DMA_WRITE))
            return 0;
        --block;
    }
    return 1;
}

unsigned char chkdsk_reu(unsigned char banks, unsigned char slots,
                         struct chkdsk_report* report)
{
    unsigned int index;
    ReuRecord entry;

    total_blocks = banks == KRNL_REU_16MIB ? REU_MAX_BLOCKS : (unsigned int)banks << 7;
    fat_base = ((unsigned int)slots + 1) * REU_DIRECTORY_STRIDE;
    first_data = (fat_base >> 9) + (total_blocks >> 8);
    page_start = REU_END_OF_CHAIN;
    memset(owned, 0, sizeof(owned));
    for (index = 0; index < slots; ++index) {
        if (!directory_io(index, &entry, DMA_READ)) return 0;
        name_hashes[index] = name_hash(entry.name);
    }
    for (index = 0; index < slots; ++index)
        if (!scan(index, slots, report)) return 0;

    return reclaim(report);
}
