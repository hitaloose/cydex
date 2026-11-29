#include "Gen1Save.h"

#include <cstdio>
#include <cstring>

#include "Gen1Layout.h"
#include "Gen1Pk1.h"
#include "Gen1Species.h"
#include "Gen1Text.h"

namespace {

constexpr size_t kPartyList = gen1_list_size(6, GEN1_PK1_PARTY_SIZE);  // 0x194
constexpr size_t kBoxList = gen1_list_size(GEN1_BOX_SLOTS, GEN1_PK1_STORED_SIZE);  // 0x462
constexpr size_t kChecked = GEN1_CHECKSUM - GEN1_TRAINER_NAME;
static_assert(kPartyList == 0x194 && kBoxList == 0x462, "listas do Gen1");
static_assert(kChecked <= SAVE_SCRATCH_SIZE, "área do checksum não cabe no rascunho");
static_assert(GEN1_BOX_SLOTS <= SAVE_BOX_SLOTS, "vagas por caixa");
static_assert(GEN1_DEX_SPECIES <= SAVE_WHERE_SPECIES, "onde está não cobre o Gen1");

struct State {
  SaveGame game;
  uint8_t current_box;
  bool boxes_saved;  // bancos 2 e 3 já gravados ao menos uma vez
};
static_assert(sizeof(State) <= sizeof(SaveHandle::state), "estado do Gen1 não cabe");

const State &st(const SaveHandle &h) { return *(const State *)h.state; }

bool rd(const SaveReader &r, size_t at, void *out, size_t len) {
  return at + len <= r.size && r.read(at, (uint8_t *)out, len, r.user);
}

// Total ≤ cap e 0xFF logo depois das espécies (SaveUtil.IsListValidG12).
bool list_ok(const uint8_t *list, uint8_t cap) { return list[0] <= cap && list[1 + list[0]] == 0xFF; }

bool list_at(const SaveReader &r, uint32_t at, uint8_t cap) {
  uint8_t b[2 + 20];
  if (!rd(r, at, b, (size_t)cap + 2)) return false;
  return list_ok(b, cap);
}

bool detect(const SaveReader &r) {
  return r.size == GEN1_SAVE_SIZE && list_at(r, GEN1_PARTY, 6) && list_at(r, GEN1_BOX_CURRENT_DATA, GEN1_BOX_SLOTS);
}

bool open(SaveHandle &h) {
  const SaveReader &r = h.reader;
  if (!r.scratch || !detect(r)) return false;
  if (!rd(r, GEN1_TRAINER_NAME, r.scratch, kChecked + 1)) return false;
  uint8_t sum = 0;
  for (size_t i = 0; i < kChecked; i++) sum = (uint8_t)(sum + r.scratch[i]);
  if ((uint8_t)~sum != r.scratch[kChecked]) return false;

  uint8_t b[2];
  State s{};
  // Como o PKHeX: o inicial decide; sem inicial, a amizade do Pikachu.
  if (!rd(r, GEN1_STARTER, b, 1) || !rd(r, GEN1_PIKA_FRIENDSHIP, b + 1, 1)) return false;
  bool yellow = b[0] ? b[0] == GEN1_INTERNAL_PIKACHU : b[1] != 0;
  s.game = yellow ? SaveGame::Yellow : SaveGame::RedBlue;
  if (!rd(r, GEN1_CURRENT_BOX, b, 1)) return false;
  s.current_box = b[0] & 0x7F;
  s.boxes_saved = (b[0] & 0x80) != 0;
  memcpy(h.state, &s, sizeof(s));
  return true;
}

bool bit(const uint8_t *bits, uint16_t n) { return (bits[(n - 1) >> 3] >> ((n - 1) & 7)) & 1; }

bool read_dex(const SaveReader &r, uint8_t *caught, uint8_t *seen) {
  return rd(r, GEN1_DEX_CAUGHT, caught, GEN1_DEX_BYTES) && rd(r, GEN1_DEX_SEEN, seen, GEN1_DEX_BYTES);
}

bool merge_dex(const SaveReader &r, DexStatus &out) {
  SaveHandle h{};
  h.reader = r;
  if (!open(h)) return false;
  uint8_t caught[GEN1_DEX_BYTES], seen[GEN1_DEX_BYTES];
  if (!read_dex(r, caught, seen)) return false;
  for (uint16_t n = 1; n <= GEN1_DEX_SPECIES; n++) {  // o último bit do byte 19 é lixo
    if (bit(caught, n)) out.mark_caught(n);
    else if (bit(seen, n)) out.mark_seen(n);
  }
  return true;
}

// Criatura `i` de uma lista crua.
bool decode_at(const uint8_t *list, uint8_t cap, bool party, uint8_t i, SaveMon *m) {
  int size = party ? GEN1_PK1_PARTY_SIZE : GEN1_PK1_STORED_SIZE;
  const uint8_t *raw = list + gen1_list_mons(cap) + (size_t)i * size;
  const uint8_t *ot = list + gen1_list_ots(cap, size) + (size_t)i * GEN1_NAME_SIZE;
  const uint8_t *nick = list + gen1_list_nicks(cap, size) + (size_t)i * GEN1_NAME_SIZE;
  return gen1_pk1_decode(raw, party, nick, ot, m);
}

// Time cru no rascunho; devolve quantos (0 se a lista for inválida).
uint8_t party_raw(const SaveHandle &h) {
  if (!rd(h.reader, GEN1_PARTY, h.reader.scratch, kPartyList)) return 0;
  return list_ok(h.reader.scratch, 6) ? h.reader.scratch[0] : 0;
}

uint8_t read_party(const SaveHandle &h, SaveMon out[6]) {
  uint8_t count = party_raw(h), n = 0;
  for (uint8_t i = 0; i < count; i++)
    if (decode_at(h.reader.scratch, 6, true, i, &out[n])) n++;
  for (uint8_t i = n; i < 6; i++) memset(&out[i], 0, sizeof(SaveMon));
  return n;
}

// Caixa crua no rascunho; devolve quantas criaturas. A atual vem do banco 1;
// as outras, dos bancos 2 e 3, só se o jogo já tiver gravado lá (antes disso
// o conteúdo é lixo e a caixa conta como vazia).
uint8_t box_raw(const SaveHandle &h, uint8_t box) {
  uint32_t at;
  if (box == st(h).current_box) at = GEN1_BOX_CURRENT_DATA;
  else if (st(h).boxes_saved) at = gen1_box_offset(box);
  else return 0;
  if (!rd(h.reader, at, h.reader.scratch, kBoxList)) return 0;
  return list_ok(h.reader.scratch, GEN1_BOX_SLOTS) ? h.reader.scratch[0] : 0;
}

bool read_box(const SaveHandle &h, uint8_t box, SaveMon out[SAVE_BOX_SLOTS], char *name, size_t name_size) {
  if (box >= GEN1_BOX_COUNT) return false;
  for (int i = 0; i < SAVE_BOX_SLOTS; i++) memset(&out[i], 0, sizeof(SaveMon));
  uint8_t count = box_raw(h, box);
  for (uint8_t i = 0; i < count; i++) decode_at(h.reader.scratch, GEN1_BOX_SLOTS, false, i, &out[i]);
  // O Gen1 não guarda nome de caixa: é o que o jogo mostra.
  if (name && name_size) snprintf(name, name_size, "BOX %u", (unsigned)(box + 1));
  return true;
}

uint8_t hof_count(const SaveHandle &h) {
  uint8_t n = 0;
  if (!rd(h.reader, GEN1_HOF_COUNT, &n, 1)) return 0;
  return n > GEN1_HOF_TEAMS ? GEN1_HOF_TEAMS : n;
}

// O jogo põe o time novo no fim e, cheio, empurra os outros: 0 = o mais antigo.
bool read_hof_raw(const SaveHandle &h, uint8_t team, uint8_t *raw) {
  if (team >= hof_count(h)) return false;
  return rd(h.reader, GEN1_HOF + (size_t)team * GEN1_HOF_TEAM_SIZE, raw, GEN1_HOF_TEAM_SIZE);
}

// Criatura do Hall (16 B): espécie interna (0xFF = vaga vazia), nível, apelido.
bool decode_hof_mon(const uint8_t *p, SaveMon *m) {
  memset(m, 0, sizeof(*m));
  if (p[0] == 0xFF) return false;
  m->species = gen1_species_national(p[0]);
  if (!m->species) return false;
  m->gen = 1;
  m->level = p[1];
  gen1_text_decode(p + 2, GEN1_NAME_SIZE, m->nick, sizeof(m->nick));
  return true;
}

uint8_t read_hof_team(const SaveHandle &h, uint8_t team, SaveMon out[6]) {
  uint8_t raw[GEN1_HOF_TEAM_SIZE];
  uint8_t n = 0;
  if (read_hof_raw(h, team, raw))
    for (int i = 0; i < 6; i++)
      if (decode_hof_mon(raw + i * GEN1_HOF_MON_SIZE, &out[n])) n++;
  for (uint8_t i = n; i < 6; i++) memset(&out[i], 0, sizeof(SaveMon));
  return n;
}

uint32_t fnv(uint32_t h, uint32_t v) {
  for (int i = 0; i < 4; i++) {
    h ^= (v >> (8 * i)) & 0xFF;
    h *= 16777619u;
  }
  return h;
}

uint32_t bcd(const uint8_t *p, int n) {
  uint32_t v = 0;
  for (int i = 0; i < n; i++) v = v * 100 + (p[i] >> 4) * 10 + (p[i] & 15);
  return v;
}

void note_mon(SaveSummary &s, const SaveMon &m, uint8_t place) {
  if (m.species > SAVE_WHERE_SPECIES) return;
  uint8_t &w = s.where[m.species - 1];
  if (place == SAVE_WHERE_PARTY || w == SAVE_WHERE_NONE) w = place;
}

bool summarize(const SaveHandle &h, SaveSummary &s) {
  memset(&s, 0, sizeof(s));
  const SaveReader &r = h.reader;
  s.game = st(h).game;

  uint8_t b[GEN1_NAME_SIZE];
  if (rd(r, GEN1_TRAINER_NAME, b, GEN1_NAME_SIZE)) gen1_text_decode(b, GEN1_NAME_SIZE, s.name, sizeof(s.name));
  if (rd(r, GEN1_TID, b, 2)) s.tid = (uint16_t)((b[0] << 8) | b[1]);
  if (rd(r, GEN1_MONEY, b, 3)) s.money = bcd(b, 3);
  if (rd(r, GEN1_BADGES, b, 1)) s.badges = b[0];
  s.badge_total = 8;
  if (rd(r, GEN1_PLAY_TIME, b, 4)) {
    s.hours = b[0];
    s.minutes = b[2];
    s.seconds = b[3];
  }

  uint8_t caught[GEN1_DEX_BYTES], seen[GEN1_DEX_BYTES];
  s.dex_total = GEN1_DEX_SPECIES;
  if (read_dex(r, caught, seen)) {
    for (uint16_t n = 1; n <= GEN1_DEX_SPECIES; n++) {
      bool c = bit(caught, n);
      if (c) s.caught++;
      if (c || bit(seen, n)) s.seen++;
    }
  }

  SaveMon m;
  uint8_t count = party_raw(h);
  for (uint8_t i = 0; i < count; i++) {
    if (!decode_at(r.scratch, 6, true, i, &m)) continue;
    SavePartyBrief &p = s.party[s.party_count++];
    p.species = m.species;
    p.level = m.level;
    strncpy(p.nick, m.nick, sizeof(p.nick) - 1);
    note_mon(s, m, SAVE_WHERE_PARTY);
  }

  s.box_total = GEN1_BOX_COUNT;
  for (uint8_t bx = 0; bx < GEN1_BOX_COUNT; bx++) {
    uint8_t k = box_raw(h, bx);
    for (uint8_t i = 0; i < k; i++) {
      if (!decode_at(r.scratch, GEN1_BOX_SLOTS, false, i, &m)) continue;
      s.box_count++;
      note_mon(s, m, (uint8_t)(bx + 1));
    }
  }

  // Sem PID nem ID no Hall do Gen1: espécie, nível e apelido de cada vaga.
  // O Gen1 não guarda quando foi a vitória: first_hof = 0.
  uint8_t raw[GEN1_HOF_TEAM_SIZE];
  uint8_t teams = hof_count(h);
  for (uint8_t t = 0; t < teams && s.hof_count < SAVE_HOF_MAX; t++) {
    if (!read_hof_raw(h, t, raw) || raw[0] == 0xFF) break;
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < GEN1_HOF_TEAM_SIZE; i += 4) {
      uint32_t v = (uint32_t)raw[i] | ((uint32_t)raw[i + 1] << 8) | ((uint32_t)raw[i + 2] << 16) |
                   ((uint32_t)raw[i + 3] << 24);
      hash = fnv(hash, v);
    }
    s.hof_hash[s.hof_count++] = hash;
  }
  return true;
}

}  // namespace

const SaveFormat GEN1_SAVE_FORMAT = {
    "gen1", detect, merge_dex, open, summarize, read_party, read_box, read_hof_team,
};
