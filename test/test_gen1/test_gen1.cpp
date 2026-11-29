#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "dex/DexStatus.h"
#include "logic/MonStats.h"
#include "saves/SaveFormat.h"
#include "saves/gen1/Gen1Layout.h"
#include "saves/gen1/Gen1Pk1.h"
#include "saves/gen1/Gen1Save.h"
#include "saves/gen1/Gen1Species.h"
#include "saves/gen1/Gen1Text.h"

void setUp() {}
void tearDown() {}

static uint8_t g_scratch[SAVE_SCRATCH_SIZE];

static bool mem_read(size_t off, uint8_t *out, size_t len, void *user) {
  auto *d = (std::vector<uint8_t> *)user;
  if (off + len > d->size()) return false;
  memcpy(out, d->data() + off, len);
  return true;
}
static SaveReader reader(std::vector<uint8_t> &d) { return SaveReader{d.size(), mem_read, &d, g_scratch}; }

static void be16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v >> 8);
  p[1] = (uint8_t)v;
}

static void set_bit(uint8_t *bits, int n) { bits[(n - 1) / 8] |= (uint8_t)(1 << ((n - 1) % 8)); }

// Põe uma criatura na vaga `i` de uma lista (total e espécies já ajustados
// por quem chama).
static void put_mon(uint8_t *list, uint8_t cap, bool party, uint8_t i, uint8_t internal, uint8_t level,
                    const char *nick) {
  int size = party ? GEN1_PK1_PARTY_SIZE : GEN1_PK1_STORED_SIZE;
  uint8_t *m = list + gen1_list_mons(cap) + i * size;
  memset(m, 0, size);
  m[0] = internal;
  be16(m + 0x01, 30);
  m[0x03] = level;
  m[0x08] = 84;  // Choque do Trovão
  m[0x1D] = 0xC0 | 30;  // PP 30, 3 PP ups
  be16(m + 0x0C, 7679);
  m[0x10] = 100;        // exp
  be16(m + 0x11, 400);  // stat exp de PS: ceil(sqrt(400)) / 4 = 5
  m[0x1B] = 0xF8;       // Atq 15, Def 8
  m[0x1C] = 0x3A;       // Vel 3, Esp 10
  if (party) {
    m[0x21] = level;
    be16(m + 0x22, 57);
    be16(m + 0x24, 40);
    be16(m + 0x26, 26);
    be16(m + 0x28, 55);
    be16(m + 0x2A, 33);
  }
  gen1_text_encode("HITALO", list + gen1_list_ots(cap, size) + i * GEN1_NAME_SIZE, GEN1_NAME_SIZE);
  gen1_text_encode(nick, list + gen1_list_nicks(cap, size) + i * GEN1_NAME_SIZE, GEN1_NAME_SIZE);
}

static void set_list(uint8_t *list, uint8_t cap, std::initializer_list<uint8_t> species) {
  memset(list + 1, 0, cap + 1);
  list[0] = (uint8_t)species.size();
  int k = 1;
  for (uint8_t s : species) list[k++] = s;
  list[k] = 0xFF;
}

static void fix_checksum(std::vector<uint8_t> &d) {
  uint8_t sum = 0;
  for (size_t i = GEN1_TRAINER_NAME; i < GEN1_CHECKSUM; i++) sum = (uint8_t)(sum + d[i]);
  d[GEN1_CHECKSUM] = (uint8_t)~sum;
}

