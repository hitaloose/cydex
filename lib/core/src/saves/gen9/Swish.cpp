#include "Swish.h"

#include <cstring>

#include "utils/ByteUtils.h"

namespace {

// SwishCrypto.StaticXorpad (os 127 B do ciclo; o PKHeX guarda 128 pra vetorizar).
constexpr size_t kPadPeriod = 127;
const uint8_t kPad[kPadPeriod] = {
    0xA0, 0x92, 0xD1, 0x06, 0x07, 0xDB, 0x32, 0xA1, 0xAE, 0x01, 0xF5, 0xC5,
    0x1E, 0x84, 0x4F, 0xE3, 0x53, 0xCA, 0x37, 0xF4, 0xA7, 0xB0, 0x4D, 0xA0,
    0x18, 0xB7, 0xC2, 0x97, 0xDA, 0x5F, 0x53, 0x2B, 0x75, 0xFA, 0x48, 0x16,
    0xF8, 0xD4, 0x8A, 0x6F, 0x61, 0x05, 0xF4, 0xE2, 0xFD, 0x04, 0xB5, 0xA3,
    0x0F, 0xFC, 0x44, 0x92, 0xCB, 0x32, 0xE6, 0x1B, 0xB9, 0xB1, 0x2E, 0x01,
    0xB0, 0x56, 0x53, 0x36, 0xD2, 0xD1, 0x50, 0x3D, 0xDE, 0x5B, 0x2E, 0x0E,
    0x52, 0xFD, 0xDF, 0x2F, 0x7B, 0xCA, 0x63, 0x50, 0xA4, 0x67, 0x5D, 0x23,
    0x17, 0xC0, 0x52, 0xE1, 0xA6, 0x30, 0x7C, 0x2B, 0xB6, 0x70, 0x36, 0x5B,
    0x2A, 0x27, 0x69, 0x33, 0xF5, 0x63, 0x7B, 0x36, 0x3F, 0x26, 0x9B, 0xA3,
    0xED, 0x7A, 0x53, 0x00, 0xA4, 0x48, 0xB3, 0x50, 0x9E, 0x14, 0xA0, 0x52,
    0xDE, 0x7E, 0x10, 0x2B, 0x1B, 0x77, 0x6E,
};

enum : uint8_t { kBool1 = 1, kBool3 = 3, kObject = 4, kArray = 5 };

// Tamanho de um valor simples (Byte = 8 .. Double = 17; booleano em array = 1).
uint8_t type_size(uint8_t t) {
  switch (t) {
    case kBool3: case 8: case 12: return 1;
    case 9: case 13: return 2;
    case 10: case 14: case 16: return 4;
    case 11: case 15: case 17: return 8;
    default: return 0;
  }
}

uint32_t xs(uint32_t s) {
  s ^= s << 2;
  s ^= s >> 15;
  s ^= s << 13;
  return s;
}

bool raw_read(const SaveReader &r, size_t at, uint8_t *out, size_t len) {
  return at + len <= r.size && r.read(at, out, len, r.user);
}

// Janela de leitura no rascunho, já sem o pad.
struct Window {
  const SaveReader &r;
  size_t base = 0, len = 0;
  explicit Window(const SaveReader &rr) : r(rr) {}
  const uint8_t *get(size_t at, size_t n) {
    if (at < base || at + n > base + len) {
      size_t end = r.size - SWISH_HASH_SIZE;
      if (at + n > end) return nullptr;
      size_t want = end - at < SAVE_SCRATCH_SIZE ? end - at : SAVE_SCRATCH_SIZE;
      if (!raw_read(r, at, r.scratch, want)) return nullptr;
      for (size_t i = 0; i < want; i++) r.scratch[i] ^= kPad[(at + i) % kPadPeriod];
      base = at;
      len = want;
    }
    return r.scratch + (at - base);
  }
};

}  // namespace

uint8_t swish_pad(size_t file_offset) { return kPad[file_offset % kPadPeriod]; }

uint32_t swish_xorshift_init(uint32_t key) {
  uint32_t s = key;
  for (uint32_t v = key; v; v &= v - 1) s = xs(s);  // uma volta por bit ligado da chave
  return s;
}

uint8_t swish_xorshift_next(uint32_t &state, uint8_t &counter) {
  uint8_t b = (uint8_t)(state >> (counter * 8));
  if (counter == 3) {
    state = xs(state);
    counter = 0;
  } else {
    counter++;
  }
  return b;
}

