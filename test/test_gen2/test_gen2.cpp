#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "dex/DexStatus.h"
#include "logic/MonStats.h"
#include "saves/SaveFormat.h"
#include "saves/gen1/Gen1Layout.h"
#include "saves/gen1/Gen1Text.h"
#include "saves/gen2/Gen2Layout.h"
#include "saves/gen2/Gen2Pk2.h"
#include "saves/gen2/Gen2Save.h"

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

static void set_list(uint8_t *list, uint8_t cap, std::initializer_list<uint8_t> species) {
  memset(list + 1, 0, cap + 1);
  list[0] = (uint8_t)species.size();
  int k = 1;
  for (uint8_t s : species) list[k++] = s;
  list[k] = 0xFF;
}

// `dvs`: Atq/Def/Vel/Esp em 16 bits (0xAAAA = brilhante).
static void put_mon(uint8_t *list, uint8_t cap, bool party, uint8_t i, uint8_t species, uint8_t level,
                    const char *nick, uint16_t dvs = 0xF8C3, uint8_t item = 0) {
  int size = party ? GEN2_PK2_PARTY_SIZE : GEN2_PK2_STORED_SIZE;
  uint8_t *m = list + gen1_list_mons(cap) + i * size;
  memset(m, 0, size);
  m[0x00] = species;
  m[0x01] = item;
  m[0x02] = 33;  // Investida
  be16(m + 0x06, 15472);
  m[0x0A] = 200;
  be16(m + 0x0B, 400);  // stat exp de PS: 20 / 4 = 5
  be16(m + 0x15, dvs);
  m[0x17] = 0x40 | 35;  // 35 PP, 1 PP up
  m[0x1F] = level;
  if (party) {
    be16(m + 0x22, 14);
    be16(m + 0x24, 24);
    be16(m + 0x26, 13);
    be16(m + 0x28, 12);
    be16(m + 0x2A, 15);
    be16(m + 0x2C, 14);
    be16(m + 0x2E, 13);
  }
  gen1_text_encode("HITALO", list + gen1_list_ots(cap, size) + i * 11, 11);
  gen1_text_encode(nick, list + gen1_list_nicks(cap, size) + i * 11, 11);
}

static void fix_checksum(std::vector<uint8_t> &d, const Gen2Layout &L) {
  uint16_t sum = 0;
  for (size_t i = GEN2_TID; i <= L.checksum_end; i++) sum = (uint16_t)(sum + d[i]);
  d[L.checksum] = (uint8_t)sum;
  d[L.checksum + 1] = (uint8_t)(sum >> 8);
}

static void hof_team(uint8_t *t, uint8_t win, std::initializer_list<uint8_t> species, uint8_t level) {
  memset(t, 0, GEN2_HOF_TEAM_SIZE);
  t[0] = win;
  int i = 0;
  for (uint8_t s : species) {
    uint8_t *m = t + 1 + i * GEN2_HOF_MON_SIZE;
    m[0] = s;
    be16(m + 1, 15472);
    be16(m + 3, (uint16_t)(0x1234 + i));
    m[5] = level;
    gen1_text_encode("HOF", m + 6, 10);
    i++;
  }
  t[1 + i * GEN2_HOF_MON_SIZE] = 0xFF;
}

