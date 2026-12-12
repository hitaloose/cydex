#include "CryLoader.h"

#include "Settings.h"
#include "SpriteLoader.h"
#include "dex/CryFile.h"
#include "hal/sd.h"
#include "hal/speaker.h"
#include "paths.h"
#include "util/log.h"

static const char *TAG = "cry";

// Cabeçalho lido uma vez, quando dá certo. Sem o arquivo (SD antigo), confere
// de novo no próximo aviso: um exists por aviso não pesa, e o cartão pode
// ter ganho o cries.bin.
static bool s_ok = false;
static CryFileHeader s_hdr;
static size_t s_size = 0;

bool cry_load(uint16_t n, uint8_t **out_buf, uint32_t *out_len, uint16_t *out_rate) {
  if (!s_ok && !sd_exists(CRIES_PATH)) return false;
  if (!sd_open_read(CRIES_PATH, &s_size)) return false;
  if (!s_ok) {
    uint8_t h[CRY_HEADER_SIZE];
    s_ok = sd_read_at(0, h, sizeof(h)) && cry_header_decode(h, &s_hdr) &&
           s_size >= cry_entry_offset(s_hdr.count + 1);
    if (!s_ok) {
      LOG_E(TAG, "%s: cabeçalho inválido ou arquivo truncado", CRIES_PATH);
      return false;
    }
  }
  if (n < 1 || n > s_hdr.count) return false;

  uint8_t e[CRY_ENTRY_SIZE];
  CryEntry entry;
  if (!sd_read_at(cry_entry_offset(n), e, sizeof(e)) ||
      !cry_entry_decode(e, s_hdr, (uint32_t)s_size, &entry) || entry.len == 0)
    return false;

  uint8_t *buf = (uint8_t *)sprite_arena_borrow(entry.len);
  if (!buf) {
    LOG_E(TAG, "sem memória para o cry #%u (%u B)", n, (unsigned)entry.len);
    return false;
  }
  if (!sd_read_at(entry.offset, buf, entry.len)) {
    sprite_arena_return(buf);
    return false;
  }
  *out_buf = buf;
  *out_len = entry.len;
  *out_rate = s_hdr.rate;
  return true;
}

void cry_free(const uint8_t *buf) { sprite_arena_return((void *)buf); }

bool cry_play(uint16_t n) {
  if (!n || !settings().volume || speaker_pcm_busy()) return false;
  uint8_t *buf;
  uint32_t len;
  uint16_t rate;
  if (!cry_load(n, &buf, &len, &rate)) return false;
  if (speaker_play_pcm(buf, len, rate, cry_free)) return true;
  cry_free(buf);
  return false;
}
