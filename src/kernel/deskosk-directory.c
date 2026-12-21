#include <cbm.h>
#include <string.h>
#include "deskosk-internal.h"
#include "reu.h"

#define DIR_LFN 2
#define DIR_REU 1
#define DIR_IEC 2

static unsigned char directory, slot;

void krnl_directory_close(void)
{
    if (directory == DIR_IEC) cbm_closedir(DIR_LFN);
    directory = 0;
}

static unsigned char read_header(unsigned char device)
{
    unsigned char byte, count;
    unsigned char* data = KRNL_REQUEST.data;

    if (cbm_open(DIR_LFN, device, CBM_READ, "$") || cbm_k_chkin(DIR_LFN)) {
        cbm_k_close(DIR_LFN);
        return 5;
    }
    for (count = 0; count < 4; ++count) cbm_k_basin();
    do {
        byte = cbm_k_basin();
    } while (byte != '"' && !cbm_k_readst());
    count = 0;
    if (byte == '"') {
        data[count++] = 0x12;
        do {
            data[count++] = byte;
            byte = cbm_k_basin();
        } while (byte && !cbm_k_readst() && count < KRNL_BUFFER_SIZE - 1);
        data[count++] = 0x92;
    }
    cbm_k_clrch();
    cbm_k_close(DIR_LFN);
    KRNL_REQUEST.count = count;
    return count ? 0 : 3;
}

static unsigned char open_directory(unsigned char device)
{
    unsigned char result;

    if (directory || krnl_disk_busy()) return KRNL_DISK_ERROR;
    if (!device) {
        if (!mounted) return KRNL_DISK_ERROR;
        directory = DIR_REU;
        slot = 0;
        KRNL_REQUEST.count = reu_slots;
        return 0;
    }
    if (device < 8 || device > 11) return KRNL_DISK_ERROR;
    result = read_header(device);
    if (result) return result;
    result = cbm_opendir(DIR_LFN, device);
    if (!result) directory = DIR_IEC;
    else cbm_k_close(DIR_LFN);
    return result;
}

static void directory_entry(const char* name, unsigned int size, unsigned char type)
{
    strncpy((char*)KRNL_REQUEST.data, name, 16);
    KRNL_REQUEST.data[16] = 0;
    KRNL_REQUEST.data[17] = size;
    KRNL_REQUEST.data[18] = size >> 8;
    KRNL_REQUEST.style = type;
}

static unsigned char next_entry(void)
{
    struct cbm_dirent entry;
    unsigned char result;

    if (directory == DIR_REU) {
        while (slot < reu_slots) {
            krnl_reu_dir_read(slot++);
            if (*reu_dir_name) {
                directory_entry(reu_dir_name, reu_dir_size, reu_dir_type);
                return 0;
            }
        }
        directory_entry("", krnl_reu_used_blocks(), 0);
        KRNL_REQUEST.data[19] = (unsigned char)krnl_reu_data_blocks();
        KRNL_REQUEST.data[20] = krnl_reu_data_blocks() >> 8;
        return KRNL_DIR_END;
    }
    if (directory != DIR_IEC) return KRNL_DISK_ERROR;
    do {
        result = cbm_readdir(DIR_LFN, &entry);
    } while (!result && entry.type == CBM_T_HEADER);
    if (!result) directory_entry(entry.name, entry.size, entry.type);
    else if (result == KRNL_DIR_END) directory_entry("", entry.size, 0);
    return result;
}

void krnl_directory_dispatch(void)
{
    switch (KRNL_REQUEST.operation) {
        case KRNL_DIR_OPEN:
            KRNL_REQUEST.result = open_directory(KRNL_REQUEST.y);
            break;
        case KRNL_DIR_NEXT:
            KRNL_REQUEST.result = next_entry();
            break;
        case KRNL_DIR_CLOSE:
            krnl_directory_close();
            break;
    }
}