// Save sintético: Cyndaquil e um ovo de Togepi no time; caixa 1 com um
// Gyarados brilhante; caixa 14 com Celebi; 2 times no Hall.
static std::vector<uint8_t> make_save(const Gen2Layout &L, size_t size = GEN2_SAVE_SIZE) {
  std::vector<uint8_t> d(size, 0);
  d[GEN2_CHECK_VALUE_1_AT] = GEN2_CHECK_VALUE_1;
  d[L.checksum + 2] = GEN2_CHECK_VALUE_2;
  be16(&d[GEN2_TID], 15472);
  gen1_text_encode("HITALO", &d[GEN2_TRAINER_NAME], 11);
  d[L.money] = 0x00;
  d[L.money + 1] = 0x0B;
  d[L.money + 2] = 0xB8;  // 3000
  d[L.badges] = 0xFF;     // Johto inteira
  d[L.badges + 1] = 0x01;  // 1ª de Kanto
  be16(&d[L.play_time], 300);
  d[L.play_time + 2] = 12;
  d[L.play_time + 3] = 59;
  if (L.gender) d[L.gender] = 1;
  for (int n : {155, 175, 251}) set_bit(&d[L.dex_caught], n);
  for (int n : {1, 155, 175, 251, 130}) set_bit(&d[L.dex_seen], n);
  for (int b = 0; b < GEN2_BOX_COUNT; b++) gen1_text_encode(b == 0 ? "BOX1" : "Fim", &d[L.box_names + b * 9], 9);

  uint8_t *party = &d[L.party];
  set_list(party, 6, {155, GEN2_EGG});
  put_mon(party, 6, true, 0, 155, 7, "ZEITONA", 0x7F6F, 173);
  put_mon(party, 6, true, 1, 175, 5, "EGG");
  set_list(&d[L.current_box], GEN2_BOX_SLOTS, {});  // a cópia do banco 1 não é lida
  for (uint8_t b = 0; b < GEN2_BOX_COUNT; b++) set_list(&d[gen2_box_offset(b)], GEN2_BOX_SLOTS, {});
  uint8_t *box1 = &d[gen2_box_offset(0)];
  set_list(box1, GEN2_BOX_SLOTS, {130});
  put_mon(box1, GEN2_BOX_SLOTS, false, 0, 130, 30, "RED", 0xAAAA);
  uint8_t *box14 = &d[gen2_box_offset(13)];
  set_list(box14, GEN2_BOX_SLOTS, {251});
  put_mon(box14, GEN2_BOX_SLOTS, false, 0, 251, 30, "CELEBI");

  hof_team(&d[L.hof], 2, {155, 175}, 50);                         // slot 0: o mais novo
  hof_team(&d[L.hof + GEN2_HOF_TEAM_SIZE], 1, {1, 2, 3, 4, 5, 6}, 40);  // slot 1: o 1º
  fix_checksum(d, L);
  return d;
}

// ---------- peças ----------

void test_text_ligatures() {
  const uint8_t b[] = {0x8A, 0xD4, 0x7F, 0x92, 0xE4, 0x50};  // "K's S+"
  char out[16];
  gen1_text_decode(b, sizeof(b), out, sizeof(out), true);
  TEST_ASSERT_EQUAL_STRING("K's S+", out);
  gen1_text_decode(b, sizeof(b), out, sizeof(out), false);  // no Gen1, 0xD4 = ó
  TEST_ASSERT_EQUAL_STRING("K\xC3\xB3 S", out);
}

void test_shiny_rule() {
  TEST_ASSERT_TRUE(gen2_is_shiny(10, 10, 10, 10));
  TEST_ASSERT_TRUE(gen2_is_shiny(15, 10, 10, 10));
  TEST_ASSERT_FALSE(gen2_is_shiny(1, 10, 10, 10));
  TEST_ASSERT_FALSE(gen2_is_shiny(10, 10, 9, 10));
}

// ---------- save ----------

void test_detect_both_layouts() {
  for (const Gen2Layout *L : {&GEN2_LAYOUT_GS, &GEN2_LAYOUT_CRYSTAL}) {
    auto d = make_save(*L);
    SaveReader r = reader(d);
    SaveHandle h;
    TEST_ASSERT_TRUE(save_open(r, &h));
    TEST_ASSERT_EQUAL_STRING("gen2", h.format->name);
    SaveSummary s;
    TEST_ASSERT_TRUE(h.format->summarize(h, s));
    TEST_ASSERT_EQUAL((int)L->game, (int)s.game);
  }
}

void test_rejects() {
  auto d = make_save(GEN2_LAYOUT_CRYSTAL);
  SaveReader r = reader(d);
  SaveHandle h;
  d[GEN2_TRAINER_NAME] ^= 1;  // checksum errado
  TEST_ASSERT_FALSE(save_open(r, &h));
  std::vector<uint8_t> blank(GEN2_SAVE_SIZE, 0xFF);
  SaveReader rb = reader(blank);
  TEST_ASSERT_FALSE(GEN2_SAVE_FORMAT.detect(rb));
  std::vector<uint8_t> big(0x10000, 0);  // japonês: fora
  SaveReader rj = reader(big);
  TEST_ASSERT_FALSE(GEN2_SAVE_FORMAT.detect(rj));
}

void test_rtc_footer_accepted() {
  auto d = make_save(GEN2_LAYOUT_GS, GEN2_SAVE_SIZE + 0x2C);
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  TEST_ASSERT_EQUAL_STRING("gen2", h.format->name);
}

