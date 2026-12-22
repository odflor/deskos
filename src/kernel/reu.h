#ifndef DESKOS_REU_H
#define DESKOS_REU_H

#define REU_BLOCK_SIZE 512
#define SWAP_BLOCKS 8
#define SWAP_SCREEN 416
#define REU_DIRECTORY_STRIDE 32u
#define REU_END_OF_CHAIN 0xffffu
#define REU_MAX_BLOCKS 32768u
#define REU_MAX_SLOTS 255
#define EXPANDED_DRIVER_ADDRESS 0x1300u
#define EXPANDED_DRIVER_ENTRY 0x1307u
#define EXPANDED_BANK1 0x08

enum volume_status { VOLUME_INCOMPATIBLE, VOLUME_READY, VOLUME_READ_ERROR };
unsigned char krnl_reu_mount(void);
unsigned char krnl_reu_format(void);

unsigned char krnl_expanded_transfer(unsigned int address, unsigned char bank,
                                     void* buffer, unsigned int size, unsigned char command);

typedef struct {
    char name[16];
    unsigned int size;
    unsigned char type;
    unsigned int first;
} ReuRecord;

extern char reu_dir_name[17];
extern unsigned char reu_dir_type;
extern unsigned int reu_dir_size;
void __fastcall__ krnl_reu_dir_read(unsigned char slot);
unsigned char krnl_reu_find(const char* name);
unsigned char krnl_reu_file_transfer(unsigned char slot, unsigned int offset,
                                      void* buffer, unsigned int size, unsigned char command);
unsigned char krnl_reu_swap_payload(unsigned char slot, unsigned int size, unsigned char command);
unsigned char krnl_reu_delete(unsigned char slot);
unsigned char krnl_reu_rename(unsigned char slot, const char* name);
unsigned int krnl_reu_used_blocks(void);
unsigned int krnl_reu_data_blocks(void);
void krnl_reu_invalidate_cache(void);
unsigned char krnl_reu_publish(unsigned char slot, const char* name,
                               unsigned int size, unsigned char type);

#endif