// Yellow sintético: Pikachu e Bulbasaur no time; caixa atual = 2 (Clefairy),
// com a cópia velha dela no banco 2 (Rattata); caixa 1 com Mew; 1 time no Hall.
static std::vector<uint8_t> yellow_save(bool boxes_saved = true) {
  std::vector<uint8_t> d(GEN1_SAVE_SIZE, 0);
  gen1_text_encode("HITALO", &d[GEN1_TRAINER_NAME], GEN1_NAME_SIZE);
  be16(&d[GEN1_TID], 7679);
  d[GEN1_MONEY] = 0x00;
  d[GEN1_MONEY + 1] = 0x52;
  d[GEN1_MONEY + 2] = 0x63;
  d[GEN1_BADGES] = 0x03;
  d[GEN1_PLAY_TIME] = 2;
  d[GEN1_PLAY_TIME + 2] = 46;
  d[GEN1_PLAY_TIME + 3] = 45;
  d[GEN1_STARTER] = GEN1_INTERNAL_PIKACHU;
  d[GEN1_PIKA_FRIENDSHIP] = 155;
  for (int n : {1, 25, 151}) set_bit(&d[GEN1_DEX_CAUGHT], n);
  for (int n : {1, 19, 25, 35, 150, 151}) set_bit(&d[GEN1_DEX_SEEN], n);
  d[GEN1_DEX_CAUGHT + 18] |= 0x80;  // bit 152: lixo

  uint8_t *party = &d[GEN1_PARTY];
  set_list(party, 6, {0x54, 0x99});
  put_mon(party, 6, true, 0, 0x54, 24, "PIKACHU");
  put_mon(party, 6, true, 1, 0x99, 12, "BULBA");

  d[GEN1_CURRENT_BOX] = (uint8_t)(1 | (boxes_saved ? 0x80 : 0));
  uint8_t *cur = &d[GEN1_BOX_CURRENT_DATA];
  set_list(cur, GEN1_BOX_SLOTS, {0x04});
  put_mon(cur, GEN1_BOX_SLOTS, false, 0, 0x04, 11, "CLEFAIRY");
  uint8_t *stale = &d[gen1_box_offset(1)];
  set_list(stale, GEN1_BOX_SLOTS, {0xA5});
  put_mon(stale, GEN1_BOX_SLOTS, false, 0, 0xA5, 3, "RATTATA");
  uint8_t *box1 = &d[gen1_box_offset(0)];
  set_list(box1, GEN1_BOX_SLOTS, {0x15});
  put_mon(box1, GEN1_BOX_SLOTS, false, 0, 0x15, 0, "MEW");  // nível 0: pela exp
  for (uint8_t b = 2; b < GEN1_BOX_COUNT; b++) set_list(&d[gen1_box_offset(b)], GEN1_BOX_SLOTS, {});

  d[GEN1_HOF_COUNT] = 1;
  uint8_t *hof = &d[GEN1_HOF];
  memset(hof, 0xFF, GEN1_HOF_TEAM_SIZE);
  hof[0] = 0x54;
  hof[1] = 50;
  gen1_text_encode("PIKACHU", hof + 2, GEN1_NAME_SIZE);
  hof[16] = 0x99;
  hof[17] = 48;
  gen1_text_encode("BULBA", hof + 18, GEN1_NAME_SIZE);
  fix_checksum(d);
  return d;
}

// ---------- peças ----------

void test_species_table() {
  TEST_ASSERT_EQUAL_UINT16(112, gen1_species_national(0x01));  // Rhydon
  TEST_ASSERT_EQUAL_UINT16(1, gen1_species_national(0x99));
  TEST_ASSERT_EQUAL_UINT16(25, gen1_species_national(0x54));
  TEST_ASSERT_EQUAL_UINT16(151, gen1_species_national(0x15));
  TEST_ASSERT_EQUAL_UINT16(0, gen1_species_national(0x1F));  // MissingNo
  TEST_ASSERT_EQUAL_UINT16(0, gen1_species_national(0xFF));
}

