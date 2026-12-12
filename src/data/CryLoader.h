#pragma once

#include <cstdint>

// Lê o cry da espécie `n` do /cydex/cries.bin pra RAM (vagas emprestadas da
// área dos sprites: até 20 KB, cabem ao lado do 96 da Vitrine). false sem
// arquivo (SD antigo), sem cry ou sem memória. O buffer volta com cry_free.
bool cry_load(uint16_t n, uint8_t **out_buf, uint32_t *out_len, uint16_t *out_rate);
void cry_free(const uint8_t *buf);

// Toca o cry da espécie `n` (cry_load + speaker_play_pcm; o buffer volta
// sozinho no fim). false com volume 0, com um cry já tocando (não reinicia nem
// empilha), sem cries.bin, sem cry ou sem memória: quem chama decide o clique.
bool cry_play(uint16_t n);
