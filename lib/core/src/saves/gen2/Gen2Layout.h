#pragma once

#include <cstddef>
#include <cstdint>

#include "saves/SaveSummary.h"

// Save do Gen2 internacional (Gold/Silver e Crystal USA/Europa): SRAM de
// 32 KB, 4 bancos de 8 KB. Offsets do PKHeX (SAV2Offsets, international) e
// dos símbolos da pret (pokegold.sym, pokecrystal.sym: Hall da Fama),
// conferidos em saves reais de Silver e Crystal. O japonês e o coreano têm
// outros offsets: ficam de fora.
//
// Banco 1: o jogo em andamento a partir de 0x2009 (TID), com o checksum u16
// LE (soma dos bytes de 0x2009 até `checksum_end`) logo depois, entre os
// marcadores 0x63 (em 0x2008) e 0x7F. A cópia de segurança (espalhada em
// outros bancos) não é lida. As 14 caixas ficam nos bancos 2 (1–7) e 3
// (8–14), e o jogo regrava a caixa atual ali a cada save (SaveBox); a cópia
// do banco 1 não é lida, como no PKHeX. Hall da Fama: 30 times de 98 B, o
// mais novo no slot 0.

constexpr size_t GEN2_SAVE_SIZE = 0x8000;
constexpr size_t GEN2_SAVE_SIZE_MAX = 0x8000 + 0x30;  // emuladores põem o relógio no fim

constexpr uint32_t GEN2_CHECK_VALUE_1_AT = 0x2008;
constexpr uint8_t GEN2_CHECK_VALUE_1 = 0x63;
constexpr uint8_t GEN2_CHECK_VALUE_2 = 0x7F;
constexpr uint32_t GEN2_TID = 0x2009;          // u16 big-endian
constexpr uint32_t GEN2_TRAINER_NAME = 0x200B;  // 11 B
constexpr uint32_t GEN2_BOX_NAME_SIZE = 9;

struct Gen2Layout {
  SaveGame game;
  uint32_t play_time;  // horas u16 BE, minutos, segundos
  uint32_t money;      // 3 B big-endian
  uint32_t badges;     // Johto, Kanto
  uint32_t box_names;  // 14 × 9 B
  uint32_t party;
  uint32_t dex_caught, dex_seen;  // 32 B cada
  uint32_t current_box;  // só pra conferir a lista do banco 1 na detecção
  uint32_t checksum_end;  // último byte somado
  uint32_t checksum;
  uint32_t gender;  // 0 = não guarda (G/S)
  uint32_t hof;
};

constexpr Gen2Layout GEN2_LAYOUT_GS = {
    SaveGame::GoldSilver, 0x2053, 0x23DB, 0x23E4, 0x2727, 0x288A, 0x2A4C, 0x2A6C,
    0x2D6C, 0x2D68, 0x2D69, 0, 0x321A,
};
constexpr Gen2Layout GEN2_LAYOUT_CRYSTAL = {
    SaveGame::Crystal, 0x2052, 0x23DC, 0x23E5, 0x2703, 0x2865, 0x2A27, 0x2A47,
    0x2D10, 0x2B82, 0x2D0D, 0x3E3D, 0x32C0,
};

constexpr uint16_t GEN2_DEX_SPECIES = 251;
constexpr uint32_t GEN2_DEX_BYTES = 32;
constexpr uint8_t GEN2_BOX_COUNT = 14;
constexpr uint8_t GEN2_BOX_SLOTS = 20;
constexpr uint8_t GEN2_HOF_TEAMS = 30;
constexpr size_t GEN2_HOF_MON_SIZE = 16;  // espécie, ID u16, DVs u16, nível, apelido 10 B
constexpr size_t GEN2_HOF_TEAM_SIZE = 1 + 6 * GEN2_HOF_MON_SIZE + 1;  // nº da vitória, 6, fim
constexpr uint8_t GEN2_EGG = 0xFD;  // espécie de ovo na lista

constexpr uint32_t GEN2_BANK2 = 0x4000;
constexpr uint32_t GEN2_BANK3 = 0x6000;
constexpr uint32_t GEN2_BOX_STRIDE = 0x450;  // lista de 0x44E + 2

constexpr uint32_t gen2_box_offset(uint8_t box) {
  return box < 7 ? GEN2_BANK2 + box * GEN2_BOX_STRIDE : GEN2_BANK3 + (box - 7) * GEN2_BOX_STRIDE;
}