bool swish_looks_like(const SaveReader &r) {
  if (r.size < 64 + SWISH_HASH_SIZE) return false;
  uint8_t b[5];
  if (!raw_read(r, 0, b, 5)) return false;
  for (int i = 0; i < 5; i++) b[i] ^= kPad[i];
  uint32_t st = swish_xorshift_init(read_u32_le(b));
  uint8_t c = 0;
  uint8_t t = b[4] ^ swish_xorshift_next(st, c);
  return (t >= kBool1 && t <= kArray) || type_size(t);
}

bool swish_scan(const SaveReader &r, const uint32_t *keys, uint8_t n, SwishBlock *out, uint32_t *count) {
  memset(out, 0, sizeof(SwishBlock) * n);
  if (!r.scratch || r.size < SWISH_HASH_SIZE) return false;
  const size_t end = r.size - SWISH_HASH_SIZE;
  Window w(r);
  size_t at = 0;
  uint32_t blocks = 0;
  while (at < end) {
    const uint8_t *p = w.get(at, 5);
    if (!p) return false;
    uint32_t key = read_u32_le(p);
    uint32_t st = swish_xorshift_init(key);
    uint8_t c = 0;
    uint8_t t = p[4] ^ swish_xorshift_next(st, c);
    size_t hdr = 5;  // chave + tipo
    uint32_t size = 0;
    if (t == kObject || t == kArray) {
      const uint8_t *q = w.get(at + 5, t == kArray ? 5 : 4);
      if (!q) return false;
      uint32_t v = 0;
      for (int i = 0; i < 4; i++) v |= (uint32_t)(q[i] ^ swish_xorshift_next(st, c)) << (8 * i);
      hdr += 4;
      if (t == kObject) {
        size = v;
      } else {
        uint8_t es = type_size(q[4] ^ swish_xorshift_next(st, c));
        hdr += 1;
        if (!es) return false;
        size = v * es;
      }
    } else if (t > kBool3) {
      size = type_size(t);
      if (!size) return false;
    } else if (t < kBool1) {
      return false;
    }
    size_t data_at = at + hdr;
    if (size > end || data_at > end - size) return false;
    for (uint8_t i = 0; i < n; i++) {
      if (keys[i] != key) continue;
      out[i].data_at = (uint32_t)data_at;
      out[i].size = size;
      out[i].skip = (uint8_t)(hdr - 4);
    }
    at = data_at + size;
    blocks++;
  }
  if (count) *count = blocks;
  return at == end;
}

void swish_cursor_init(SwishCursor &c, const SaveReader &r, uint32_t key, const SwishBlock &b) {
  c.r = &r;
  c.key = key;
  c.block = b;
  c.pos = 0;
  c.state = swish_xorshift_init(key);
  c.counter = 0;
  for (uint8_t i = 0; i < b.skip; i++) swish_xorshift_next(c.state, c.counter);
}

void swish_cursor_seek(SwishCursor &c, uint32_t at) {
  if (at < c.pos) swish_cursor_init(c, *c.r, c.key, c.block);
  uint32_t n = at - c.pos;
  while (n && c.counter) {  // até alinhar numa volta do xorshift
    swish_xorshift_next(c.state, c.counter);
    n--;
  }
  for (; n >= 4; n -= 4) c.state = xs(c.state);
  while (n--) swish_xorshift_next(c.state, c.counter);
  c.pos = at;
}

bool swish_cursor_read(SwishCursor &c, uint8_t *out, size_t len) {
  if (!c.block.skip || c.pos + len > c.block.size) return false;
  size_t file_at = c.block.data_at + c.pos;
  if (!raw_read(*c.r, file_at, out, len)) return false;
  for (size_t i = 0; i < len; i++)
    out[i] ^= kPad[(file_at + i) % kPadPeriod] ^ swish_xorshift_next(c.state, c.counter);
  c.pos += (uint32_t)len;
  return true;
}

bool swish_block_read(const SaveReader &r, uint32_t key, const SwishBlock &b, uint32_t at, uint8_t *out,
                      size_t len) {
  SwishCursor c;
  swish_cursor_init(c, r, key, b);
  swish_cursor_seek(c, at);
  return swish_cursor_read(c, out, len);
}
