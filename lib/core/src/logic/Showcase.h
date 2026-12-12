#pragma once

#include <cstdint>

// Lógica da Vitrine (14) e das opções em degraus dos Ajustes, sem LVGL.

// Opções em degraus ("−" valor "+"). Retorna o índice de `value` em `steps`
// (ou o mais próximo abaixo; 0 se for menor que todos).
uint8_t option_index(const uint16_t *steps, uint8_t count, uint16_t value);
// Próximo valor andando `dir` (-1/+1), parando nas pontas.
uint16_t option_step(const uint16_t *steps, uint8_t count, uint16_t value, int8_t dir);

// Troca a cada: 30 s, 1, 2, 5, 15 min (CLAUDE.md, "Modo vitrine").
constexpr uint8_t SHOWCASE_INTERVAL_COUNT = 5;
extern const uint16_t SHOWCASE_INTERVALS_S[SHOWCASE_INTERVAL_COUNT];
// Apagar tela: 1, 2, 5, 10 min ou nunca (0, no fim da lista).
constexpr uint8_t SCREEN_OFF_COUNT = 5;
extern const uint16_t SCREEN_OFF_MIN[SCREEN_OFF_COUNT];

// Mostrar: quais espécies entram na vitrine. O valor fica na NVS (sc_src).
// Team = "Meu time": as criaturas do time de todos os saves (a lista vem dos
// resumos do saves.cache, não da dex).
enum class ShowcaseSource : uint8_t { Caught = 0, Seen = 1, All = 2, Team = 3 };
constexpr uint8_t SHOWCASE_SOURCE_COUNT = 4;
// Espécie entra na vitrine? "Todos" inclui as não vistas. Team: nunca (a
// lista é outra).
bool showcase_eligible(ShowcaseSource src, bool seen, bool caught);

// Próxima posição na lista de espécies da vitrine (`count` itens).
// Sequencial: current+1, dando a volta. Aleatória: usa `rnd` e nunca repete a
// atual quando há mais de uma. `current` = -1 na primeira escolha.
uint16_t showcase_next(int32_t current, uint16_t count, bool random, uint32_t rnd);

// Aleatória sem repetição ("saco"): escolhe em `list` (números de espécie) uma
// que ainda não saiu na rodada. `shown` são bits por nº − 1 (DEX_BITS_BYTES),
// guardados por quem chama. Se todas já saíram, limpa os bits da lista e começa
// outra rodada sem repetir `last` (nº da última mostrada; 0 = nenhuma). Marca a
// escolhida e devolve a posição dela em `list`. Como os bits são por número, a
// rodada sobrevive à lista ser refeita, e uma espécie nova entra como não saída.
uint16_t showcase_pick(const uint16_t *list, uint16_t count, uint8_t *shown, uint16_t last,
                       uint32_t rnd);

// Deslocamento anti-retenção (1–2 px) da troca `k` (canvas: 4 posições).
void showcase_shift(uint32_t k, int8_t *dx, int8_t *dy);

// Minutos pra mostrar todas (resumo do 05b).
uint32_t showcase_cycle_minutes(uint16_t count, uint16_t interval_s);

// Caixa opaca (colunas x0..x1, linhas y0..y1) de um sprite quadrado RGB565 com
// fundo chroma key `key`. Falso se não houver pixel opaco.
bool showcase_opaque_box(const uint16_t *px, uint16_t size, uint16_t key, uint8_t *x0,
                         uint8_t *x1, uint8_t *y0, uint8_t *y1);

// Vitrine: o sprite 96 em 2x numa janela de 144 px mostra 72 px do original
// (quando a parte opaca cabe nisso; senão, showcase_fit reduz).
constexpr uint8_t SHOWCASE_CROP = 72;
// Início da janela de `win` px num eixo de `size` px cuja parte opaca vai de
// `lo` a `hi`: centrada na parte opaca e presa em [0, size - win]. Parte opaca
// maior que a janela com `anchor_end` (eixo vertical): o fim da janela fica no
// `hi` (mantém os pés, corta o topo).
uint8_t showcase_crop_origin(uint8_t lo, uint8_t hi, uint8_t size, uint8_t win, bool anchor_end);

// Como pôr o sprite (pivô 0,0) numa janela quadrada de `win` px. A parte opaca
// (x0..x1, y0..y1) que cabe em win/2 vai em 2x, cortada por
// showcase_crop_origin (pés ancorados). Maior que isso, o zoom diminui até o
// lado maior caber (vizinho mais próximo; 256 = 1x) e a parte opaca fica no
// meio da janela. `x`/`y`: posição do sprite dentro da janela.
struct ShowcaseFit {
  uint16_t zoom;
  int16_t x, y;
};
ShowcaseFit showcase_fit(uint8_t x0, uint8_t x1, uint8_t y0, uint8_t y1, uint8_t size, uint8_t win);
