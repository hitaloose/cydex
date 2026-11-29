#include <unity.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "dex/DexStatus.h"
#include "saves/SaveFormat.h"
#include "saves/gen9/Gen9Layout.h"
#include "saves/gen9/Gen9Pk9.h"
#include "saves/gen9/Gen9Save.h"
#include "saves/gen9/Gen9Species.h"
#include "saves/gen9/Swish.h"

void setUp() {}
void tearDown() {}

static uint8_t g_scratch[SAVE_SCRATCH_SIZE];
static int g_reads;

static bool mem_read(size_t off, uint8_t *out, size_t len, void *user) {
  auto *d = (std::vector<uint8_t> *)user;
  g_reads++;
  if (off + len > d->size()) return false;
  memcpy(out, d->data() + off, len);
  return true;
}
static SaveReader reader(std::vector<uint8_t> &d) { return SaveReader{d.size(), mem_read, &d, g_scratch}; }

static void put16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}
static void put32(uint8_t *p, uint32_t v) {
  for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i));
}
static void put_text(uint8_t *p, const char *s, int chars) {
  memset(p, 0, chars * 2);
  for (int i = 0; s[i] && i + 1 < chars; i++) put16(p + 2 * i, (uint8_t)s[i]);
}

// ---------- montador de arquivo SwishCrypto ----------

struct Blk {
  uint32_t key;
  uint8_t type;  // 4 objeto, 5 array de bytes, 10 u32, 17 double
  std::vector<uint8_t> data;
};

static std::vector<uint8_t> swish_file(std::vector<Blk> blocks) {
  std::sort(blocks.begin(), blocks.end(), [](const Blk &a, const Blk &b) { return a.key < b.key; });
  std::vector<uint8_t> f;
  for (const Blk &b : blocks) {
    uint8_t k[4];
    put32(k, b.key);
    f.insert(f.end(), k, k + 4);
    std::vector<uint8_t> body;
    body.push_back(b.type);
    if (b.type == 4 || b.type == 5) {
      uint8_t n[4];
      put32(n, (uint32_t)b.data.size());
      body.insert(body.end(), n, n + 4);
      if (b.type == 5) body.push_back(8);  // array de bytes
    }
    body.insert(body.end(), b.data.begin(), b.data.end());
    uint32_t st = swish_xorshift_init(b.key);
    uint8_t c = 0;
    for (uint8_t &x : body) x ^= swish_xorshift_next(st, c);
    f.insert(f.end(), body.begin(), body.end());
  }
  for (size_t i = 0; i < f.size(); i++) f[i] ^= swish_pad(i);
  f.resize(f.size() + SWISH_HASH_SIZE, 0x5A);  // SHA-256 (não conferido)
  return f;
}

// PK9 em claro num buffer de 0x158, já cifrado.
static void make_pk(uint8_t *raw, uint32_t ec, uint16_t national, const char *nick, uint8_t level, bool shiny = false) {
  memset(raw, 0, GEN9_PK_SIZE);
  put32(raw, ec);
  put16(raw + 0x08, gen9_species_internal(national));
  put16(raw + 0x0A, 1);  // Master Ball
  put16(raw + 0x0C, 4321);
  put16(raw + 0x0E, 37);
  put32(raw + 0x10, 125000);
  uint32_t pid = shiny ? ((uint32_t)(4321 ^ 37) << 16) : 0x12345678;
  put32(raw + 0x1C, pid);
  raw[0x20] = 3;
  raw[0x21] = 10;  // Tímida (menta): +Vel -Atq
  raw[0x26] = 252;  // EV de PS
  raw[0x29] = 4;    // EV de Vel (5º no jogo)
  put_text(raw + 0x58, nick, 13);
  put16(raw + 0x72, 851);  // golpe do Gen8
  raw[0x7A] = 10;
  raw[0x7E] = 3;
  put16(raw + 0x8A, 150);
  put32(raw + 0x8C, 31u | (20u << 15));  // IV PS 31, IV Vel (4º no jogo) 20
  put_text(raw + 0xF8, "Hitalo", 13);
  raw[0x148] = level;
  if (level) {
    for (int i = 0; i < 6; i++) put16(raw + 0x14A + 2 * i, (uint16_t)(150 + i));
  }
  gen9_pk_encrypt(raw);
}

struct Opts {
  bool za;
  bool kitakami = true;
};

