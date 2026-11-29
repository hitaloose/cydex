#pragma once

#include <cstdint>

#include "saves/SaveMon.h"

// Criatura do Gen2 (PK2), layout do PKHeX (PK2.cs), big-endian e sem cifra:
//   0x00 espécie (nº nacional) · 0x01 item · 0x02 4 golpes · 0x06 TID u16
//   0x08 exp u24 · 0x0B 5 × stat exp u16 (PS, Atq, Def, Vel, Esp)
//   0x15 DVs u16 (Atq, Def, Vel, Esp) · 0x17 4 PP (bits 6–7 = PP ups)
//   0x1B amizade · 0x1C pokérus · 0x1D dados da captura · 0x1F nível
// O de 48 B (time) acrescenta 0x22 PS atual e 0x24 6 × u16 (PS máx, Atq,
// Def, Vel, AtE, DfE). Apelido e treinador ficam nas listas (11 B cada).
//
// No SaveMon: gen = 2 (ver Gen1Pk1.h: DVs em `ivs`, stat exp em `evs`). O
// Especial dos DVs e da stat exp vale pra AtE e DfE, que têm base própria.
// Brilhante: DV de Def, Vel e Esp = 10 e o de Atq em 2, 3, 6, 7, 10, 11, 14
// ou 15.

constexpr int GEN2_PK2_STORED_SIZE = 32;
constexpr int GEN2_PK2_PARTY_SIZE = 48;

// `list_species` é a espécie na lista (0xFD = ovo). false se a espécie não
// existir no Gen2.
bool gen2_pk2_decode(const uint8_t *raw, bool party, uint8_t list_species, const uint8_t *nick,
                     const uint8_t *ot, SaveMon *out);

bool gen2_is_shiny(uint8_t atk, uint8_t def, uint8_t spe, uint8_t spc);
