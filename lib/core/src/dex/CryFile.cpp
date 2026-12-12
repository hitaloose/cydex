#include "CryFile.h"

#include <cstring>

#include "utils/ByteUtils.h"

bool cry_header_decode(const uint8_t *d, CryFileHeader *out) {
  if (memcmp(d, "CYCR", 4) != 0) return false;
  out->version = read_u16_le(d + 4);
  out->count = read_u16_le(d + 6);
  out->rate = read_u16_le(d + 8);
  out->max_len = read_u16_le(d + 10);
  return out->version == CRY_FILE_VERSION && out->count > 0 && out->rate >= 4000 &&
         out->rate <= 22050 && out->max_len > 0;
}

bool cry_entry_decode(const uint8_t *d, const CryFileHeader &hdr, uint32_t file_size, CryEntry *out) {
  out->offset = read_u32_le(d);
  out->len = read_u32_le(d + 4);
  if (out->len == 0) return true;
  uint32_t data_start = (uint32_t)cry_entry_offset(hdr.count + 1);
  return out->len <= hdr.max_len && out->offset >= data_start && out->offset <= file_size &&
         out->len <= file_size - out->offset;
}