static std::vector<uint8_t> make_save(Opts o) {
  const uint32_t party_stride = o.za ? GEN9_PK_SIZE + 0x88 : GEN9_PK_SIZE;
  const uint32_t box_stride = o.za ? GEN9_PK_SIZE + 0x40 : GEN9_PK_SIZE;
  std::vector<Blk> v;

  std::vector<uint8_t> my(0x78, 0);
  put16(&my[0], 4321);
  put16(&my[2], 37);
  my[4] = o.za ? GEN9_GAME_ZA : GEN9_GAME_VIOLET;
  my[5] = 1;
  put_text(&my[0x10], "Hitalo", 13);
  v.push_back({GEN9_KEY_MY_STATUS, 4, my});

  std::vector<uint8_t> party(6 * party_stride, 0);
  make_pk(&party[0], 0xCAFEBABE, 1000, "Gholdengo", 75);
  make_pk(&party[party_stride], 0x0BADF00D, 6, "Zard", 100, true);
  v.push_back({GEN9_KEY_PARTY, 4, party});

  std::vector<uint8_t> box((size_t)GEN9_BOX_COUNT * GEN9_BOX_SLOTS * box_stride, 0);
  make_pk(&box[2 * box_stride], 0x00C0FFEE, 906, "Sprigatito", 0);  // nível pela exp
  make_pk(&box[(31 * 30 + 29) * box_stride], 0x00001234, 1025, "Pecharunt", 88);  // a última vaga
  v.push_back({GEN9_KEY_BOX, 4, box});

  std::vector<uint8_t> names(GEN9_BOX_COUNT * GEN9_BOX_NAME_SIZE + 34, 0);
  put_text(&names[0], "Time A", 17);
  v.push_back({GEN9_KEY_BOX_LAYOUT, 5, names});

  std::vector<uint8_t> money(4);
  put32(&money[0], 2443416);
  v.push_back({GEN9_KEY_MONEY, 10, money});

  if (o.za) {
    double sec = 3 * 3600 + 25 * 60 + 7.5;
    std::vector<uint8_t> t(8);
    memcpy(&t[0], &sec, 8);
    v.push_back({GEN9_KEY_PLAYED_SECONDS_ZA, 17, t});
  } else {
    std::vector<uint8_t> t(12, 0);
    put32(&t[0], 3);
    put32(&t[4], 25);
    put32(&t[8], 7);
    v.push_back({GEN9_KEY_PLAY_TIME_SV, 4, t});
  }

  // Dex: capturados 1, 906 e 1000; vistos também 25 e 1025.
  uint32_t es = o.za ? 0x84 : 0x20;
  std::vector<uint8_t> dex(1100 * es, 0);
  for (int n : {1, 25, 906, 1000, 1025}) {
    uint8_t *e = &dex[gen9_species_internal((uint16_t)n) * es];
    bool caught = n == 1 || n == 906 || n == 1000;
    put32(e, caught ? 1 : 0);
    put32(e + 4, 1);
  }
  if (o.za) {
    v.push_back({GEN9_KEY_DEX_ZA, 4, dex});
  } else {
    v.push_back({GEN9_KEY_DEX_PALDEA, 4, std::vector<uint8_t>(0x18 * 1100, 0)});
    v.push_back({GEN9_KEY_DEX_KITAKAMI, 4, o.kitakami ? dex : std::vector<uint8_t>()});
  }
  v.push_back({0x00000001, 1, {}});  // booleano: só tipo
  v.push_back({0x7FFFFFF0, 4, std::vector<uint8_t>(0x100000, 0x33)});  // o resto do save
  return swish_file(v);
}

// ---------- peças ----------

void test_species_table() {
  TEST_ASSERT_EQUAL_UINT16(906, gen9_species_national(906));
  TEST_ASSERT_EQUAL_UINT16(916, gen9_species_national(916));
  for (uint16_t n = 1; n <= 1025; n++) TEST_ASSERT_EQUAL_UINT16(n, gen9_species_national(gen9_species_internal(n)));
  TEST_ASSERT_EQUAL_UINT16(982, gen9_species_national(917));  // o 1º desalinhado (+65)
}

