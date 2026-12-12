#pragma once

#include <cstdint>

// Alto-falante do CYD (conector P4, GPIO 26). Só um clique curto, sem travar
// o loop: speaker_click() liga o tom e speaker_update() (no loop) desliga.
void speaker_init();
// Volume de 0 a 100 % (Ajustes › Tela e som). Curva quadrática (o ouvido é
// logarítmico: 50 % soa como a metade). Vale pro clique, o bipe e o cry.
void speaker_set_volume(uint8_t pct);
void speaker_click();
// Dois bipes curtos (aviso do Claude Code). Também sem travar o loop.
void speaker_chime();
void speaker_update();

// PCM mono de 8 bits sem sinal (128 = silêncio) pelo DAC2 (o GPIO 26 é o
// DAC2 do ESP32), um timer de hardware tocando amostra por amostra. O buffer
// precisa ficar vivo até o fim: `done` é chamado (no loop, por speaker_update
// ou speaker_stop) quando o som acaba e o buffer pode ser devolvido.
// false = não tocou (já tem um PCM tocando ou parâmetro inválido); aí `done`
// não é chamado e o buffer continua de quem chamou.
bool speaker_play_pcm(const uint8_t *data, uint32_t len, uint16_t rate, void (*done)(const uint8_t *));
bool speaker_pcm_busy();
// Corta o PCM na hora (chama o `done`). Sem PCM tocando, não faz nada.
void speaker_stop();
