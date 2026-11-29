#include "Gen9Pk9.h"

#include <cstring>

#include "Gen9Species.h"
#include "logic/TextFit.h"
#include "saves/PkBlockOrder.h"
#include "saves/gen3/Gen3Pk3.h"
#include "utils/ByteUtils.h"

namespace {

constexpr int kBlock = 0x50;
constexpr int kStored = 8 + 4 * kBlock;  // 0x148

void crypt(uint8_t *p, int len, uint32_t seed) {
  for (int i = 0; i < len; i += 2) {
    seed = 0x41C64E6D * seed + 0x6073;
    p[i] ^= (uint8_t)(seed >> 16);
    p[i + 1] ^= (uint8_t)(seed >> 24);
  }
}

void put16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

uint16_t checksum(const uint8_t *p) {
  uint16_t s = 0;
  for (int i = 8; i < kStored; i += 2) s = (uint16_t)(s + read_u16_le(p + i));
  return s;
}

size_t utf8(uint32_t u, char *o) {
  if (u < 0x80) return o[0] = (char)u, 1;
  if (u < 0x800) {
    o[0] = (char)(0xC0 | (u >> 6));
    o[1] = (char)(0x80 | (u & 0x3F));
    return 2;
  }
  o[0] = (char)(0xE0 | (u >> 12));
  o[1] = (char)(0x80 | ((u >> 6) & 0x3F));
  o[2] = (char)(0x80 | (u & 0x3F));
  return 3;
}

// Ordem do jogo (PS, Atq, Def, Vel, AtE, DfE) → SaveMon (PS, Atq, Def, AtE, DfE, Vel).
constexpr uint8_t kToMon[6] = {0, 1, 2, 5, 3, 4};

}  // namespace

void gen9_text_decode(const uint8_t *data, int chars, char *out, int out_size) {
  int at = 0;
  for (int i = 0; i < chars; i++) {
    uint16_t c = read_u16_le(data + 2 * i);
    if (!c) break;
    char b[3];
    size_t n = utf8(font_has_glyph(c) ? c : '?', b);
    if (at + (int)n >= out_size) break;
    memcpy(out + at, b, n);
    at += (int)n;
  }
  out[at] = 0;
}

bool gen9_pk_decode(uint8_t *raw, SaveMon *m) {
  memset(m, 0, sizeof(*m));
  uint32_t ec = read_u32_le(raw);
  crypt(raw + 8, kStored - 8, ec);
  crypt(raw + kStored, GEN9_PK_SIZE - kStored, ec);
  uint8_t plain[4 * kBlock];
  const uint8_t *pos = kPkBlockPos[((ec >> 13) & 31) % 24];
  for (int i = 0; i < 4; i++) memcpy(plain + i * kBlock, raw + 8 + pos[i] * kBlock, kBlock);
  memcpy(raw + 8, plain, sizeof(plain));
  if (checksum(raw) != read_u16_le(raw + 6)) return false;

  uint16_t species = gen9_species_national(read_u16_le(raw + 0x08));
  if (species == 0 || species > 1025) return false;
  m->species = species;
  m->item = read_u16_le(raw + 0x0A);
  m->tid = read_u16_le(raw + 0x0C);
  m->sid = read_u16_le(raw + 0x0E);
  m->exp = read_u32_le(raw + 0x10);
  m->pid = read_u32_le(raw + 0x1C);
  m->nature = (uint8_t)(raw[0x21] % 25);
  m->shiny = gen3_is_shiny(m->tid, m->sid, m->pid);
  for (int i = 0; i < 6; i++) m->evs[kToMon[i]] = raw[0x26 + i];
  gen9_text_decode(raw + 0x58, 13, m->nick, sizeof(m->nick));
  for (int i = 0; i < 4; i++) {
    m->moves[i] = read_u16_le(raw + 0x72 + 2 * i);
    m->pp[i] = raw[0x7A + i];
    m->pp_ups[i] = raw[0x7E + i];
  }
  uint32_t iv = read_u32_le(raw + 0x8C);
  for (int i = 0; i < 6; i++) m->ivs[kToMon[i]] = (uint8_t)((iv >> (5 * i)) & 31);
  m->egg = (iv >> 30) & 1;
  gen9_text_decode(raw + 0xF8, 13, m->ot, sizeof(m->ot));
  m->level = raw[0x148];
  if (m->level) {
    m->hp = read_u16_le(raw + 0x8A);
    for (int i = 0; i < 6; i++) m->stats[kToMon[i]] = read_u16_le(raw + 0x14A + 2 * i);
  }
  if (m->level > 100) m->level = 0;
  return true;
}

void gen9_pk_encrypt(uint8_t *raw) {
  put16(raw + 6, checksum(raw));
  uint32_t ec = read_u32_le(raw);
  uint8_t shuffled[4 * kBlock];
  const uint8_t *pos = kPkBlockPos[((ec >> 13) & 31) % 24];
  for (int i = 0; i < 4; i++) memcpy(shuffled + pos[i] * kBlock, raw + 8 + i * kBlock, kBlock);
  memcpy(raw + 8, shuffled, sizeof(shuffled));
  crypt(raw + 8, kStored - 8, ec);
  crypt(raw + kStored, GEN9_PK_SIZE - kStored, ec);
}
