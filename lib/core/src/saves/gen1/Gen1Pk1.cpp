#include "Gen1Pk1.h"

#include <cstring>

#include "Gen1Species.h"
#include "Gen1Text.h"

namespace {

uint16_t be16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }

// Ordem do jogo (PS, Atq, Def, Vel, Esp) → índice no SaveMon.
// Especial entra em AtE (3) e em DfE (4).
constexpr uint8_t kVel = 5, kAtE = 3, kDfE = 4;

}  // namespace

uint8_t gen1_stat_exp_term(uint16_t v) {
  uint32_t r = 0;
  while (r < 255 && r * r < v) r++;  // ceil(sqrt), que o jogo limita a 255
  return (uint8_t)(r / 4);
}

bool gen1_pk1_decode(const uint8_t *raw, bool party, const uint8_t *nick, const uint8_t *ot, SaveMon *m) {
  memset(m, 0, sizeof(*m));
  uint16_t species = gen1_species_national(raw[0]);
  if (!species) return false;
  m->species = species;
  m->gen = 1;
  m->tid = be16(raw + 0x0C);
  m->exp = ((uint32_t)raw[0x0E] << 16) | ((uint32_t)raw[0x0F] << 8) | raw[0x10];
  m->level = party ? raw[0x21] : raw[0x03];  // 0 na caixa = conta pela exp
  for (int i = 0; i < 4; i++) {
    m->moves[i] = raw[0x08 + i];
    m->pp[i] = raw[0x1D + i] & 0x3F;
    m->pp_ups[i] = raw[0x1D + i] >> 6;
  }
  uint8_t atk = raw[0x1B] >> 4, def = raw[0x1B] & 15, spe = raw[0x1C] >> 4, spc = raw[0x1C] & 15;
  m->ivs[0] = (uint8_t)(((atk & 1) << 3) | ((def & 1) << 2) | ((spe & 1) << 1) | (spc & 1));
  m->ivs[1] = atk;
  m->ivs[2] = def;
  m->ivs[kAtE] = m->ivs[kDfE] = spc;
  m->ivs[kVel] = spe;
  uint8_t se[5];
  for (int i = 0; i < 5; i++) se[i] = gen1_stat_exp_term(be16(raw + 0x11 + 2 * i));
  m->evs[0] = se[0];
  m->evs[1] = se[1];
  m->evs[2] = se[2];
  m->evs[kVel] = se[3];
  m->evs[kAtE] = m->evs[kDfE] = se[4];
  if (party) {
    m->hp = be16(raw + 0x01);
    m->stats[0] = be16(raw + 0x22);
    m->stats[1] = be16(raw + 0x24);
    m->stats[2] = be16(raw + 0x26);
    m->stats[kVel] = be16(raw + 0x28);
    m->stats[kAtE] = m->stats[kDfE] = be16(raw + 0x2A);
  }
  gen1_text_decode(nick, GEN1_NAME_SIZE, m->nick, sizeof(m->nick));
  gen1_text_decode(ot, GEN1_NAME_SIZE, m->ot, sizeof(m->ot));
  return true;
}
