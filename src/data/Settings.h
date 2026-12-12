#pragma once

#include <cstdint>

#include "i18n/i18n.h"

// Ajustes persistentes (NVS via Preferences, namespace "cydex"). Telas 05,
// 05b e 05c. Valores ficam em RAM; settings_save() grava na NVS (chamar ao
// soltar um slider, não a cada passo: poupa a flash).

struct AppSettings {
  // Brilho de dia e de noite, valem pra tudo (Vitrine também). O de noite vale
  // depois do pôr do sol (logic/Sun), só com localidade e hora (NTP).
  uint8_t brightness = 70;          // 10..100 %
  uint8_t brightness_night = 30;    // 5..100 %
  // Volume do alto-falante (GPIO 26): clique ao tocar, bipe e cry da Vitrine.
  // 0 = mudo. Aplicar com speaker_set_volume().
  uint8_t volume = 50;              // 0..100 %
  bool flip = false;                // tela girada 180° (display_set_flipped)
  bool open_grid = false;           // tile Lista do Menu abre a Grade
  uint16_t screen_off_min = 2;      // SCREEN_OFF_MIN (logic/Showcase.h); 0 = nunca
  uint16_t showcase_interval_s = 60;  // SHOWCASE_INTERVALS_S
  bool showcase_random = false;
  uint8_t showcase_source = 0;      // ShowcaseSource (logic/Showcase.h): 0 capt, 1 vistos, 2 todos
  bool showcase_on_boot = false;    // Boot vai direto pra Vitrine
  bool showcase_cry = true;         // aviso na Vitrine toca o cry da espécie (senão o bipe)
  // Localidade: vem do app do computador (PUT /location). settings_save_location().
  bool has_location = false;
  float lat = 0, lon = 0;  // graus, leste positivo
  int16_t tz_min = 0;      // fuso (min a leste do UTC), só pra mostrar horários
  // Wi-Fi (05d) e avisos do Claude Code. Gravados por settings_save_wifi().
  bool wifi_on = false;
  char wifi_ssid[33] = "";          // rede salva ("" = nenhuma)
  char wifi_pass[64] = "";
  char hook_key[9] = "";            // chave do hook (8 hex, gerada no 1o boot)
};

// Lê a NVS e aplica (idioma). Chamar antes de montar a primeira tela.
void settings_init();
AppSettings &settings();
void settings_save();
// Grava só o Wi-Fi (rede, senha, ligado). A chave do hook é gerada uma vez.
void settings_save_wifi();
// Grava (ou apaga, se !has_location) só a localidade.
void settings_save_location();

// Salva e aplica. A tela atual precisa ser remontada pra mostrar o idioma novo.
void settings_set_lang(LangId lang);
