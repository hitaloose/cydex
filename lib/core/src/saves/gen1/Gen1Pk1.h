#pragma once

#include <cstdint>

#include "saves/SaveMon.h"

// Criatura do Gen1 (PK1), layout do PKHeX (PK1.cs), tudo big-endian e sem
// cifra:
//   0x00 espécie (índice interno) · 0x01 PS atual u16 · 0x03 nível (caixa)
//   0x05 tipos · 0x07 taxa de captura · 0x08 4 golpes · 0x0C TID u16
//   0x0E exp u24 · 0x11 5 × stat exp u16 (PS, Atq, Def, Vel, Esp)
//   0x1B DVs u16 (Atq, Def, Vel, Esp: 4 bits cada) · 0x1D 4 PP (bits 6–7 = PP ups)
// O de 44 B (time) acrescenta 0x21 nível e 0x22 5 × u16 (PS máx, Atq, Def,
// Vel, Esp). Apelido e treinador ficam fora, nas listas (11 B cada).
//
// No SaveMon: gen = 1, sem natureza, item nem PID. Especial vai pra AtE e
// DfE. `ivs` = DVs (0..15; o de PS sai do bit baixo dos outros) e `evs` =
// min(255, ceil(sqrt(stat exp))) / 4 (0..63), o que entra na conta do status.

constexpr int GEN1_PK1_STORED_SIZE = 33;
constexpr int GEN1_PK1_PARTY_SIZE = 44;
constexpr int GEN1_NAME_SIZE = 11;

// false se a espécie não existir (vaga vazia, MissingNo).
bool gen1_pk1_decode(const uint8_t *raw, bool party, const uint8_t *nick, const uint8_t *ot, SaveMon *out);

// min(255, ceil(sqrt(v))) / 4: a parte da stat exp no status do Gen1/Gen2
// (o jogo limita a raiz a 255, então o máximo é 63).
uint8_t gen1_stat_exp_term(uint16_t v);
