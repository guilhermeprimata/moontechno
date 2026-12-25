#ifndef MTN_STORAGE_H
#define MTN_STORAGE_H

#include "mtn/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mtn_storage_io_t;

typedef enum {
    MTN_STORE_OK = 0,
    MTN_STORE_ERR_IO,
    MTN_STORE_ERR_CRC,
    MTN_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MTN_STORE_ERR_SIZE
} mtn_storage_result_t;

uint32_t mtn_crc32(const void *data, size_t len);

bool                 mtn_storage_load(const mtn_storage_io_t *io, mtn_project_t *out_proj, uint32_t *out_seq_gen);
mtn_storage_result_t mtn_storage_save_ex(const mtn_storage_io_t *io, const mtn_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mtn_sysex_encode(const mtn_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mtn_sysex_decode(const uint8_t *src, size_t src_len, mtn_project_t *out_proj);

#endif /* MTN_STORAGE_H */
