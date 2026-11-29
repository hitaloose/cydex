#include "Gen2Pk2.h"

#include <cstring>

#include "Gen2Layout.h"
#include "saves/gen1/Gen1Pk1.h"
#include "saves/gen1/Gen1Text.h"

namespace {

uint16_t be16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }

constexpr uint8_t kAtE = 3, kDfE = 4, kVel = 5;

}  // namespace

bool gen2_is_shiny(uint8_t atk, uint8_t def, uint8_t spe, uint8_t spc) {
  return def == 10 && spe == 10 && spc == 10 && (atk & 2);
}

bool gen2_pk2_decode(const uint8_t *raw, bool party, uint8_t list_species, const uint8_t *nick,
                     const uint8_t *ot, SaveMon *m) {
  memset(m, 0, sizeof(*m));
  if (raw[0] == 0 || raw[0] > GEN2_DEX_SPECIES) return false;
  m->species = raw[0];
  m->gen = 2;
  m->egg = list_species == GEN2_EGG;
  m->item = raw[0x01];
  m->tid = be16(raw + 0x06);
  m->exp = ((uint32_t)raw[0x08] << 16) | ((uint32_t)raw[0x09] << 8) | raw[0x0A];
  m->level = raw[0x1F];
  for (int i = 0; i < 4; i++) {
    m->moves[i] = raw[0x02 + i];
    m->pp[i] = raw[0x17 + i] & 0x3F;
    m->pp_ups[i] = raw[0x17 + i] >> 6;
  }
  uint8_t atk = raw[0x15] >> 4, def = raw[0x15] & 15, spe = raw[0x16] >> 4, spc = raw[0x16] & 15;
  m->ivs[0] = (uint8_t)(((atk & 1) << 3) | ((def & 1) << 2) | ((spe & 1) << 1) | (spc & 1));
  m->ivs[1] = atk;
  m->ivs[2] = def;
  m->ivs[kAtE] = m->ivs[kDfE] = spc;
  m->ivs[kVel] = spe;
  m->shiny = gen2_is_shiny(atk, def, spe, spc);
  uint8_t se[5];
  for (int i = 0; i < 5; i++) se[i] = gen1_stat_exp_term(be16(raw + 0x0B + 2 * i));
  m->evs[0] = se[0];
  m->evs[1] = se[1];
  m->evs[2] = se[2];
  m->evs[kVel] = se[3];
  m->evs[kAtE] = m->evs[kDfE] = se[4];
  if (party) {
    m->hp = be16(raw + 0x22);
    m->stats[0] = be16(raw + 0x24);
    m->stats[1] = be16(raw + 0x26);
    m->stats[2] = be16(raw + 0x28);
    m->stats[kVel] = be16(raw + 0x2A);
    m->stats[kAtE] = be16(raw + 0x2C);
    m->stats[kDfE] = be16(raw + 0x2E);
  }
  gen1_text_decode(nick, 11, m->nick, sizeof(m->nick), true);
  gen1_text_decode(ot, 11, m->ot, sizeof(m->ot), true);
  return true;
}
