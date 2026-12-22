#include <string.h>
#include "deskosk-internal.h"
#include "deskosk-memory.h"
#include "deskosk-swap.h"
#include "reu.h"


/* A directory record occupies the first 21 bytes of its 32-byte slot. */
static ReuRecord record;
static unsigned int total_blocks, first_data, next_free, fat_base;
static unsigned int cursor_block;
static unsigned char cursor_slot, cursor_index;
static const unsigned char signature[] = {0x43, 0x4d, 0x4f, 0x53, 3};
char reu_dir_name[17];
unsigned char reu_dir_type;
unsigned int reu_dir_size;

unsigned char krnl_expanded_transfer(unsigned int address, unsigned char bank,
                                     void* buffer, unsigned int size, unsigned char command)
{
    unsigned char* const params = (unsigned char*)EXPANDED_DRIVER_ADDRESS;

    if (!reu_detected || !size) return 0;
    *(void**)params = buffer;
    params[2] = address;
    params[3] = address >> 8;
    params[4] = bank;
    *(unsigned int*)(params + 5) = size;
    return ((unsigned char (__fastcall__ *)(unsigned char))EXPANDED_DRIVER_ENTRY)(command);
}

static unsigned char block_dma(unsigned int block, unsigned int offset,
                               void* data, unsigned int size, unsigned char command)
{
    return krnl_expanded_transfer((block << 9) + offset, block >> 7, data, size, command);
}

static unsigned char directory_dma(unsigned char slot, unsigned char command)
{
    if (command == 0x90) sessions_dirty = 1;
    return krnl_expanded_transfer((unsigned int)slot * REU_DIRECTORY_STRIDE, 0,
               &record, sizeof(record), command);
}

static unsigned char valid_block(unsigned int block)
{
    return block >= first_data && block < total_blocks;
}

static unsigned int link(unsigned int block)
{
    unsigned int value, address = fat_base + (block << 1);
    if (!krnl_expanded_transfer(address, address < fat_base, &value, sizeof(value), 0x91))
        return REU_END_OF_CHAIN;
    return value;
}

static unsigned char set_link(unsigned int block, unsigned int value)
{
    unsigned int address = fat_base + (block << 1);
    return krnl_expanded_transfer(address, address < fat_base, &value, sizeof(value), 0x90);
}

static unsigned int allocate(void)
{
    unsigned int block, start;
    block = start = next_free;
    do {
        if (!link(block)) {
            if (!set_link(block, REU_END_OF_CHAIN)) return 0;
            next_free = block + 1 == total_blocks ? first_data : block + 1;
            return block;
        }
        if (++block == total_blocks) block = first_data;
    } while (block != start);
    return 0;
}

void __fastcall__ krnl_reu_dir_read(unsigned char slot)
{
    if (!directory_dma(slot + 1, 0x91)) memset(&record, 0, sizeof(record));
    memcpy(reu_dir_name, record.name, 16);
    reu_dir_name[16] = 0;
    reu_dir_size = record.size;
    reu_dir_type = record.type;
}

unsigned char krnl_reu_find(const char* name)
{
    unsigned char slot;
    for (slot = 0; slot < reu_slots; ++slot) {
        krnl_reu_dir_read(slot);
        if (!strcmp(name, reu_dir_name)) return slot + 1;
    }
    return 0;
}

unsigned char krnl_reu_delete(unsigned char slot)
{
    unsigned int block, next;
    cursor_slot = 0;
    if (!directory_dma(slot, 0x91)) return 0;
    block = record.first;
    memset(&record, 0, sizeof(record));
    if (!directory_dma(slot, 0x90)) return 0;
    while (valid_block(block)) {
        next = link(block);
        if (!set_link(block, 0)) return 0;
        next_free = block;
        block = next;
    }
    return 1;
}

unsigned char krnl_reu_rename(unsigned char slot, const char* name)
{
    if (!directory_dma(slot, 0x91)) return 0;
    strncpy(record.name, name, sizeof(record.name));
    return directory_dma(slot, 0x90);
}

unsigned char krnl_reu_publish(unsigned char slot, const char* name,
                               unsigned int size, unsigned char type)
{
    if (!directory_dma(slot, 0x91)) return 0;
    strncpy(record.name, name, sizeof(record.name));
    record.size = size;
    record.type = type;
    return directory_dma(slot, 0x90);
}