void test_summary() {
  auto d = make_save(GEN2_LAYOUT_CRYSTAL);
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL_STRING("HITALO", s.name);
  TEST_ASSERT_EQUAL_UINT16(15472, s.tid);
  TEST_ASSERT_EQUAL_UINT32(3000, s.money);
  TEST_ASSERT_EQUAL_UINT8(1, s.gender);
  TEST_ASSERT_EQUAL_HEX16(0x01FF, s.badges);
  TEST_ASSERT_EQUAL_UINT8(16, s.badge_total);
  TEST_ASSERT_EQUAL_UINT16(300, s.hours);
  TEST_ASSERT_EQUAL_UINT8(12, s.minutes);
  TEST_ASSERT_EQUAL_UINT16(251, s.dex_total);
  TEST_ASSERT_EQUAL_UINT16(3, s.caught);
  TEST_ASSERT_EQUAL_UINT16(5, s.seen);
  TEST_ASSERT_EQUAL_UINT8(2, s.party_count);
  TEST_ASSERT_EQUAL_UINT8(SAVE_MON_EGG, s.party[1].flags);
  TEST_ASSERT_EQUAL_UINT8(14, s.box_total);
  TEST_ASSERT_EQUAL_UINT16(2, s.box_count);
  TEST_ASSERT_EQUAL_UINT16(1, s.shiny_count);
  TEST_ASSERT_EQUAL_UINT8(SAVE_WHERE_PARTY, s.where_of(155));
  TEST_ASSERT_EQUAL_UINT8(SAVE_WHERE_NONE, s.where_of(175));  // ovo não conta
  TEST_ASSERT_EQUAL_UINT8(1, s.where_of(130));
  TEST_ASSERT_EQUAL_UINT8(14, s.where_of(251));
  TEST_ASSERT_EQUAL_UINT8(2, s.hof_count);
  TEST_ASSERT_NOT_EQUAL(s.hof_hash[0], s.hof_hash[1]);

  auto g = make_save(GEN2_LAYOUT_GS);
  SaveReader rg = reader(g);
  TEST_ASSERT_TRUE(save_open(rg, &h));
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL_UINT8(0, s.gender);  // G/S não guarda
}

void test_party_box_and_hof() {
  auto d = make_save(GEN2_LAYOUT_GS);
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveMon party[6];
  TEST_ASSERT_EQUAL_UINT8(2, h.format->read_party(h, party));
  const SaveMon &p = party[0];
  TEST_ASSERT_EQUAL_UINT16(155, p.species);
  TEST_ASSERT_EQUAL_UINT8(2, p.gen);
  TEST_ASSERT_EQUAL_STRING("ZEITONA", p.nick);
  TEST_ASSERT_EQUAL_STRING("HITALO", p.ot);
  TEST_ASSERT_EQUAL_UINT16(173, p.item);
  TEST_ASSERT_EQUAL_UINT8(7, p.level);
  TEST_ASSERT_EQUAL_UINT16(14, p.hp);
  TEST_ASSERT_EQUAL_UINT16(24, p.stats[0]);
  TEST_ASSERT_EQUAL_UINT16(14, p.stats[3]);  // AtE
  TEST_ASSERT_EQUAL_UINT16(13, p.stats[4]);  // DfE
  TEST_ASSERT_EQUAL_UINT16(15, p.stats[5]);  // Vel
  TEST_ASSERT_EQUAL_UINT8(35, p.pp[0]);
  TEST_ASSERT_EQUAL_UINT8(1, p.pp_ups[0]);
  TEST_ASSERT_EQUAL_UINT8(5, p.evs[0]);
  TEST_ASSERT_FALSE(p.shiny);
  TEST_ASSERT_TRUE(party[1].egg);
  TEST_ASSERT_EQUAL_UINT16(175, party[1].species);

  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  TEST_ASSERT_EQUAL_STRING("BOX1", name);
  TEST_ASSERT_EQUAL_UINT16(130, box[0].species);
  TEST_ASSERT_TRUE(box[0].shiny);
  TEST_ASSERT_EQUAL_UINT8(30, box[0].level);
  TEST_ASSERT_EQUAL_UINT16(0, box[0].stats[0]);
  TEST_ASSERT_TRUE(h.format->read_box(h, 13, box, name, sizeof(name)));
  TEST_ASSERT_EQUAL_STRING("Fim", name);
  TEST_ASSERT_EQUAL_UINT16(251, box[0].species);
  TEST_ASSERT_FALSE(h.format->read_box(h, 14, box, name, sizeof(name)));

  // Gyarados (base 95/125/79/60/100/81), DVs Atq 10 Def 10 Vel 10 Esp 10 (PS 0).
  const uint8_t base[6] = {95, 125, 79, 60, 100, 81};
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  mon_fill_stats(box[0], base, GrowthRate::Slow);
  TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(0, 95, 0, 5, 30), box[0].stats[0]);
  TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(3, 60, 10, 0, 30), box[0].stats[3]);
  TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(4, 100, 10, 0, 30), box[0].stats[4]);

  SaveMon team[6];
  TEST_ASSERT_EQUAL_UINT8(6, h.format->read_hof_team(h, 0, team));  // o mais antigo: slot 1
  TEST_ASSERT_EQUAL_UINT16(1, team[0].species);
  TEST_ASSERT_EQUAL_UINT8(40, team[0].level);
  TEST_ASSERT_EQUAL_STRING("HOF", team[0].nick);
  TEST_ASSERT_EQUAL_UINT8(2, h.format->read_hof_team(h, 1, team));
  TEST_ASSERT_EQUAL_UINT16(155, team[0].species);
  TEST_ASSERT_EQUAL_UINT8(0, h.format->read_hof_team(h, 2, team));

  DexStatus dex{};
  TEST_ASSERT_EQUAL_STRING("gen2", save_merge_dex(r, dex));
  TEST_ASSERT_TRUE(dex.is_caught(251));
  TEST_ASSERT_TRUE(dex.is_seen(130));
  TEST_ASSERT_FALSE(dex.is_caught(130));
}