void test_text() {
  uint8_t b[11];
  gen1_text_encode("Red 2", b, sizeof(b));
  char out[24];
  gen1_text_decode(b, sizeof(b), out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("Red 2", out);
  const uint8_t sym[] = {0x8C, 0xF3, 0x8C, 0xE8, 0xEF, 0xF5, 0xE1, 0xBC, 0x50};
  gen1_text_decode(sym, sizeof(sym), out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("M/M.\xE2\x99\x82\xE2\x99\x80PK\xC3\xA9", out);
  const uint8_t trade[] = {0x5D, 0x50};
  gen1_text_decode(trade, sizeof(trade), out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("TRAINER", out);
}

void test_stat_exp_and_formula() {
  TEST_ASSERT_EQUAL_UINT8(0, gen1_stat_exp_term(0));
  TEST_ASSERT_EQUAL_UINT8(0, gen1_stat_exp_term(9));     // ceil(3) / 4
  TEST_ASSERT_EQUAL_UINT8(1, gen1_stat_exp_term(10));    // ceil(3,16) = 4
  TEST_ASSERT_EQUAL_UINT8(63, gen1_stat_exp_term(65535));  // raiz limitada a 255
  TEST_ASSERT_EQUAL_UINT8(63, gen1_stat_exp_term(64516));   // 254² = 64516
  // Mewtwo Nv 100, DVs 15, stat exp máx.: PS 415, Esp 406.
  TEST_ASSERT_EQUAL_UINT16(415, mon_stat_gb(0, 106, 15, 63, 100));
  TEST_ASSERT_EQUAL_UINT16(406, mon_stat_gb(3, 154, 15, 63, 100));
}

// ---------- save ----------

void test_detect_and_open() {
  auto d = yellow_save();
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  TEST_ASSERT_EQUAL_STRING("gen1", h.format->name);

  std::vector<uint8_t> blank(GEN1_SAVE_SIZE, 0xFF);  // SRAM nunca gravada
  SaveReader rb = reader(blank);
  TEST_ASSERT_FALSE(save_open(rb, &h));

  d[GEN1_TRAINER_NAME] ^= 1;  // checksum errado
  TEST_ASSERT_FALSE(save_open(r, &h));
}

void test_summary() {
  auto d = yellow_save();
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL((int)SaveGame::Yellow, (int)s.game);
  TEST_ASSERT_EQUAL_STRING("HITALO", s.name);
  TEST_ASSERT_EQUAL_UINT16(7679, s.tid);
  TEST_ASSERT_EQUAL_UINT32(5263, s.money);
  TEST_ASSERT_EQUAL_UINT8(2, s.badge_count());
  TEST_ASSERT_EQUAL_UINT8(8, s.badge_total);
  TEST_ASSERT_EQUAL_UINT16(2, s.hours);
  TEST_ASSERT_EQUAL_UINT8(46, s.minutes);
  TEST_ASSERT_EQUAL_UINT16(151, s.dex_total);
  TEST_ASSERT_EQUAL_UINT16(3, s.caught);  // sem o bit 152
  TEST_ASSERT_EQUAL_UINT16(6, s.seen);
  TEST_ASSERT_EQUAL_UINT8(2, s.party_count);
  TEST_ASSERT_EQUAL_UINT16(25, s.party[0].species);
  TEST_ASSERT_EQUAL_UINT8(24, s.party[0].level);
  TEST_ASSERT_EQUAL_STRING("BULBA", s.party[1].nick);
  TEST_ASSERT_EQUAL_UINT8(12, s.box_total);
  TEST_ASSERT_EQUAL_UINT16(2, s.box_count);  // Mew + Clefairy (não a cópia velha)
  TEST_ASSERT_EQUAL_UINT8(SAVE_WHERE_PARTY, s.where_of(25));
  TEST_ASSERT_EQUAL_UINT8(1, s.where_of(151));
  TEST_ASSERT_EQUAL_UINT8(2, s.where_of(35));
  TEST_ASSERT_EQUAL_UINT8(SAVE_WHERE_NONE, s.where_of(19));
  TEST_ASSERT_EQUAL_UINT8(1, s.hof_count);
  TEST_ASSERT_EQUAL_UINT32(0, s.first_hof);
}

void test_red_blue_by_starter() {
  auto d = yellow_save();
  d[GEN1_STARTER] = 0xB0;  // Charmander
  fix_checksum(d);
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL((int)SaveGame::RedBlue, (int)s.game);
}

void test_party_and_box() {
  auto d = yellow_save();
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveMon party[6];
  TEST_ASSERT_EQUAL_UINT8(2, h.format->read_party(h, party));
  const SaveMon &p = party[0];
  TEST_ASSERT_EQUAL_UINT16(25, p.species);
  TEST_ASSERT_EQUAL_UINT8(1, p.gen);
  TEST_ASSERT_EQUAL_STRING("PIKACHU", p.nick);
  TEST_ASSERT_EQUAL_STRING("HITALO", p.ot);
  TEST_ASSERT_EQUAL_UINT16(7679, p.tid);
  TEST_ASSERT_EQUAL_UINT16(84, p.moves[0]);
  TEST_ASSERT_EQUAL_UINT8(30, p.pp[0]);
  TEST_ASSERT_EQUAL_UINT8(3, p.pp_ups[0]);
  TEST_ASSERT_EQUAL_UINT16(30, p.hp);
  TEST_ASSERT_EQUAL_UINT16(57, p.stats[0]);
  TEST_ASSERT_EQUAL_UINT16(33, p.stats[3]);  // Especial em AtE e DfE
  TEST_ASSERT_EQUAL_UINT16(33, p.stats[4]);
  TEST_ASSERT_EQUAL_UINT16(55, p.stats[5]);  // Vel
  // DVs Atq 15, Def 8, Vel 3, Esp 10 -> PS = 1000 + 0 + 10 + 0 = 1010b = 10.
  TEST_ASSERT_EQUAL_UINT8(10, p.ivs[0]);
  TEST_ASSERT_EQUAL_UINT8(15, p.ivs[1]);
  TEST_ASSERT_EQUAL_UINT8(10, p.ivs[3]);
  TEST_ASSERT_EQUAL_UINT8(3, p.ivs[5]);
  TEST_ASSERT_EQUAL_UINT8(5, p.evs[0]);
  TEST_ASSERT_FALSE(p.shiny);
  TEST_ASSERT_EQUAL_UINT16(0, p.item);

  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  TEST_ASSERT_TRUE(h.format->read_box(h, 1, box, name, sizeof(name)));  // a atual, do banco 1
  TEST_ASSERT_EQUAL_STRING("BOX 2", name);
  TEST_ASSERT_EQUAL_UINT16(35, box[0].species);
  TEST_ASSERT_EQUAL_UINT8(11, box[0].level);
  TEST_ASSERT_EQUAL_UINT16(0, box[0].stats[0]);  // status: mon_fill_stats
  TEST_ASSERT_EQUAL_UINT16(0, box[1].species);
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  TEST_ASSERT_EQUAL_UINT16(151, box[0].species);
  TEST_ASSERT_EQUAL_UINT8(0, box[0].level);
  TEST_ASSERT_FALSE(h.format->read_box(h, 12, box, name, sizeof(name)));

  // Caixa da Gen1 no mon_fill_stats: nível vem do save, conta do Game Boy.
  // Clefairy (base 70/45/48/60/65/35), DVs PS 10 Atq 15 Def 8 Esp 10 Vel 3, Nv 11.
  const uint8_t base[6] = {70, 45, 48, 60, 65, 35};
  TEST_ASSERT_TRUE(h.format->read_box(h, 1, box, name, sizeof(name)));
  mon_fill_stats(box[0], base, GrowthRate::Fast);
  TEST_ASSERT_EQUAL_UINT8(11, box[0].level);
  TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(0, 70, 10, 5, 11), box[0].stats[0]);
  TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(5, 35, 3, 0, 11), box[0].stats[5]);
  TEST_ASSERT_EQUAL_UINT16(box[0].stats[0], box[0].hp);
}

void test_boxes_never_saved() {
  auto d = yellow_save(false);
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  TEST_ASSERT_EQUAL_UINT16(0, box[0].species);  // o Mew do banco 2 não vale
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL_UINT16(1, s.box_count);
}

void test_hof_and_dex() {
  auto d = yellow_save();
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveMon team[6];
  TEST_ASSERT_EQUAL_UINT8(2, h.format->read_hof_team(h, 0, team));
  TEST_ASSERT_EQUAL_UINT16(25, team[0].species);
  TEST_ASSERT_EQUAL_UINT8(50, team[0].level);
  TEST_ASSERT_EQUAL_STRING("BULBA", team[1].nick);
  TEST_ASSERT_EQUAL_UINT8(0, h.format->read_hof_team(h, 1, team));

  DexStatus dex{};
  TEST_ASSERT_EQUAL_STRING("gen1", save_merge_dex(r, dex));
  TEST_ASSERT_TRUE(dex.is_caught(151));
  TEST_ASSERT_TRUE(dex.is_seen(150));
  TEST_ASSERT_FALSE(dex.is_caught(150));
  TEST_ASSERT_FALSE(dex.is_seen(152));
}

// ---------- saves reais (opcional) ----------
// CYDEX_TEST_SAVE_RED / CYDEX_TEST_SAVE_YELLOW=<caminho> imprimem o resumo e
// conferem os status do time pela conta do Game Boy (bases do Gen1).

struct Gen1Base {
  uint16_t species;
  uint8_t hp, atk, def, spe, spc;
};
static const Gen1Base kBases[] = {
    {4, 39, 52, 43, 65, 50}, {25, 35, 55, 30, 90, 50}, {56, 40, 80, 35, 70, 35},
    {7, 44, 48, 65, 43, 50}, {1, 45, 49, 49, 45, 65},
};

static void check_real(const char *env, SaveGame want) {
  const char *path = getenv(env);
  if (!path || !*path) {
    printf("\n%s não definido\n", env);
    return;
  }
  FILE *f = fopen(path, "rb");
  TEST_ASSERT_NOT_NULL_MESSAGE(f, "não abriu o save");
  std::vector<uint8_t> d;
  uint8_t buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) d.insert(d.end(), buf, buf + n);
  fclose(f);

  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  TEST_ASSERT_EQUAL_STRING("gen1", h.format->name);
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL((int)want, (int)s.game);
  printf("\n%s TID %u · %uh%02u · $%u · insígnias %u/%u · dex %u/%u vistos %u · caixas %u · Hall %u\n", s.name,
         s.tid, s.hours, s.minutes, (unsigned)s.money, s.badge_count(), s.badge_total, s.caught, s.dex_total, s.seen,
         s.box_count, s.hof_count);
  SaveMon party[6];
  uint8_t pc = h.format->read_party(h, party);
  TEST_ASSERT_EQUAL_UINT8(pc, s.party_count);
  for (uint8_t i = 0; i < pc; i++) {
    const SaveMon &m = party[i];
    printf("  time %u: #%u %s Nv %u PS %u/%u Atq %u Def %u Esp %u Vel %u golpes %u %u %u %u\n", i, m.species, m.nick,
           m.level, m.hp, m.stats[0], m.stats[1], m.stats[2], m.stats[3], m.stats[5], m.moves[0], m.moves[1],
           m.moves[2], m.moves[3]);
    for (const Gen1Base &b : kBases) {
      if (b.species != m.species) continue;
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(0, b.hp, m.ivs[0], m.evs[0], m.level), m.stats[0]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(1, b.atk, m.ivs[1], m.evs[1], m.level), m.stats[1]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(2, b.def, m.ivs[2], m.evs[2], m.level), m.stats[2]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(3, b.spc, m.ivs[3], m.evs[3], m.level), m.stats[3]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(5, b.spe, m.ivs[5], m.evs[5], m.level), m.stats[5]);
    }
  }
  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  for (uint8_t bx = 0; bx < GEN1_BOX_COUNT; bx++) {
    TEST_ASSERT_TRUE(h.format->read_box(h, bx, box, name, sizeof(name)));
    bool any = false;
    for (auto &m : box) any |= m.species != 0;
    if (!any) continue;
    printf("  %s:", name);
    for (auto &m : box)
      if (m.species) printf(" #%u %s Nv %u", m.species, m.nick, m.level);
    printf("\n");
  }
}

void test_real_saves() {
  if (!getenv("CYDEX_TEST_SAVE_RED") && !getenv("CYDEX_TEST_SAVE_YELLOW"))
    TEST_IGNORE_MESSAGE("CYDEX_TEST_SAVE_RED / CYDEX_TEST_SAVE_YELLOW não definidos");
  check_real("CYDEX_TEST_SAVE_RED", SaveGame::RedBlue);
  check_real("CYDEX_TEST_SAVE_YELLOW", SaveGame::Yellow);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_species_table);
  RUN_TEST(test_text);
  RUN_TEST(test_stat_exp_and_formula);
  RUN_TEST(test_detect_and_open);
  RUN_TEST(test_summary);
  RUN_TEST(test_red_blue_by_starter);
  RUN_TEST(test_party_and_box);
  RUN_TEST(test_boxes_never_saved);
  RUN_TEST(test_hof_and_dex);
  RUN_TEST(test_real_saves);
  return UNITY_END();
}
