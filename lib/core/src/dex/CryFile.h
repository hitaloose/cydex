#pragma once

#include <cstddef>
#include <cstdint>

// /cydex/cries.bin: o cry de cada espécie, tocado na Vitrine quando chega um
// aviso com som. FONTE DA VERDADE do formato (tools/build_sd.py grava igual).
//
// Áudio: PCM mono, 8 bits sem sinal (128 = silêncio), na taxa do cabeçalho.
// Cada cry tem tamanho próprio, então há um índice de registros fixos antes
// dos dados (seek em CRY_HEADER_SIZE + (n-1) * CRY_ENTRY_SIZE).
//
// Cabeçalho (16 B):
//   0  char[4] "CYCR"
//   4  u16     versão (CRY_FILE_VERSION)
//   6  u16     quantidade de espécies
//   8  u16     taxa de amostragem em Hz
//   10 u16     maior cry em bytes (o firmware empresta esse tanto de RAM)
//   12 4 B     reservado
// Entrada n (8 B): u32 offset a partir do começo do arquivo, u32 tamanho.
//   Tamanho 0 = espécie sem cry.

constexpr uint16_t CRY_FILE_VERSION = 1;
constexpr size_t CRY_HEADER_SIZE = 16;
constexpr size_t CRY_ENTRY_SIZE = 8;

inline size_t cry_entry_offset(uint16_t n) { return CRY_HEADER_SIZE + (size_t)(n - 1) * CRY_ENTRY_SIZE; }

struct CryFileHeader {
  uint16_t version;
  uint16_t count;
  uint16_t rate;
  uint16_t max_len;
};

struct CryEntry {
  uint32_t offset;
  uint32_t len;
};

// Valida magic, versão, taxa e tamanho máximo.
bool cry_header_decode(const uint8_t *data, CryFileHeader *out);
// Valida a entrada contra o arquivo: dados depois do índice, dentro do
// arquivo e no máximo max_len. len 0 decodifica (espécie sem cry).
bool cry_entry_decode(const uint8_t *data, const CryFileHeader &hdr, uint32_t file_size, CryEntry *out);
