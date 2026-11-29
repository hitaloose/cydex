#pragma once

#include <cstddef>
#include <cstdint>

// Texto do Gen1 internacional (tabela EN do StringConverter1 do PKHeX; o
// Gen2 usa a mesma). 0x50 termina; um código sem caractere também termina,
// como no PKHeX. Sai em UTF-8.
void gen1_text_decode(const uint8_t *data, size_t len, char *out, size_t out_size);

// Caminho inverso (testes): só A-Z, a-z, 0-9 e espaço; o resto vira 0x50.
// Preenche `len` bytes, com 0x50 depois do texto.
void gen1_text_encode(const char *ascii, uint8_t *out, size_t len);