static unsigned int find_block(unsigned char slot, unsigned char index, unsigned char write)
{
    unsigned int block, next;
    unsigned char at = 0;

    if (cursor_slot == slot && cursor_index <= index) {
        block = cursor_block;
        at = cursor_index;
    } else {
        if (!directory_dma(slot, 0x91)) return 0;
        block = record.first;
        if (!block && write && !index) {
            block = allocate();
            if (!block) return 0;
            record.first = block;
            if (!directory_dma(slot, 0x90)) {
                set_link(block, 0);
                return 0;
            }
        }
    }
    if (!valid_block(block)) return 0;
    while (at < index) {
        next = link(block);
        if (next == REU_END_OF_CHAIN && write && at + 1 == index) {
            next = allocate();
            if (next && !set_link(block, next)) {
                set_link(next, 0);
                return 0;
            }
        }
        if (!valid_block(next)) return 0;
        ++at;
        block = next;
    }
    cursor_slot = slot;
    cursor_index = index;
    cursor_block = block;
    return block;
}

unsigned char krnl_reu_file_transfer(unsigned char slot, unsigned int offset,
                                     void* buffer, unsigned int size, unsigned char command)
{
    unsigned char* data = buffer;
    unsigned int block, within, chunk;
    while (size) {
        block = find_block(slot, offset >> 9, command == 0x90);
        within = offset & (REU_BLOCK_SIZE - 1);
        chunk = REU_BLOCK_SIZE - within;
        if (chunk > size) chunk = size;
        if (!block || !block_dma(block, within, data, chunk, command)) return 0;
        offset += chunk;
        data += chunk;
        size -= chunk;
    }
    return 1;
}

/* Swap payloads follow metadata and the window image. Coalesce consecutive physical
 * blocks while retaining the ordinary on-disk FAT chain. */
unsigned char krnl_reu_swap_payload(unsigned char slot, unsigned int size, unsigned char command)
{
    unsigned int address = CMDP_BANK1_START, block, last, next, bytes;
    unsigned char index = SWAP_BLOCKS;

    while (size) {
        last = block = find_block(slot, index, command == 0x90);
        if (!block) return 0;
        bytes = size < REU_BLOCK_SIZE ? size : REU_BLOCK_SIZE;
        while (bytes < size && (expanded_hardware != KRNL_EXPANDED_GEO || bytes < 4096u)) {
            next = find_block(slot, index + 1, command == 0x90);
            if (!next) return 0;
            if (next != last + 1) break;
            ++index;
            last = next;
            bytes += size - bytes < REU_BLOCK_SIZE ? size - bytes : REU_BLOCK_SIZE;
        }
        if (bytes == size && link(last) != REU_END_OF_CHAIN) return 0;
        if (!block_dma(block, 0, (void*)address, bytes, command | EXPANDED_BANK1)) return 0;
        address += bytes;
        size -= bytes;
        ++index;
        if (expanded_hardware == KRNL_EXPANDED_GEO) krnl_swap_progress(size);
    }
    return 1;
}

unsigned int krnl_reu_data_blocks(void)
{
    return total_blocks - first_data;
}

void krnl_reu_invalidate_cache(void)
{
    sessions_dirty = 1;
    cursor_slot = 0;
    next_free = first_data;
}

unsigned int krnl_reu_used_blocks(void)
{
    unsigned char slot;
    unsigned int used = 0;
    for (slot = 0; slot < reu_slots; ++slot) {
        krnl_reu_dir_read(slot);
        if (*reu_dir_name)
            used += (reu_dir_size >> 9) + ((reu_dir_size & 511) != 0);
    }
    return used;
}

unsigned char krnl_reu_mount(void)
{
    unsigned char header[6];
    sessions_dirty = 1;
    total_blocks = reu_detected == KRNL_REU_16MIB ? REU_MAX_BLOCKS :
                   (unsigned int)reu_detected << 7;
    fat_base = ((unsigned int)reu_slots + 1) * REU_DIRECTORY_STRIDE;
    first_data = (fat_base >> 9) + (total_blocks >> 8);
    next_free = first_data;
    cursor_slot = 0;
    if (!krnl_expanded_transfer(0, 0, header, sizeof(header), 0x91))
        return VOLUME_READ_ERROR;
    if (memcmp(header, signature, sizeof(signature)) || header[5] != reu_detected)
        return VOLUME_INCOMPATIBLE;
    /* CHKDSK checks ownership before reclaiming unpublished chains. */
    return VOLUME_READY;
}

unsigned char krnl_reu_format(void)
{
    unsigned char header[6], zeros[128];
    unsigned int block, offset;
    /* Mount computes geometry even when it finds an unformatted device. */
    memset(zeros, 0, sizeof(zeros));
    for (block = 0; block < first_data; ++block)
        for (offset = 0; offset < REU_BLOCK_SIZE; offset += sizeof(zeros))
            if (!block_dma(block, offset, zeros, sizeof(zeros), 0x90)) return 0;
    memcpy(header, signature, sizeof(signature));
    header[5] = reu_detected;
    return krnl_expanded_transfer(0, 0, header, sizeof(header), 0x90);
}
