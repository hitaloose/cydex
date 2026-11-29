#pragma once

#include <cstddef>
#include <cstdint>

#include "saves/SaveFormat.h"

// SwishCrypto (PKHeX: SwishCrypto, SCBlock, SCXorShift32), o formato dos
// saves do Switch feitos pela Game Freak (Scarlet/Violet, Legends: Z-A):
//   arquivo = blocos ^ pad estático de 127 B (cíclico) + SHA-256 (32 B)
//   bloco   = hash u32 (a chave) + tipo + dados; o que vem depois da chave
//             é cifrado com um xorshift32 semeado pela própria chave
// Não há índice: os blocos vêm um atrás do outro e, pra achar um, é preciso
// varrer. Tudo é lido aos pedaços, sem montar o arquivo na RAM. O SHA-256
// não é conferido: a cadeia de blocos tem de terminar exatamente antes
// dele, o que já recusa arquivo truncado ou de outro formato.

constexpr size_t SWISH_HASH_SIZE = 0x20;

// Um bloco achado: onde os dados começam (no arquivo), o tamanho e quantos
// bytes do fluxo do xorshift vêm antes deles (tipo, tamanho). skip = 0:
// bloco não achado.
struct SwishBlock {
  uint32_t data_at;
  uint32_t size;
  uint8_t skip;
};

// Varre o arquivo e preenche `out[i]` pra cada `keys[i]` achada (as outras
// ficam zeradas). `count` recebe o total de blocos. false se a cadeia não
// fechar com o fim do arquivo ou aparecer um tipo desconhecido. Usa o
// rascunho do `SaveReader` como janela de leitura (4 KB por vez).
bool swish_scan(const SaveReader &r, const uint32_t *keys, uint8_t n, SwishBlock *out, uint32_t *count);

// O 1º bloco parece um bloco? (barato, pro detect)
bool swish_looks_like(const SaveReader &r);

// Leitura sequencial dos dados de um bloco, já decifrados. Não usa o
// rascunho.
struct SwishCursor {
  const SaveReader *r;
  uint32_t key;
  SwishBlock block;
  uint32_t pos;  // próximo byte dos dados
  uint32_t state;
  uint8_t counter;
};

void swish_cursor_init(SwishCursor &c, const SaveReader &r, uint32_t key, const SwishBlock &b);
// Só avança o xorshift (sem ler o SD); pra trás, recomeça do início.
void swish_cursor_seek(SwishCursor &c, uint32_t at);
bool swish_cursor_read(SwishCursor &c, uint8_t *out, size_t len);
// Atalho: `len` bytes a partir de `at`.
bool swish_block_read(const SaveReader &r, uint32_t key, const SwishBlock &b, uint32_t at, uint8_t *out,
                      size_t len);

// Peças expostas pros testes (montar um save sintético).
uint32_t swish_xorshift_init(uint32_t key);
uint8_t swish_xorshift_next(uint32_t &state, uint8_t &counter);
uint8_t swish_pad(size_t file_offset);
