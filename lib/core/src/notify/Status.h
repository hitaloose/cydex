#pragma once

#include <cstddef>
#include <cstdint>

#include "notify/Notice.h"
#include "notify/NoticeJson.h"

// Indicadores (PUT /status/<id>, tela 14b): estado contínuo de alguma coisa,
// mostrado como um chip pequeno no rodapé da Vitrine. O firmware não sabe o
// que eles são: o hook do Claude Code manda "claude" (sessões) e a statusline
// manda "quota" e "quota7d" (cota usada de 5 h e de 7 dias, com o tempo até a
// janela renovar), mas qualquer cliente pode mandar outro.
//
// Corpo (o mesmo leitor do POST /notices):
//   text        obrigatório, curto ("2", "20%"; cortado em 23 B)
//   icon        info, check, alert, shield, clock, bell, terminal (desconhecido = sem ícone)
//   color       #RRGGBB do ícone e da barra (padrão muted)
//   text_color  #RRGGBB do texto (padrão text)
//   bar         0-100: barra de 28x4 depois do texto (ausente = sem barra)
//   ttl         segundos até sumir sozinho (0 = até DELETE; padrão 0, máx 24 h)
//   until       segundos até o fim de uma contagem (máx 7 dias): o CYD mostra o
//               tempo que falta antes do texto ("57m 20%", "3d 45%") e refaz o
//               rótulo sozinho (status_label). Ausente ou 0 = sem contagem.

constexpr uint8_t STATUS_BOARD_CAP = 4;  // claude + as 2 cotas + 1 livre
constexpr uint32_t STATUS_MAX_TTL_S = 86400;
constexpr uint32_t STATUS_MAX_UNTIL_S = 7u * 86400u;
constexpr size_t STATUS_LABEL_SIZE = 32;  // "<restante> " + text

struct StatusItem {
  char id[17];      // [A-Za-z0-9._:-], até 16
  char text[24];    // já cabendo na fonte (text_fit); ex.: "5h 20%"
  bool has_icon;
  NoticeIcon icon;
  uint32_t color;       // ícone e barra
  uint32_t text_color;
  int8_t bar;           // 0-100, -1 = sem barra
  uint32_t ttl_s;       // 0 = sem prazo
  uint32_t until_s;     // contagem a partir do PUT; 0 = sem contagem
};

enum class StatusError : uint8_t { None, Id, Text, Color, TextColor, Bar, Ttl, Until, Full };
const char *status_error_field(StatusError e);

StatusError status_from_fields(const NoticeFields &f, const char *id, StatusItem *out);

// O que a Vitrine escreve no chip: o texto, ou "<restante> <texto>" com
// contagem (left_s = StatusBoard::left_s, -1 = sem contagem).
void status_label(const StatusItem &it, int32_t left_s, char *out, size_t size);

// Em ordem alfabética do id (claude, quota, quota7d): a ordem não depende de
// quem mandou primeiro. PUT do mesmo id troca no lugar; se nada mudou (o
// until não conta), só renova o prazo e a contagem, e a versão não muda (o hook
// manda o mesmo estado a cada evento, e a Vitrine não deve redesenhar).
class StatusBoard {
 public:
  StatusError put(const StatusItem &it, uint32_t now_ms);
  uint8_t remove(const char *id);
  uint8_t remove_all();
  uint8_t expire(uint32_t now_ms);
  uint8_t size() const { return count_; }
  const StatusItem &at(uint8_t i) const { return e_[i].it; }
  uint32_t set_ms(uint8_t i) const { return e_[i].set_ms; }
  // Segundos que faltam na contagem (0 = acabou), ou -1 sem contagem.
  int32_t left_s(uint8_t i, uint32_t now_ms) const;
  uint32_t version() const { return version_; }

 private:
  struct Entry {
    StatusItem it;
    uint32_t set_ms;
  };
  void erase(uint8_t i);

  Entry e_[STATUS_BOARD_CAP];
  uint8_t count_ = 0;
  uint32_t version_ = 0;
};
