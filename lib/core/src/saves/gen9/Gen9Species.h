#pragma once

#include <cstdint>

// Índice interno do Gen9 (Scarlet/Violet, Legends: Z-A) ↔ nº nacional. Até
// 916 são iguais; daí em diante as espécies de Paldea vêm em outra ordem
// (SpeciesConverter.Table9 do PKHeX).
uint16_t gen9_species_national(uint16_t internal);
uint16_t gen9_species_internal(uint16_t national);