void test_pk_roundtrip() {
  uint8_t raw[GEN9_PK_SIZE];
  make_pk(raw, 0xCAFEBABE, 1000, "Gholdengo", 75);
  SaveMon m;
  TEST_ASSERT_TRUE(gen9_pk_decode(raw, &m));
  TEST_ASSERT_EQUAL_UINT16(1000, m.species);
  TEST_ASSERT_EQUAL_STRING("Gholdengo", m.nick);
  TEST_ASSERT_EQUAL_STRING("Hitalo", m.ot);
  TEST_ASSERT_EQUAL_UINT16(1, m.item);
  TEST_ASSERT_EQUAL_UINT16(4321, m.tid);
  TEST_ASSERT_EQUAL_UINT8(10, m.nature);
  TEST_ASSERT_EQUAL_UINT8(75, m.level);
  TEST_ASSERT_EQUAL_UINT16(150, m.hp);
  TEST_ASSERT_EQUAL_UINT16(150, m.stats[0]);
  TEST_ASSERT_EQUAL_UINT16(153, m.stats[5]);  // Vel (4º no jogo) vai pro fim
  TEST_ASSERT_EQUAL_UINT16(154, m.stats[3]);  // AtE
  TEST_ASSERT_EQUAL_UINT8(31, m.ivs[0]);
  TEST_ASSERT_EQUAL_UINT8(20, m.ivs[5]);
  TEST_ASSERT_EQUAL_UINT8(252, m.evs[0]);
  TEST_ASSERT_EQUAL_UINT8(4, m.evs[5]);
  TEST_ASSERT_EQUAL_UINT16(851, m.moves[0]);
  TEST_ASSERT_EQUAL_UINT8(3, m.pp_ups[0]);
  TEST_ASSERT_EQUAL_UINT8(0, m.gen);
  TEST_ASSERT_FALSE(m.shiny);
  TEST_ASSERT_FALSE(m.egg);
  make_pk(raw, 0x0BADF00D, 6, "Zard", 100, true);
  TEST_ASSERT_TRUE(gen9_pk_decode(raw, &m));
  TEST_ASSERT_TRUE(m.shiny);
  memset(raw, 0, sizeof(raw));
  TEST_ASSERT_FALSE(gen9_pk_decode(raw, &m));
}

