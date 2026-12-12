// 05a Ajustes › Tela e som (canvas: AjustesTela.dc.html).
//   Brilho de dia e de noite (prévia enquanto arrasta; valem pra tudo, Vitrine
//   também), Pôr do sol (só leitura; a localidade vem do app), Apagar tela, Volume
//   (0 = mudo; ao soltar toca o bipe no volume novo), Girar tela (180°). 6
//   linhas: uma página só.
#include <cstdio>
#include <ctime>

#include "data/Settings.h"
#include "hal/display.h"
#include "hal/speaker.h"
#include "i18n/i18n.h"
#include "logic/Showcase.h"
#include "logic/Sun.h"
#include "screens.h"
#include "ui/power.h"
#include "ui/settings_page.h"
#include "ui/settings_widgets.h"
#include "ui/theme.h"
#include "ui/widgets.h"

void format_screen_off(uint16_t minutes, char *out, size_t size);  // settings_screen.cpp

namespace {

uint8_t s_page;
Stepper s_off;

void on_back(lv_event_t *) { nav_go(Screen::Settings); }

void on_brightness(lv_event_t *e) {
  uint8_t v = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
  settings().brightness = v;
  power_set_level(v);
}

// Noite: prévia enquanto arrasta; ao soltar, volta ao brilho da hora.
void on_night(lv_event_t *e) {
  uint8_t v = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
  settings().brightness_night = v;
  power_set_level(v);
}

void on_release(lv_event_t *) {
  power_use_normal_level();
  settings_save();
}

void refresh_off() {
  uint16_t m = settings().screen_off_min;
  char text[16];
  format_screen_off(m, text, sizeof(text));
  uint8_t i = option_index(SCREEN_OFF_MIN, SCREEN_OFF_COUNT, m);
  set_stepper_update(s_off, text, i == 0, i == SCREEN_OFF_COUNT - 1);
}

void on_off_step(lv_event_t *e) {
  int8_t dir = (int8_t)(intptr_t)lv_event_get_user_data(e);
  settings().screen_off_min = option_step(SCREEN_OFF_MIN, SCREEN_OFF_COUNT,
                                          settings().screen_off_min, dir);
  refresh_off();
  settings_save();
}

void on_volume(lv_event_t *e) {
  uint8_t v = (uint8_t)lv_slider_get_value(lv_event_get_target(e));
  settings().volume = v;
  speaker_set_volume(v);
}

// Grava ao soltar e toca o bipe no volume novo (o clique do toque não sai
// enquanto o dedo arrasta: é um só, no começo).
void on_volume_release(lv_event_t *) {
  settings_save();
  if (settings().volume) speaker_chime();
}

void on_flip(lv_event_t *e) {
  settings().flip = set_switch_get(lv_event_get_current_target(e));
  settings_save();
  display_set_flipped(settings().flip);
}

void row_brightness(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  lv_obj_t *row = set_row(body, y, h);
  set_label(row, STR_SET_BRIGHTNESS);
  set_slider(row, 10, 100, settings().brightness, on_brightness, on_release);
}

void row_night(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  lv_obj_t *row = set_row(body, y, h);
  set_label(row, STR_SET_BRIGHT_NIGHT);
  set_slider(row, 5, 100, settings().brightness_night, on_night, on_release);
}

// "18:12" (pôr do sol de hoje, no fuso que o app mandou); "—" no dia/noite polar.
void row_sunset(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  const AppSettings &st = settings();
  lv_obj_t *row = set_row(body, y, h);
  set_label(row, STR_SET_SUNSET);
  char text[24];
  time_t now = time(nullptr);
  if (!st.has_location) {
    snprintf(text, sizeof(text), "%s", tr(STR_SET_SUNSET_NO_LOC));
  } else if ((int64_t)now < SUN_VALID_TIME) {
    snprintf(text, sizeof(text), "%s", tr(STR_SET_SUNSET_NO_TIME));
  } else {
    SunDay d = sun_day((int64_t)now, st.lat, st.lon);
    if (d.kind == SunKind::Normal) sun_format_hhmm(d.set, st.tz_min, text, sizeof(text));
    else snprintf(text, sizeof(text), "\u2014");
  }
  ui_label(row, &font_14_600, theme::MUTED, text);
}

void row_off(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  lv_obj_t *row = set_row(body, y, h);
  set_label(row, STR_SET_SCREEN_OFF);
  s_off = set_stepper(row, 52, on_off_step);
  refresh_off();
}

void row_volume(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  lv_obj_t *row = set_row(body, y, h);
  set_label(row, STR_SET_VOLUME);
  set_slider(row, 0, 100, settings().volume, on_volume, on_volume_release);
}

void row_flip(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  lv_obj_t *row = set_row(body, y, h);
  set_label(row, STR_SET_FLIP);
  set_switch(row, settings().flip, on_flip);
}

const SettingsRow kRows[] = {
    {SETTINGS_ROW_H, row_brightness},
    {SETTINGS_ROW_H, row_night},
    {SETTINGS_ROW_H, row_sunset},
    {SETTINGS_ROW_H, row_off},
    {SETTINGS_ROW_H, row_volume},
    {SETTINGS_ROW_H, row_flip},
};

}  // namespace

lv_obj_t *settings_display_screen_create() {
  lv_obj_t *scr = ui_screen();
  ui_header(scr, tr(STR_SET_DISPLAY), on_back);
  settings_page(scr, kRows, sizeof(kRows) / sizeof(kRows[0]), &s_page);
  return scr;
}