void test_gen1_save_not_gen2() {
  std::vector<uint8_t> d(GEN1_SAVE_SIZE, 0);
  set_list(&d[GEN1_PARTY], 6, {});
  set_list(&d[GEN1_BOX_CURRENT_DATA], GEN1_BOX_SLOTS, {});
  uint8_t sum = 0;
  for (size_t i = GEN1_TRAINER_NAME; i < GEN1_CHECKSUM; i++) sum = (uint8_t)(sum + d[i]);
  d[GEN1_CHECKSUM] = (uint8_t)~sum;
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_FALSE(GEN2_SAVE_FORMAT.detect(r));
  TEST_ASSERT_TRUE(save_open(r, &h));
  TEST_ASSERT_EQUAL_STRING("gen1", h.format->name);
}

// ---------- saves reais (opcional) ----------
// CYDEX_TEST_SAVE_SILVER / CYDEX_TEST_SAVE_CRYSTAL=<caminho>.

struct Gen2Base {
  uint16_t species;
  uint8_t hp, atk, def, spe, spa, spd;
};
static const Gen2Base kBases[] = {
    {155, 39, 52, 43, 65, 60, 50}, {152, 45, 49, 65, 45, 49, 65}, {158, 50, 65, 64, 43, 44, 48},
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
  TEST_ASSERT_EQUAL_STRING("gen2", h.format->name);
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
    printf("  time %u: #%u %s Nv %u PS %u/%u Atq %u Def %u AtE %u DfE %u Vel %u item %u%s\n", i, m.species, m.nick,
           m.level, m.hp, m.stats[0], m.stats[1], m.stats[2], m.stats[3], m.stats[4], m.stats[5], m.item,
           m.shiny ? " ★" : "");
    for (const Gen2Base &b : kBases) {
      if (b.species != m.species) continue;
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(0, b.hp, m.ivs[0], m.evs[0], m.level), m.stats[0]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(1, b.atk, m.ivs[1], m.evs[1], m.level), m.stats[1]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(3, b.spa, m.ivs[3], m.evs[3], m.level), m.stats[3]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(4, b.spd, m.ivs[4], m.evs[4], m.level), m.stats[4]);
      TEST_ASSERT_EQUAL_UINT16(mon_stat_gb(5, b.spe, m.ivs[5], m.evs[5], m.level), m.stats[5]);
    }
  }
  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  printf("  caixa 1 = \"%s\"\n", name);
}

void test_real_saves() {
  if (!getenv("CYDEX_TEST_SAVE_SILVER") && !getenv("CYDEX_TEST_SAVE_CRYSTAL"))
    TEST_IGNORE_MESSAGE("CYDEX_TEST_SAVE_SILVER / CYDEX_TEST_SAVE_CRYSTAL não definidos");
  check_real("CYDEX_TEST_SAVE_SILVER", SaveGame::GoldSilver);
  check_real("CYDEX_TEST_SAVE_CRYSTAL", SaveGame::Crystal);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_text_ligatures);
  RUN_TEST(test_shiny_rule);
  RUN_TEST(test_detect_both_layouts);
  RUN_TEST(test_rejects);
  RUN_TEST(test_rtc_footer_accepted);
  RUN_TEST(test_summary);
  RUN_TEST(test_party_box_and_hof);
  RUN_TEST(test_gen1_save_not_gen2);
  RUN_TEST(test_real_saves);
  return UNITY_END();
}
