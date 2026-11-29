#pragma once

#include <cstdint>

#include "saves/SaveMon.h"

// Criatura do Gen8/Gen9 no formato de time (PK9 do Scarlet/Violet, PA9 do
// Legends: Z-A: os campos usados aqui ficam nos mesmos offsets), layout do
// PKHeX (PK9.cs, PokeCrypto.Decrypt8):
//   0x00 EC u32 (semente) · 0x06 checksum u16 (soma u16 de 0x08..0x147)
//   0x08 0x140 B cifrados: 4 blocos de 0x50 embaralhados por
//        ((EC >> 13) & 31) % 24, LCRNG como no Gen4 a partir do EC
//   0x148 0x10 B do time (nível e status), com outra passada do LCRNG,
//        também a partir do EC
// Em claro:
//   0x08 espécie (índice interno) · 0x0A item · 0x0C TID u16 · 0x0E SID u16
//   0x10 exp · 0x1C PID · 0x21 natureza dos status (a da menta) · 0x26 6 EVs
//   0x58 apelido (13 × u16) · 0x72 4 golpes · 0x7A 4 PP · 0x7E 4 PP ups
//   0x8A PS atual · 0x8C IV32 (bit 30 ovo) · 0xF8 treinador (13 × u16)
//   0x148 nível · 0x14A PS máx, Atq, Def, Vel, AtE, DfE
// Na caixa o jogo guarda o mesmo formato de time, então nível e status vêm
// prontos quando o jogo preencheu (0 = conta pelo species.bin).

constexpr int GEN9_PK_SIZE = 0x158;

// Decifra `raw` no lugar. false se o checksum não bater (vaga vazia) ou a
// espécie for 0 ou passar de 1025.
bool gen9_pk_decode(uint8_t *raw, SaveMon *out);

// Caminho inverso (testes): recebe em claro, recalcula o checksum e cifra.
void gen9_pk_encrypt(uint8_t *raw);

// UTF-16 LE → UTF-8; o que a fonte não tem vira "?". Para em 0.
void gen9_text_decode(const uint8_t *data, int chars, char *out, int out_size);
