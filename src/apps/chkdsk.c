#include <stdio.h>
#include "utility.h"
#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "../kernel/deskosk-abi.h"
#include "../kernel/filename.h"
#include "chkdsk-reu.h"

static char report_line[128];

#define FILES_PER_BATCH 16
#define BUFFER_LFN 2
#define COMMAND_LFN 15

static struct {
    char name[17];
    unsigned int blocks;
    unsigned char type;
} files[FILES_PER_BATCH];

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static unsigned char disk_command(unsigned char drive, const char* command)
{
    KRNL_REQUEST.device = drive;
    strcpy((char*)KRNL_REQUEST.data, command);
    call(KRNL_DISK_COMMAND);
    return KRNL_REQUEST.result;
}

/* Autoboot lives outside the directory, so VALIDATE cannot see its owner. */
static unsigned char block_status(void)
{
    unsigned char status[2];
    return cbm_read(COMMAND_LFN, status, sizeof(status)) == sizeof(status) &&
           status[0] == '0' && status[1] == '0';
}

static unsigned char block_io(unsigned char drive, const char* command,
                              void* data, unsigned int length, unsigned char write)
{
    static const char write_bam[] = "u2:2 0 18 0";
    unsigned char ok = 0;

    strcpy((char*)KRNL_REQUEST.data, "#");
    if (!cbm_open(BUFFER_LFN, drive, BUFFER_LFN, (const char*)KRNL_REQUEST.data)) {
        strcpy((char*)KRNL_REQUEST.data, command);
        if (!cbm_open(COMMAND_LFN, drive, COMMAND_LFN, (const char*)KRNL_REQUEST.data) && block_status()) {
            if (write)
                ok = cbm_write(BUFFER_LFN, data, length) == length &&
                     cbm_write(COMMAND_LFN, write_bam, sizeof(write_bam) - 1) ==
                         sizeof(write_bam) - 1 && block_status();
            else ok = cbm_read(BUFFER_LFN, data, length) == length;
        }
        cbm_close(BUFFER_LFN);
        cbm_close(COMMAND_LFN);
    } else cbm_close(BUFFER_LFN);
    return ok;
}

static unsigned char reserve_boot(unsigned char drive)
{
    static unsigned char bam[256];
    unsigned char status;

    if (!block_io(drive, "u1:2 0 18 0", bam, sizeof(bam), 0)) return 0;
    if (bam[0] != 18 || bam[1] != 1 || bam[2] != 0x41 ||
        (bam[3] != 0 && bam[3] != 0x80)) {
        status = disk_command(drive, "b-a:0 1 0");
        return !status || status == 65;
    }
    /* Some 1541/1571 ROMs allocate an entire track for B-A. Change only
     * the boot sector's allocation bit and its track's free count. */
    if (!(bam[5] & 1)) return 1;
    if (!bam[4] || bam[4] > 21) return 0;
    bam[5] &= 0xfe;
    --bam[4];
    return block_io(drive, "b-p:2 0", bam, sizeof(bam), 1) &&
           !disk_command(drive, "i0");
}

static unsigned char verify_file(unsigned char drive, unsigned char index)
{
    unsigned char handle, bytes;
    unsigned int blocks = 0, remainder = 0;

    KRNL_REQUEST.y = drive;
    KRNL_REQUEST.style = files[index].type;
    strcpy((char*)KRNL_REQUEST.data, files[index].name);
    call(KRNL_DISK_READ_OPEN);
    handle = KRNL_REQUEST.x;
    if (!handle) return 0;
    do {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        call(KRNL_DISK_READ);
        bytes = KRNL_REQUEST.result;
        if (bytes > KRNL_BUFFER_SIZE) break;
        remainder += bytes;
        if (remainder >= 254) {
            remainder -= 254;
            ++blocks;
        }
    } while (bytes);
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    call(KRNL_DISK_CLOSE);
    if (remainder || !blocks) ++blocks;
    return !bytes && !KRNL_REQUEST.result && blocks == files[index].blocks;
}

