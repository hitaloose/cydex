#include "Gen9Save.h"

#include <cstdio>
#include <cstring>

#include "Gen9Layout.h"
#include "Gen9Pk9.h"
#include "Gen9Species.h"
#include "Swish.h"
#include "utils/ByteUtils.h"

namespace {

constexpr size_t kMinSize = 0x100000, kMaxSize = 0x800000;  // ZA ~3 MB, SV ~4,4 MB

enum Role : uint8_t { kBox, kParty, kMyStatus, kBoxLayout, kMoney, kTime, kDex, kRoles };

struct Layout {
  uint32_t party_stride, box_stride;
  uint32_t time_key;
};
constexpr Layout kSV = {GEN9_PK_SIZE, GEN9_PK_SIZE, GEN9_KEY_PLAY_TIME_SV};
constexpr Layout kZA = {GEN9_PK_SIZE + 0x88, GEN9_PK_SIZE + 0x40, GEN9_KEY_PLAYED_SECONDS_ZA};

// O que o open acha na varredura (32 B, cabe no SaveHandle::state).
struct State {
  uint8_t za;   // 0 = SV, 1 = Z-A
  Gen9Dex dex;
  uint16_t dex_entries;
  uint32_t at[kRoles];  // onde começam os dados de cada bloco
};
static_assert(sizeof(State) <= sizeof(SaveHandle::state), "estado do Gen9 não cabe");

const State &st(const SaveHandle &h) { return *(const State *)h.state; }
const Layout &lay(const State &s) { return s.za ? kZA : kSV; }

uint32_t dex_key(Gen9Dex d) {
  return d == Gen9Dex::Paldea ? GEN9_KEY_DEX_PALDEA : d == Gen9Dex::Kitakami ? GEN9_KEY_DEX_KITAKAMI : GEN9_KEY_DEX_ZA;
}
uint32_t dex_entry_size(Gen9Dex d) { return d == Gen9Dex::Paldea ? 0x18 : d == Gen9Dex::Kitakami ? 0x20 : 0x84; }

uint32_t role_key(const State &s, Role r) {
  switch (r) {
    case kBox: return GEN9_KEY_BOX;
    case kParty: return GEN9_KEY_PARTY;
    case kMyStatus: return GEN9_KEY_MY_STATUS;
    case kBoxLayout: return GEN9_KEY_BOX_LAYOUT;
    case kMoney: return GEN9_KEY_MONEY;
    case kTime: return lay(s).time_key;
    default: return dex_key(s.dex);
  }
}

// Bytes do fluxo antes dos dados: objeto = tipo + tamanho; array = + subtipo;
// valor simples (dinheiro, segundos do Z-A) = só o tipo.
uint8_t role_skip(const State &s, Role r) {
  if (r == kMoney || (r == kTime && s.za)) return 1;
  return r == kBoxLayout ? 6 : 5;
}

SwishBlock block(const State &s, Role r) {
  // O tamanho foi conferido no open; daqui em diante só se lê o que cabe.
  return SwishBlock{s.at[r], 0xFFFFFFFFu, s.at[r] ? role_skip(s, r) : (uint8_t)0};
}

bool read_role(const SaveHandle &h, Role r, uint32_t at, uint8_t *out, size_t len) {
  const State &s = st(h);
  if (!s.at[r]) return false;
  return swish_block_read(h.reader, role_key(s, r), block(s, r), at, out, len);
}

// ---------- varredura (com memória dos saves já varridos) ----------

struct Seen {
  uint8_t hash[8];
  uint32_t size;
  State state;
};
Seen s_seen[4];
uint8_t s_seen_next;

bool size_ok(const SaveReader &r) { return r.size >= kMinSize && r.size <= kMaxSize; }

bool detect(const SaveReader &r) { return size_ok(r) && swish_looks_like(r); }

bool scan(const SaveReader &r, State *out) {
  const uint32_t keys[] = {GEN9_KEY_BOX,          GEN9_KEY_PARTY,        GEN9_KEY_MY_STATUS,
                           GEN9_KEY_BOX_LAYOUT,   GEN9_KEY_MONEY,        GEN9_KEY_PLAY_TIME_SV,
                           GEN9_KEY_PLAYED_SECONDS_ZA, GEN9_KEY_DEX_PALDEA, GEN9_KEY_DEX_KITAKAMI,
                           GEN9_KEY_DEX_ZA};
  constexpr uint8_t n = sizeof(keys) / sizeof(keys[0]);
  SwishBlock b[n];
  uint32_t count = 0;
  if (!swish_scan(r, keys, n, b, &count)) return false;
  State s{};
  s.za = b[9].skip ? 1 : 0;
  if (s.za) s.dex = Gen9Dex::ZA;
  else if (b[8].skip && b[8].size) s.dex = Gen9Dex::Kitakami;
  else if (b[7].skip) s.dex = Gen9Dex::Paldea;
  const SwishBlock &dex = s.za ? b[9] : s.dex == Gen9Dex::Kitakami ? b[8] : b[7];
  const SwishBlock &time = s.za ? b[6] : b[5];
  const Layout &L = lay(s);
  // Os tamanhos mínimos que o resto do código supõe.
  if (b[0].size < (uint32_t)GEN9_BOX_COUNT * GEN9_BOX_SLOTS * L.box_stride - (L.box_stride - GEN9_PK_SIZE))
    return false;
  if (b[1].size < 5 * L.party_stride + GEN9_PK_SIZE || b[2].size < 0x2A) return false;
  s.at[kBox] = b[0].data_at;
  s.at[kParty] = b[1].data_at;
  s.at[kMyStatus] = b[2].data_at;
  if (b[3].size >= GEN9_BOX_COUNT * GEN9_BOX_NAME_SIZE) s.at[kBoxLayout] = b[3].data_at;
  if (b[4].size == 4) s.at[kMoney] = b[4].data_at;
  if (time.size >= (s.za ? 8u : 12u)) s.at[kTime] = time.data_at;
  if (s.dex != Gen9Dex::None) {
    uint32_t e = dex.size / dex_entry_size(s.dex);
    s.dex_entries = (uint16_t)(e > 0xFFFF ? 0xFFFF : e);
    s.at[kDex] = dex.data_at;
  }
  *out = s;
  return true;
}

bool open(SaveHandle &h) {
  const SaveReader &r = h.reader;
  if (!r.scratch || !detect(r)) return false;
  uint8_t hash[8];
  if (!r.read(r.size - SWISH_HASH_SIZE, hash, sizeof(hash), r.user)) return false;
  for (const Seen &e : s_seen) {
    if (e.size == r.size && memcmp(e.hash, hash, sizeof(hash)) == 0) {
      memcpy(h.state, &e.state, sizeof(State));
      return true;
    }
  }
  State s;
  if (!scan(r, &s)) return false;
  Seen &e = s_seen[s_seen_next];
  s_seen_next = (uint8_t)((s_seen_next + 1) % (sizeof(s_seen) / sizeof(s_seen[0])));
  memcpy(e.hash, hash, sizeof(hash));
  e.size = (uint32_t)r.size;
  e.state = s;
  memcpy(h.state, &s, sizeof(State));
  return true;
}

// ---------- dex ----------

// Visto/capturado de cada espécie (nº nacional), entrada por entrada, em
// pedaços do rascunho.
template <typename F>
bool for_each_dex(const SaveHandle &h, F &&fn) {
  const State &s = st(h);
  if (s.dex == Gen9Dex::None) return true;
  const uint32_t es = dex_entry_size(s.dex);
  SwishCursor c;
  swish_cursor_init(c, h.reader, role_key(s, kDex), block(s, kDex));
  const uint32_t per = SAVE_SCRATCH_SIZE / es;
  for (uint32_t i = 0; i < s.dex_entries; i += per) {
    uint32_t k = s.dex_entries - i < per ? s.dex_entries - i : per;
    if (!swish_cursor_read(c, h.reader.scratch, k * es)) return false;
    for (uint32_t j = 0; j < k; j++) {
      uint16_t n = gen9_species_national((uint16_t)(i + j));
      if (n == 0 || n > 1025) continue;
      const uint8_t *p = h.reader.scratch + j * es;
      bool caught, seen;
      if (s.dex == Gen9Dex::Paldea) {
        uint32_t state = read_u32_le(p);
        caught = state >= 3;
        seen = state >= 2;
      } else {
        caught = read_u32_le(p) != 0;
        seen = caught || read_u32_le(p + 4) != 0;
      }
      if (seen) fn(n, caught);
    }
  }
  return true;
}

bool merge_dex(const SaveReader &r, DexStatus &out) {
  SaveHandle h{};
  h.reader = r;
  if (!open(h)) return false;
  return for_each_dex(h, [&](uint16_t n, bool caught) {
    if (caught) out.mark_caught(n);
    else out.mark_seen(n);
  });
}

// ---------- criaturas ----------

// `count` vagas seguidas de um bloco (`stride` B cada), lidas aos pedaços no
// rascunho; `fn(i, mon)` pra cada uma que decodifica.
template <typename F>
bool for_each_slot(const SaveHandle &h, Role role, uint32_t first, uint32_t count, uint32_t stride, F &&fn) {
  const State &s = st(h);
  SwishCursor c;
  swish_cursor_init(c, h.reader, role_key(s, role), block(s, role));
  swish_cursor_seek(c, first * stride);
  const uint32_t per = SAVE_SCRATCH_SIZE / stride;
  SaveMon m;
  for (uint32_t i = 0; i < count; i += per) {
    uint32_t k = count - i < per ? count - i : per;
    // A última vaga não precisa da folga depois dela.
    if (!swish_cursor_read(c, h.reader.scratch, (k - 1) * stride + GEN9_PK_SIZE)) return false;
    if (stride > GEN9_PK_SIZE && i + k < count) swish_cursor_seek(c, c.pos + (stride - GEN9_PK_SIZE));
    for (uint32_t j = 0; j < k; j++)
      if (gen9_pk_decode(h.reader.scratch + j * stride, &m)) fn(i + j, m);
  }
  return true;
}

uint8_t read_party(const SaveHandle &h, SaveMon out[6]) {
  uint8_t n = 0;
  for_each_slot(h, kParty, 0, 6, lay(st(h)).party_stride, [&](uint32_t, const SaveMon &m) {
    if (n < 6) out[n++] = m;
  });
  for (uint8_t i = n; i < 6; i++) memset(&out[i], 0, sizeof(SaveMon));
  return n;
}

bool read_box(const SaveHandle &h, uint8_t box, SaveMon out[SAVE_BOX_SLOTS], char *name, size_t name_size) {
  if (box >= GEN9_BOX_COUNT) return false;
  for (int i = 0; i < SAVE_BOX_SLOTS; i++) memset(&out[i], 0, sizeof(SaveMon));
  bool ok = for_each_slot(h, kBox, (uint32_t)box * GEN9_BOX_SLOTS, GEN9_BOX_SLOTS, lay(st(h)).box_stride,
                          [&](uint32_t i, const SaveMon &m) { out[i] = m; });
  if (name && name_size) {
    uint8_t raw[GEN9_BOX_NAME_SIZE];
    name[0] = 0;
    if (read_role(h, kBoxLayout, (uint32_t)box * GEN9_BOX_NAME_SIZE, raw, sizeof(raw)))
      gen9_text_decode(raw, GEN9_BOX_NAME_SIZE / 2, name, (int)name_size);
    if (!name[0]) snprintf(name, name_size, "Box %u", (unsigned)(box + 1));  // o padrão do jogo
  }
  return ok;
}

uint8_t read_hof_team(const SaveHandle &, uint8_t, SaveMon out[6]) {
  for (int i = 0; i < 6; i++) memset(&out[i], 0, sizeof(SaveMon));
  return 0;  // nem SV nem Z-A têm Hall da Fama
}

void note_mon(SaveSummary &s, const SaveMon &m, uint8_t place) {
  if (m.shiny) s.shiny_count++;
  if (m.egg || m.species > SAVE_WHERE_SPECIES) return;
  uint8_t &w = s.where[m.species - 1];
  if (place == SAVE_WHERE_PARTY || w == SAVE_WHERE_NONE) w = place;
}

SaveGame game_of(uint8_t g) {
  switch (g) {
    case GEN9_GAME_SCARLET: return SaveGame::Scarlet;
    case GEN9_GAME_VIOLET: return SaveGame::Violet;
    default: return SaveGame::LegendsZA;
  }
}

bool summarize(const SaveHandle &h, SaveSummary &s) {
  memset(&s, 0, sizeof(s));
  const State &state = st(h);
  uint8_t my[0x2A];
  if (!read_role(h, kMyStatus, 0, my, sizeof(my))) return false;
  s.game = state.za ? SaveGame::LegendsZA : game_of(my[4]);
  s.tid = read_u16_le(my);
  s.sid = read_u16_le(my + 2);
  s.gender = my[5] ? 1 : 0;
  gen9_text_decode(my + 0x10, 13, s.name, sizeof(s.name));

  uint8_t b[12];
  if (read_role(h, kMoney, 0, b, 4)) s.money = read_u32_le(b);
  if (state.za) {
    if (read_role(h, kTime, 0, b, 8)) {
      double sec;
      memcpy(&sec, b, sizeof(sec));  // little-endian como o ESP32 e o PC
      uint32_t t = sec > 0 && sec < 4.0e9 ? (uint32_t)sec : 0;
      s.hours = (uint16_t)(t / 3600 > 0xFFFF ? 0xFFFF : t / 3600);
      s.minutes = (uint8_t)(t / 60 % 60);
      s.seconds = (uint8_t)(t % 60);
    }
  } else if (read_role(h, kTime, 0, b, 12)) {
    uint32_t hh = read_u32_le(b);
    s.hours = (uint16_t)(hh > 0xFFFF ? 0xFFFF : hh);
    s.minutes = (uint8_t)read_u32_le(b + 4);
    s.seconds = (uint8_t)read_u32_le(b + 8);
  }
  s.badge_total = 0;  // SV guarda as insígnias em flags de evento; Z-A não tem

  s.dex_total = 1025;
  for_each_dex(h, [&](uint16_t, bool caught) {
    s.seen++;
    if (caught) s.caught++;
  });

  SaveMon party[6];
  uint8_t pc = read_party(h, party);
  for (uint8_t i = 0; i < pc; i++) {
    const SaveMon &m = party[i];
    SavePartyBrief &p = s.party[s.party_count++];
    p.species = m.species;
    p.level = m.level;
    p.flags = (m.shiny ? SAVE_MON_SHINY : 0) | (m.egg ? SAVE_MON_EGG : 0);
    strncpy(p.nick, m.nick, sizeof(p.nick) - 1);
    note_mon(s, m, SAVE_WHERE_PARTY);
  }

  s.box_total = GEN9_BOX_COUNT;
  for_each_slot(h, kBox, 0, (uint32_t)GEN9_BOX_COUNT * GEN9_BOX_SLOTS, lay(state).box_stride,
                [&](uint32_t i, const SaveMon &m) {
                  s.box_count++;
                  note_mon(s, m, (uint8_t)(i / GEN9_BOX_SLOTS + 1));
                });
  return true;
}

}  // namespace

const SaveFormat GEN9_SAVE_FORMAT = {
    "gen9", detect, merge_dex, open, summarize, read_party, read_box, read_hof_team,
};