void test_text_without_glyph() {
  uint8_t b[8];
  put16(b, 'A');
  put16(b + 2, 0x30A2);  // ア: sem glifo
  put16(b + 4, 0xE9);    // é
  put16(b + 6, 0);
  char out[16];
  gen9_text_decode(b, 4, out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("A?\xC3\xA9", out);
}

// ---------- save ----------

static void check_summary(Opts o) {
  auto d = make_save(o);
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  TEST_ASSERT_EQUAL_STRING("gen9", h.format->name);
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL((int)(o.za ? SaveGame::LegendsZA : SaveGame::Violet), (int)s.game);
  TEST_ASSERT_EQUAL_STRING("Hitalo", s.name);
  TEST_ASSERT_EQUAL_UINT16(4321, s.tid);
  TEST_ASSERT_EQUAL_UINT8(1, s.gender);
  TEST_ASSERT_EQUAL_UINT32(2443416, s.money);
  TEST_ASSERT_EQUAL_UINT16(3, s.hours);
  TEST_ASSERT_EQUAL_UINT8(25, s.minutes);
  TEST_ASSERT_EQUAL_UINT8(7, s.seconds);
  TEST_ASSERT_EQUAL_UINT8(0, s.badge_total);
  TEST_ASSERT_EQUAL_UINT16(1025, s.dex_total);
  TEST_ASSERT_EQUAL_UINT16(3, s.caught);
  TEST_ASSERT_EQUAL_UINT16(5, s.seen);
  TEST_ASSERT_EQUAL_UINT8(2, s.party_count);
  TEST_ASSERT_EQUAL_UINT16(1000, s.party[0].species);
  TEST_ASSERT_EQUAL_UINT8(SAVE_MON_SHINY, s.party[1].flags);
  TEST_ASSERT_EQUAL_UINT8(32, s.box_total);
  TEST_ASSERT_EQUAL_UINT16(2, s.box_count);
  TEST_ASSERT_EQUAL_UINT16(1, s.shiny_count);
  TEST_ASSERT_EQUAL_UINT8(SAVE_WHERE_PARTY, s.where_of(1000));
  TEST_ASSERT_EQUAL_UINT8(1, s.where_of(906));
  TEST_ASSERT_EQUAL_UINT8(32, s.where_of(1025));
  TEST_ASSERT_EQUAL_UINT8(0, s.hof_count);

  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  TEST_ASSERT_EQUAL_STRING("Time A", name);
  TEST_ASSERT_EQUAL_UINT16(906, box[2].species);
  TEST_ASSERT_EQUAL_UINT8(0, box[2].level);
  TEST_ASSERT_EQUAL_UINT32(125000, box[2].exp);
  TEST_ASSERT_TRUE(h.format->read_box(h, 31, box, name, sizeof(name)));
  TEST_ASSERT_EQUAL_STRING("Box 32", name);
  TEST_ASSERT_EQUAL_UINT16(1025, box[29].species);
  TEST_ASSERT_EQUAL_UINT8(88, box[29].level);
  TEST_ASSERT_FALSE(h.format->read_box(h, 32, box, name, sizeof(name)));

  SaveMon party[6];
  TEST_ASSERT_EQUAL_UINT8(2, h.format->read_party(h, party));
  TEST_ASSERT_EQUAL_STRING("Zard", party[1].nick);
  TEST_ASSERT_EQUAL_UINT8(0, h.format->read_hof_team(h, 0, party));

  DexStatus dex{};
  TEST_ASSERT_EQUAL_STRING("gen9", save_merge_dex(r, dex));
  TEST_ASSERT_TRUE(dex.is_caught(1000));
  TEST_ASSERT_TRUE(dex.is_seen(1025));
  TEST_ASSERT_FALSE(dex.is_caught(1025));
}

void test_sv_summary() { check_summary(Opts{false}); }
void test_za_summary() { check_summary(Opts{true}); }

void test_sv_old_paldea_dex() {
  auto d = make_save(Opts{false, false});  // Kitakami vazio: dex do Paldea (toda zerada aqui)
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_TRUE(save_open(r, &h));
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  TEST_ASSERT_EQUAL_UINT16(0, s.seen);
}

void test_second_open_skips_scan() {
  auto d = make_save(Opts{true});
  d[d.size() - SWISH_HASH_SIZE] ^= 0x77;  // outro "SHA" pra não reaproveitar o do teste do Z-A
  SaveReader r = reader(d);
  SaveHandle h;
  g_reads = 0;
  TEST_ASSERT_TRUE(save_open(r, &h));
  int first = g_reads;
  g_reads = 0;
  TEST_ASSERT_TRUE(save_open(r, &h));
  TEST_ASSERT_TRUE(first > g_reads);
  TEST_ASSERT_TRUE(g_reads <= 3);  // o detect (2x) e o fim do arquivo (o SHA-256 é a chave)
}

void test_rejects() {
  auto d = make_save(Opts{false});
  d.resize(d.size() - 100);  // cadeia não fecha
  SaveReader r = reader(d);
  SaveHandle h;
  TEST_ASSERT_FALSE(save_open(r, &h));
  std::vector<uint8_t> zeros(0x200000, 0);
  SaveReader rz = reader(zeros);
  TEST_ASSERT_FALSE(save_open(rz, &h));
}

// ---------- saves reais (opcional) ----------
// CYDEX_TEST_SAVE_SV / CYDEX_TEST_SAVE_ZA=<arquivo main>.

static void check_real(const char *env) {
  const char *path = getenv(env);
  if (!path || !*path) {
    printf("\n%s não definido\n", env);
    return;
  }
  FILE *f = fopen(path, "rb");
  TEST_ASSERT_NOT_NULL_MESSAGE(f, "não abriu o save");
  std::vector<uint8_t> d;
  uint8_t buf[65536];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) d.insert(d.end(), buf, buf + n);
  fclose(f);
  SaveReader r = reader(d);
  SaveHandle h;
  g_reads = 0;
  TEST_ASSERT_TRUE(save_open(r, &h));
  printf("\n%s: varredura com %d leituras\n", env, g_reads);
  SaveSummary s;
  TEST_ASSERT_TRUE(h.format->summarize(h, s));
  printf("%s (jogo %u) TID %u · %uh%02u · $%u · dex %u/%u vistos %u · caixas %u · brilhantes %u\n", s.name,
         (unsigned)s.game, s.tid, s.hours, s.minutes, (unsigned)s.money, s.caught, s.dex_total, s.seen, s.box_count,
         s.shiny_count);
  SaveMon party[6];
  uint8_t pc = h.format->read_party(h, party);
  TEST_ASSERT_EQUAL_UINT8(pc, s.party_count);
  for (uint8_t i = 0; i < pc; i++)
    printf("  time %u: #%u %s Nv %u PS %u/%u item %u golpes %u %u %u %u%s\n", i, party[i].species, party[i].nick,
           party[i].level, party[i].hp, party[i].stats[0], party[i].item, party[i].moves[0], party[i].moves[1],
           party[i].moves[2], party[i].moves[3], party[i].shiny ? " ★" : "");
  SaveMon box[SAVE_BOX_SLOTS];
  char name[24];
  TEST_ASSERT_TRUE(h.format->read_box(h, 0, box, name, sizeof(name)));
  printf("  %s:", name);
  for (auto &m : box)
    if (m.species) printf(" #%u %s Nv %u", m.species, m.nick, m.level);
  printf("\n");
}

void test_real_saves() {
  if (!getenv("CYDEX_TEST_SAVE_SV") && !getenv("CYDEX_TEST_SAVE_ZA"))
    TEST_IGNORE_MESSAGE("CYDEX_TEST_SAVE_SV / CYDEX_TEST_SAVE_ZA não definidos");
  check_real("CYDEX_TEST_SAVE_SV");
  check_real("CYDEX_TEST_SAVE_ZA");
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_species_table);
  RUN_TEST(test_pk_roundtrip);
  RUN_TEST(test_text_without_glyph);
  RUN_TEST(test_sv_summary);
  RUN_TEST(test_za_summary);
  RUN_TEST(test_sv_old_paldea_dex);
  RUN_TEST(test_second_open_skips_scan);
  RUN_TEST(test_rejects);
  RUN_TEST(test_real_saves);
  return UNITY_END();
}