static int check_iec(unsigned char drive)
{
    static const unsigned char boot_signature[] = {0x43, 0x42, 0x4d};
    unsigned char boot_header[sizeof(boot_signature)];
    unsigned int offset = 0, skipped, checked = 0, omitted = 0, errors = 0;
    unsigned char count, index, status, type;

    if (!block_io(drive, "u1:2 0 1 0", boot_header, sizeof(boot_header), 0)) {
        utility_write("Could not read track 1, sector 0.\r\n");
        return 1;
    }
    status = disk_command(drive, "v0");
    if (status) {
        sprintf(report_line, "DOS validation failed (status %u).\r\n",
                (unsigned int)status);
        utility_write(report_line);
        return 1;
    }
    if (!memcmp(boot_header, boot_signature, sizeof(boot_header)) && !reserve_boot(drive)) {
        utility_write("Could not reserve autoboot.\r\n");
        return 1;
    }

    /* Close the directory before opening file streams. Closing a DOS status
     * channel can close every open file on that IEC drive. */
    do {
        KRNL_REQUEST.y = drive;
        call(KRNL_DIR_OPEN);
        status = KRNL_REQUEST.result;
        if (status) goto directory_error;
        for (skipped = 0; skipped < offset; ++skipped) {
            call(KRNL_DIR_NEXT);
            status = KRNL_REQUEST.result;
            if (status) break;
        }
        count = 0;
        while (!status && count < FILES_PER_BATCH) {
            call(KRNL_DIR_NEXT);
            status = KRNL_REQUEST.result;
            if (!status) {
                strcpy(files[count].name, (const char*)KRNL_REQUEST.data);
                files[count].type = KRNL_REQUEST.style;
                files[count].blocks = KRNL_REQUEST.data[17] |
                                       ((unsigned int)KRNL_REQUEST.data[18] << 8);
                ++count;
            }
        }
        call(KRNL_DIR_CLOSE);
        if (skipped != offset || (status && status != KRNL_DIR_END))
            goto directory_error;
        for (index = 0; index < count; ++index) {
            type = files[index].type;
            if ((type != CBM_T_PRG && type != CBM_T_SEQ && type != CBM_T_USR) ||
                !krnl_valid_filename(files[index].name)) {
                ++omitted;
            } else if (verify_file(drive, index)) {
                ++checked;
            } else {
                ++errors;
                sprintf(report_line, "Read or block-count error: %s\r\n",
                        files[index].name);
                utility_write(report_line);
            }
        }
        offset += count;
    } while (!status);
    sprintf(report_line, "DOS validated. Files read: %u. Errors: %u. DOS only: %u.\r\n",
            checked, errors, omitted);
    utility_write(report_line);
    return errors != 0;

directory_error:
    utility_write("Could not finish reading the directory.\r\n");
    return 1;
}

static int check_memory(void)
{
    struct chkdsk_report report;
    unsigned char ok;

    KRNL_REQUEST.x = KRNL_REQUEST.count = 0;
    call(KRNL_REU_STATUS);
    if (!KRNL_REQUEST.result || !KRNL_REQUEST.x || !KRNL_REQUEST.count) {
        utility_write("M: is not mounted.\r\n");
        return 1;
    }
    memset(&report, 0, sizeof(report));
    ok = chkdsk_reu(KRNL_REQUEST.result, KRNL_REQUEST.count, &report);
    call(KRNL_REU_RESCAN);
    if (!ok) {
        utility_write("Expanded memory transfer failed. Check incomplete.\r\n");
        return 1;
    }
    sprintf(report_line, "Files: %u. Entries fixed: %u. Shortened: %u. Blocks freed: %u.\r\n",
            report.files, report.repaired, report.shortened, report.reclaimed);
    utility_write(report_line);
    return 0;
}

int main(void)
{
    const char* path;
    unsigned char drive, letter;

    call(KRNL_ARGS);
    drive = KRNL_REQUEST.y;
    path = (const char*)KRNL_REQUEST.data;
    path += strspn(path, " \t");
    letter = *path;
    if (!letter) goto usage;
    ++path;
    if (letter >= 'a' && letter <= 'z') letter -= 'a' - 'A';
    if (*path == ':') {
        if (letter >= 'A' && letter <= 'D') drive = 8 + letter - 'A';
        else if (letter == 'M') drive = 0;
        else if (letter != '.') goto usage;
        ++path;
    } else if (letter != '.') goto usage;
    if (path[strspn(path, " \t")]) goto usage;

    sprintf(report_line, "Checking %c:...\r\n",
            drive ? 'A' + drive - 8 : 'M');
    utility_write(report_line);
    utility_flush();
    return drive ? check_iec(drive) : check_memory();

usage:
    utility_write("CHKDSK A:|B:|C:|D:|M:|.\r\n");
    return 1;
}
