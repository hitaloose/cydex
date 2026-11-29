#pragma once

#include <cstdint>

// Índice interno do Gen1 (a ordem de criação do jogo: 1 = Rhydon) → nº
// nacional. 0 = MissingNo ou fora da tabela.
uint16_t gen1_species_national(uint8_t internal);
