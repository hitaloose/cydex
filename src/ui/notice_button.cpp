#include "notice_button.h"

#include <Arduino.h>

#include "hal/button.h"
#include "logic/ButtonPress.h"
#include "net/notice_server.h"
#include "ui/power.h"
#include "util/log.h"

void notice_button_tick() {
  static ButtonPress s_button;
  static uint32_t s_at = 0;
  uint32_t now = millis();
  if (now - s_at < 10) return;
  s_at = now;

  bool down;
  if (!button_sample(&down)) return;
  switch (s_button.update(down, now)) {
    case ButtonEvent::Press:
      if (power_button_press()) s_button.swallow();
      break;
    case ButtonEvent::Short:
      if (notices().size() > 0) {
        notices().dismiss(0);
        LOG_I("button", "fechou o aviso de cima");
      }
      break;
    case ButtonEvent::Long:
      LOG_I("button", "fechou %u aviso(s)", (unsigned)notices().remove_all());
      break;
    case ButtonEvent::None:
      break;
  }
}
