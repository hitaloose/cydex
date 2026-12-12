// 05 Ajustes (canvas: Ajustes.dc.html; regras na nota "Ajustes: regras").
//   raiz da árvore: uma linha "›" por grupo, só com o título
//   Tela e som (05a) · Navegação (05f) · Modo vitrine (05b) · Sistema (05c)
#include <cstdio>

#include "i18n/i18n.h"
#include "screens.h"
#include "ui/icons/icons.h"
#include "ui/settings_page.h"
#include "ui/settings_widgets.h"
#include "ui/widgets.h"

// "1 min" / "30 s": 05b.
void format_interval(uint16_t seconds, char *out, size_t size) {
  if (seconds < 60) snprintf(out, size, tr(STR_SET_SECONDS_FMT), seconds);
  else snprintf(out, size, tr(STR_SET_MINUTES_FMT), seconds / 60);
}

// "2 min" / "nunca": 05a.
void format_screen_off(uint16_t minutes, char *out, size_t size) {
  if (minutes == 0) snprintf(out, size, "%s", tr(STR_SET_NEVER));
  else snprintf(out, size, tr(STR_SET_MINUTES_FMT), minutes);
}

namespace {

uint8_t s_page;

void on_back(lv_event_t *) { nav_go(Screen::Menu); }
void on_display(lv_event_t *) { nav_go(Screen::SettingsDisplay); }
void on_navigation(lv_event_t *) { nav_go(Screen::SettingsNavigation); }
void on_showcase(lv_event_t *) { nav_go(Screen::SettingsShowcase); }
void on_system(lv_event_t *) { nav_go(Screen::SettingsSystem); }

// Só o título: o que tem dentro fica na tela do grupo.
void row_display(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  set_link_row(body, y, h, &icon_sun_16, STR_SET_DISPLAY, nullptr, on_display, true);
}

void row_navigation(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  set_link_row(body, y, h, &icon_compass_16, STR_SET_NAVIGATION, nullptr, on_navigation, true);
}

void row_showcase(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  set_link_row(body, y, h, &icon_monitor_16, STR_TITLE_SETTINGS_SHOWCASE, nullptr, on_showcase, true);
}

void row_system(lv_obj_t *body, lv_coord_t y, lv_coord_t h, uint8_t) {
  set_link_row(body, y, h, &icon_chip_16, STR_SET_SYSTEM, nullptr, on_system, true);
}

const SettingsRow kRows[] = {
    {SETTINGS_ROW_H, row_display},
    {SETTINGS_ROW_H, row_navigation},
    {SETTINGS_ROW_H, row_showcase},
    {SETTINGS_ROW_H, row_system},
};

}  // namespace

lv_obj_t *settings_screen_create() {
  lv_obj_t *scr = ui_screen();
  set_header_version(ui_header(scr, tr(STR_TITLE_SETTINGS), on_back));
  settings_page(scr, kRows, sizeof(kRows) / sizeof(kRows[0]), &s_page);
  return scr;
}
