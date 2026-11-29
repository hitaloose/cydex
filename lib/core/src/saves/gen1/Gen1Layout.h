#pragma once

#include <cstddef>
#include <cstdint>

// Save do Gen1 internacional (Red/Blue/Yellow USA/Europa): a SRAM de 32 KB
// em 4 bancos de 8 KB, sem cópia de segurança. Offsets do PKHeX (SAV1,
// SAV1Offsets.INT, HallOfFameReader1), conferidos em saves reais de Red e
// Yellow. O japonês tem outros offsets e caixas de 30: fica de fora.
//
// Banco 1 (0x2000): o jogo em andamento. Checksum de 1 byte em 0x3523 =
// ~(soma de 0x2598..0x3522). Banco 0: Hall da Fama. Bancos 2 e 3: as
// caixas 1–6 e 7–12, gravadas só quando o jogador troca de caixa; a caixa
// atual vale a cópia do banco 1.

constexpr size_t GEN1_SAVE_SIZE = 0x8000;

constexpr uint32_t GEN1_HOF = 0x0598;  // 50 times × 0x60 (6 × 16 B)
constexpr uint32_t GEN1_TRAINER_NAME = 0x2598;
constexpr uint32_t GEN1_DEX_CAUGHT = 0x25A3;
constexpr uint32_t GEN1_DEX_SEEN = 0x25B6;
constexpr uint32_t GEN1_DEX_BYTES = 19;
constexpr uint32_t GEN1_MONEY = 0x25F3;  // 3 B em BCD
constexpr uint32_t GEN1_BADGES = 0x2602;
constexpr uint32_t GEN1_TID = 0x2605;    // u16 big-endian
constexpr uint32_t GEN1_PIKA_FRIENDSHIP = 0x271C;  // só no Yellow
constexpr uint32_t GEN1_CURRENT_BOX = 0x284C;      // bits 0–6 caixa, bit 7 = caixas já gravadas
constexpr uint32_t GEN1_HOF_COUNT = 0x284E;
constexpr uint32_t GEN1_STARTER = 0x29C3;  // índice interno; 0x54 = Pikachu (Yellow)
constexpr uint32_t GEN1_PLAY_TIME = 0x2CED;  // horas, (máx.), minutos, segundos
constexpr uint32_t GEN1_PARTY = 0x2F2C;
constexpr uint32_t GEN1_BOX_CURRENT_DATA = 0x30C0;
constexpr uint32_t GEN1_CHECKSUM = 0x3523;
constexpr uint32_t GEN1_BANK2 = 0x4000;
constexpr uint32_t GEN1_BANK3 = 0x6000;

constexpr uint16_t GEN1_DEX_SPECIES = 151;
constexpr uint8_t GEN1_BOX_COUNT = 12;
constexpr uint8_t GEN1_BOX_SLOTS = 20;
constexpr uint8_t GEN1_HOF_TEAMS = 50;
constexpr size_t GEN1_HOF_MON_SIZE = 0x10;  // espécie, nível, apelido 11 B
constexpr size_t GEN1_HOF_TEAM_SIZE = 6 * GEN1_HOF_MON_SIZE;
constexpr uint8_t GEN1_INTERNAL_PIKACHU = 0x54;

// Lista de criaturas: total, espécies (+ 0xFF), as criaturas, os nomes dos
// treinadores e os apelidos.
constexpr size_t gen1_list_mons(uint8_t cap) { return 1 + cap + 1; }
constexpr size_t gen1_list_ots(uint8_t cap, int mon_size) { return gen1_list_mons(cap) + (size_t)cap * mon_size; }
constexpr size_t gen1_list_nicks(uint8_t cap, int mon_size) { return gen1_list_ots(cap, mon_size) + (size_t)cap * 11; }
constexpr size_t gen1_list_size(uint8_t cap, int mon_size) { return gen1_list_nicks(cap, mon_size) + (size_t)cap * 11; }

// Caixa `box` (0..11) nos bancos 2 e 3.
constexpr uint32_t gen1_box_offset(uint8_t box) {
  return box < 6 ? GEN1_BANK2 + box * (uint32_t)gen1_list_size(GEN1_BOX_SLOTS, 33)
                 : GEN1_BANK3 + (box - 6) * (uint32_t)gen1_list_size(GEN1_BOX_SLOTS, 33);
}
