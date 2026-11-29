#pragma once

#include <cstddef>
#include <cstdint>

// Texto do Gen1/Gen2 internacional (tabelas EN do StringConverter1 e 2 do
// PKHeX). 0x50 termina; um código sem caractere também termina, como no
// PKHeX. Sai em UTF-8. `gen2`: 0xD0–0xD6 são as ligaduras 'd 'l 'm 'r 's 't
// 'v (no Gen1, letras acentuadas) e 0xE4 é "+".
void gen1_text_decode(const uint8_t *data, size_t len, char *out, size_t out_size, bool gen2 = false);

// Caminho inverso (testes): só A-Z, a-z, 0-9 e espaço; o resto vira 0x50.
// Preenche `len` bytes, com 0x50 depois do texto.
void gen1_text_encode(const char *ascii, uint8_t *out, size_t len);
