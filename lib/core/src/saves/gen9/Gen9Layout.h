#pragma once

#include <cstdint>

#include "saves/SaveSummary.h"

// Blocos que o CYDex lê (chaves do PKHeX: SaveBlockAccessor9SV/9ZA). Os
// dois jogos usam as mesmas chaves pra caixas, time, treinador, nomes das
// caixas e dinheiro; o tempo de jogo e a dex mudam.
constexpr uint32_t GEN9_KEY_BOX = 0x0D66012C;
constexpr uint32_t GEN9_KEY_PARTY = 0x3AA1A9AD;
constexpr uint32_t GEN9_KEY_MY_STATUS = 0xE3E89BD1;
constexpr uint32_t GEN9_KEY_BOX_LAYOUT = 0x19722C89;
constexpr uint32_t GEN9_KEY_MONEY = 0x4F35D0DD;
constexpr uint32_t GEN9_KEY_PLAY_TIME_SV = 0xEDAFF794;  // h, min, s (i32)
constexpr uint32_t GEN9_KEY_PLAYED_SECONDS_ZA = 0xCE3AF8F2;  // double
constexpr uint32_t GEN9_KEY_DEX_PALDEA = 0x0DEAAEBD;  // SV até a 2.0.0
constexpr uint32_t GEN9_KEY_DEX_KITAKAMI = 0xF5D7C0E2;  // SV 2.0.1+ (o Paldea fica vazio)
constexpr uint32_t GEN9_KEY_DEX_ZA = 0x2D87BE5C;

constexpr uint8_t GEN9_BOX_COUNT = 32;
constexpr uint8_t GEN9_BOX_SLOTS = 30;
constexpr uint32_t GEN9_BOX_NAME_SIZE = 0x22;  // 17 × u16

// MyStatus: 0x00 TID u16 · 0x02 SID u16 · 0x04 jogo · 0x05 sexo ·
// 0x10 nome (13 × u16).
constexpr uint8_t GEN9_GAME_SCARLET = 50;
constexpr uint8_t GEN9_GAME_VIOLET = 51;
constexpr uint8_t GEN9_GAME_ZA = 52;

// Entrada da dex por índice interno (gen9_species_internal):
//   Paldea: 0x18 B, u32 estado (2 = visto, 3 = capturado)
//   Kitakami e Z-A: u32 formas capturadas, u32 formas vistas (≠ 0 = sim)
enum class Gen9Dex : uint8_t { None, Paldea, Kitakami, ZA };
