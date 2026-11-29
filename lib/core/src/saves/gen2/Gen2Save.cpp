#include "Gen2Save.h"

#include <cstring>

#include "Gen2Layout.h"
#include "Gen2Pk2.h"
#include "saves/gen1/Gen1Layout.h"
#include "saves/gen1/Gen1Text.h"

namespace {

const Gen2Layout *const kLayouts[] = {&GEN2_LAYOUT_GS, &GEN2_LAYOUT_CRYSTAL};
constexpr uint8_t kLayoutCount = sizeof(kLayouts) / sizeof(kLayouts[0]);

constexpr size_t kPartyList = gen1_list_size(6, GEN2_PK2_PARTY_SIZE);           // 0x1AC
constexpr size_t kBoxList = gen1_list_size(GEN2_BOX_SLOTS, GEN2_PK2_STORED_SIZE);  // 0x44E
static_assert(kPartyList == 0x1AC && kBoxList == 0x44E, "listas do Gen2");
static_assert(kBoxList + 2 == GEN2_BOX_STRIDE, "passo das caixas");
static_assert(0x2D68 - GEN2_TID + 1 <= SAVE_SCRATCH_SIZE, "área do checksum não cabe no rascunho");
static_assert(GEN2_BOX_SLOTS <= SAVE_BOX_SLOTS, "vagas por caixa");
static_assert(GEN2_DEX_SPECIES <= SAVE_WHERE_SPECIES, "onde está não cobre o Gen2");

struct State {
  uint8_t layout;
};
static_assert(sizeof(State) <= sizeof(SaveHandle::state), "estado do Gen2 não cabe");

const Gen2Layout &lay(const SaveHandle &h) { return *kLayouts[((const State *)h.state)->layout]; }

bool rd(const SaveReader &r, size_t at, void *out, size_t len) {
  return at + len <= r.size && r.read(at, (uint8_t *)out, len, r.user);
}

bool list_ok(const uint8_t *list, uint8_t cap) { return list[0] <= cap && list[1 + list[0]] == 0xFF; }

bool list_at(const SaveReader &r, uint32_t at, uint8_t cap) {
  uint8_t b[2 + 20];
  return rd(r, at, b, (size_t)cap + 2) && list_ok(b, cap);
}

bool size_ok(const SaveReader &r) { return r.size >= GEN2_SAVE_SIZE && r.size <= GEN2_SAVE_SIZE_MAX; }

// Listas no lugar e os dois marcadores em volta do checksum (barato).
bool looks_like(const SaveReader &r, const Gen2Layout &L) {
  uint8_t v1, v2;
  return rd(r, GEN2_CHECK_VALUE_1_AT, &v1, 1) && v1 == GEN2_CHECK_VALUE_1 &&
         rd(r, L.checksum + 2, &v2, 1) && v2 == GEN2_CHECK_VALUE_2 && list_at(r, L.party, 6) &&
         list_at(r, L.current_box, GEN2_BOX_SLOTS);
}

bool checksum_ok(const SaveReader &r, const Gen2Layout &L) {
  size_t n = L.checksum_end - GEN2_TID + 1;
  uint8_t want[2];
  if (!rd(r, GEN2_TID, r.scratch, n) || !rd(r, L.checksum, want, 2)) return false;
  uint16_t sum = 0;
  for (size_t i = 0; i < n; i++) sum = (uint16_t)(sum + r.scratch[i]);
  return sum == (uint16_t)(want[0] | (want[1] << 8));
}

bool detect(const SaveReader &r) {
  if (!size_ok(r)) return false;
  for (const Gen2Layout *L : kLayouts)
    if (looks_like(r, *L)) return true;
  return false;
}

bool open(SaveHandle &h) {
  const SaveReader &r = h.reader;
  if (!r.scratch || !size_ok(r)) return false;
  for (uint8_t i = 0; i < kLayoutCount; i++) {
    if (!looks_like(r, *kLayouts[i]) || !checksum_ok(r, *kLayouts[i])) continue;
    State s{i};
    memcpy(h.state, &s, sizeof(s));
    return true;
  }
  return false;
}

bool bit(const uint8_t *bits, uint16_t n) { return (bits[(n - 1) >> 3] >> ((n - 1) & 7)) & 1; }

bool read_dex(const SaveHandle &h, uint8_t *caught, uint8_t *seen) {
  const Gen2Layout &L = lay(h);
  return rd(h.reader, L.dex_caught, caught, GEN2_DEX_BYTES) && rd(h.reader, L.dex_seen, seen, GEN2_DEX_BYTES);
}

bool merge_dex(const SaveReader &r, DexStatus &out) {
  SaveHandle h{};
  h.reader = r;
  if (!open(h)) return false;
  uint8_t caught[GEN2_DEX_BYTES], seen[GEN2_DEX_BYTES];
  if (!read_dex(h, caught, seen)) return false;
  for (uint16_t n = 1; n <= GEN2_DEX_SPECIES; n++) {
    if (bit(caught, n)) out.mark_caught(n);
    else if (bit(seen, n)) out.mark_seen(n);
  }
  return true;
}

bool decode_at(const uint8_t *list, uint8_t cap, bool party, uint8_t i, SaveMon *m) {
  int size = party ? GEN2_PK2_PARTY_SIZE : GEN2_PK2_STORED_SIZE;
  const uint8_t *raw = list + gen1_list_mons(cap) + (size_t)i * size;
  const uint8_t *ot = list + gen1_list_ots(cap, size) + (size_t)i * 11;
  const uint8_t *nick = list + gen1_list_nicks(cap, size) + (size_t)i * 11;
  return gen2_pk2_decode(raw, party, list[1 + i], nick, ot, m);
}

uint8_t party_raw(const SaveHandle &h) {
  if (!rd(h.reader, lay(h).party, h.reader.scratch, kPartyList)) return 0;
  return list_ok(h.reader.scratch, 6) ? h.reader.scratch[0] : 0;
}

uint8_t read_party(const SaveHandle &h, SaveMon out[6]) {
  uint8_t count = party_raw(h), n = 0;
  for (uint8_t i = 0; i < count; i++)
    if (decode_at(h.reader.scratch, 6, true, i, &out[n])) n++;
  for (uint8_t i = n; i < 6; i++) memset(&out[i], 0, sizeof(SaveMon));
  return n;
}

uint8_t box_raw(const SaveHandle &h, uint8_t box) {
  if (!rd(h.reader, gen2_box_offset(box), h.reader.scratch, kBoxList)) return 0;
  return list_ok(h.reader.scratch, GEN2_BOX_SLOTS) ? h.reader.scratch[0] : 0;
}

bool read_box(const SaveHandle &h, uint8_t box, SaveMon out[SAVE_BOX_SLOTS], char *name, size_t name_size) {
  if (box >= GEN2_BOX_COUNT) return false;
  for (int i = 0; i < SAVE_BOX_SLOTS; i++) memset(&out[i], 0, sizeof(SaveMon));
  uint8_t count = box_raw(h, box);
  for (uint8_t i = 0; i < count; i++) decode_at(h.reader.scratch, GEN2_BOX_SLOTS, false, i, &out[i]);
  if (name && name_size) {
    uint8_t n[GEN2_BOX_NAME_SIZE];
    if (rd(h.reader, lay(h).box_names + (size_t)box * GEN2_BOX_NAME_SIZE, n, sizeof(n)))
      gen1_text_decode(n, sizeof(n), name, name_size, true);
    else
      name[0] = 0;
  }
  return true;
}

// Times gravados (do slot 0, o mais novo, até o 1º vazio).
uint8_t hof_count(const SaveHandle &h) {
  uint8_t n = 0;
  for (; n < GEN2_HOF_TEAMS; n++) {
    uint8_t b[2];
    if (!rd(h.reader, lay(h).hof + (size_t)n * GEN2_HOF_TEAM_SIZE, b, 2)) break;
    if (b[0] == 0 || b[1] == 0 || b[1] > GEN2_DEX_SPECIES) break;  // nº da vitória, 1ª espécie
  }
  return n;
}

// `team` 0 = o mais antigo, como nos outros formatos.
bool read_hof_raw(const SaveHandle &h, uint8_t team, uint8_t count, uint8_t *raw) {
  if (team >= count) return false;
  uint8_t slot = (uint8_t)(count - 1 - team);
  return rd(h.reader, lay(h).hof + (size_t)slot * GEN2_HOF_TEAM_SIZE, raw, GEN2_HOF_TEAM_SIZE);
}

bool decode_hof_mon(const uint8_t *p, SaveMon *m) {
  memset(m, 0, sizeof(*m));
  if (p[0] == 0 || p[0] > GEN2_DEX_SPECIES) return false;
  m->species = p[0];
  m->gen = 2;
  m->tid = (uint16_t)((p[1] << 8) | p[2]);
  uint8_t atk = p[3] >> 4, def = p[3] & 15, spe = p[4] >> 4, spc = p[4] & 15;
  m->shiny = gen2_is_shiny(atk, def, spe, spc);
  m->level = p[5];
  gen1_text_decode(p + 6, 10, m->nick, sizeof(m->nick), true);
  return true;
}

uint8_t read_hof_team(const SaveHandle &h, uint8_t team, SaveMon out[6]) {
  uint8_t raw[GEN2_HOF_TEAM_SIZE];
  uint8_t n = 0;
  if (read_hof_raw(h, team, hof_count(h), raw)) {
    for (int i = 0; i < 6; i++) {
      if (!decode_hof_mon(raw + 1 + i * GEN2_HOF_MON_SIZE, &out[n])) break;  // 0xFF depois do último
      n++;
    }
  }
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

void note_mon(SaveSummary &s, const SaveMon &m, uint8_t place) {
  if (m.shiny) s.shiny_count++;
  if (m.egg || m.species > SAVE_WHERE_SPECIES) return;
  uint8_t &w = s.where[m.species - 1];
  if (place == SAVE_WHERE_PARTY || w == SAVE_WHERE_NONE) w = place;
}

bool summarize(const SaveHandle &h, SaveSummary &s) {
  memset(&s, 0, sizeof(s));
  const SaveReader &r = h.reader;
  const Gen2Layout &L = lay(h);
  s.game = L.game;

  uint8_t b[11];
  if (rd(r, GEN2_TRAINER_NAME, b, 11)) gen1_text_decode(b, 11, s.name, sizeof(s.name), true);
  if (rd(r, GEN2_TID, b, 2)) s.tid = (uint16_t)((b[0] << 8) | b[1]);
  if (rd(r, L.money, b, 3)) s.money = ((uint32_t)b[0] << 16) | ((uint32_t)b[1] << 8) | b[2];
  if (L.gender && rd(r, L.gender, b, 1)) s.gender = b[0] & 1;
  if (rd(r, L.badges, b, 2)) s.badges = (uint16_t)(b[0] | (b[1] << 8));
  s.badge_total = 16;
  if (rd(r, L.play_time, b, 4)) {
    s.hours = (uint16_t)((b[0] << 8) | b[1]);
    s.minutes = b[2];
    s.seconds = b[3];
  }

  uint8_t caught[GEN2_DEX_BYTES], seen[GEN2_DEX_BYTES];
  s.dex_total = GEN2_DEX_SPECIES;
  if (read_dex(h, caught, seen)) {
    for (uint16_t n = 1; n <= GEN2_DEX_SPECIES; n++) {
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
    p.flags = (m.shiny ? SAVE_MON_SHINY : 0) | (m.egg ? SAVE_MON_EGG : 0);
    strncpy(p.nick, m.nick, sizeof(p.nick) - 1);
    note_mon(s, m, SAVE_WHERE_PARTY);
  }

  s.box_total = GEN2_BOX_COUNT;
  for (uint8_t bx = 0; bx < GEN2_BOX_COUNT; bx++) {
    uint8_t k = box_raw(h, bx);
    for (uint8_t i = 0; i < k; i++) {
      if (!decode_at(r.scratch, GEN2_BOX_SLOTS, false, i, &m)) continue;
      s.box_count++;
      note_mon(s, m, (uint8_t)(bx + 1));
    }
  }

  // Hall: espécie, ID e DVs de cada vaga. Sem tempo de jogo: first_hof = 0.
  uint8_t teams = hof_count(h);
  uint8_t raw[GEN2_HOF_TEAM_SIZE];
  for (uint8_t t = 0; t < teams && s.hof_count < SAVE_HOF_MAX; t++) {
    if (!read_hof_raw(h, t, teams, raw)) break;
    uint32_t hash = 2166136261u;
    for (int i = 0; i < 6; i++) {
      const uint8_t *p = raw + 1 + i * GEN2_HOF_MON_SIZE;
      if (p[0] == 0 || p[0] > GEN2_DEX_SPECIES) break;
      hash = fnv(hash, (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
      hash = fnv(hash, p[4]);
    }
    s.hof_hash[s.hof_count++] = hash;
  }
  return true;
}

}  // namespace

const SaveFormat GEN2_SAVE_FORMAT = {
    "gen2", detect, merge_dex, open, summarize, read_party, read_box, read_hof_team,
};
