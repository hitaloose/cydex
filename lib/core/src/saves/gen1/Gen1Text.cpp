#include "Gen1Text.h"

#include <cstring>

namespace {

// 0xBA..0xD6: letras acentuadas das versões europeias.
const char *const kAccented[] = {
    "à", "è", "é", "ù", "À", "Á", "Ä", "Ö", "Ü", "ä", "ö", "ü", "È", "É", "Ì",
    "Í", "Ñ", "Ò", "Ó", "Ù", "Ú", "á", "ì", "í", "ñ", "ò", "ó", "ú", "º",
};

// Um código em texto; nullptr = sem caractere (termina). `buf` guarda as
// letras e números de um byte.
const char *const kLigatures[] = {"'d", "'l", "'m", "'r", "'s", "'t", "'v"};

const char *glyph(uint8_t b, char buf[2], bool gen2) {
  buf[1] = 0;
  if (gen2 && b >= 0xD0 && b <= 0xD6) return kLigatures[b - 0xD0];
  if (gen2 && b == 0xE4) return "+";
  if (b >= 0x80 && b <= 0x99) return buf[0] = (char)('A' + b - 0x80), buf;
  if (b >= 0xA0 && b <= 0xB9) return buf[0] = (char)('a' + b - 0xA0), buf;
  if (b >= 0xF6) return buf[0] = (char)('0' + b - 0xF6), buf;
  if (b >= 0xBA && b <= 0xD6) return kAccented[b - 0xBA];
  switch (b) {
    case 0x5D: return "TRAINER";  // OT das trocas do jogo
    case 0x70: return "Po";
    case 0x71: return "Ke";
    case 0x72: return "“";
    case 0x73: return "”";
    case 0x75: return "…";
    case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x7D: case 0x7E: return "?";  // moldura
    case 0x7F: return " ";
    case 0x9A: return "(";
    case 0x9B: return ")";
    case 0x9C: return ":";
    case 0x9D: return ";";
    case 0x9E: return "[";
    case 0x9F: return "]";
    case 0xDE: return "?";  // ←
    case 0xDF: case 0xE0: return "'";
    case 0xE1: return "PK";
    case 0xE2: return "MN";
    case 0xE3: return "-";
    case 0xE6: return "?";
    case 0xE7: return "!";
    case 0xE8: case 0xF2: return ".";
    case 0xE9: return "&";
    case 0xEA: return "é";
    case 0xEB: case 0xEC: case 0xED: case 0xEE: return "?";  // setas
    case 0xEF: return "\xE2\x99\x82";  // ♂
    case 0xF0: return "¥";
    case 0xF1: return "×";
    case 0xF3: return "/";
    case 0xF4: return ",";
    case 0xF5: return "\xE2\x99\x80";  // ♀
    default: return nullptr;
  }
}

}  // namespace

void gen1_text_decode(const uint8_t *data, size_t len, char *out, size_t out_size, bool gen2) {
  if (!out_size) return;
  size_t at = 0;
  char buf[2];
  for (size_t i = 0; i < len; i++) {
    const char *g = glyph(data[i], buf, gen2);
    if (!g) break;
    size_t n = strlen(g);
    if (at + n >= out_size) break;
    memcpy(out + at, g, n);
    at += n;
  }
  out[at] = 0;
}

void gen1_text_encode(const char *ascii, uint8_t *out, size_t len) {
  memset(out, 0x50, len);
  for (size_t i = 0; i + 1 < len && ascii[i]; i++) {
    char c = ascii[i];
    if (c >= 'A' && c <= 'Z') out[i] = (uint8_t)(0x80 + c - 'A');
    else if (c >= 'a' && c <= 'z') out[i] = (uint8_t)(0xA0 + c - 'a');
    else if (c >= '0' && c <= '9') out[i] = (uint8_t)(0xF6 + c - '0');
    else if (c == ' ') out[i] = 0x7F;
    else break;
  }
}
