#ifndef DESKOSK_SWAP_H
#define DESKOSK_SWAP_H

/* Call with the Bank 1 gate installed and with all file channels closed.
 * The caller owns the capture and restoration of the CPU context.
 * Returns zero on success. Save requires a new .swp name. */
unsigned char krnl_swap_save(const char* name, const void* context,
                             unsigned int context_size, unsigned int ram_size);
unsigned char krnl_swap_restore(const char* name, void* context,
                                unsigned int context_size, unsigned int* ram_size);

unsigned char krnl_swap_available(unsigned char slot, unsigned int context_size);
void __fastcall__ krnl_swap_progress(unsigned int remaining);

#endif
