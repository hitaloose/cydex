#include "button.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/uart.h>
#include <rom/gpio.h>
#include <soc/gpio_periph.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>

#include "board_pins.h"
#include "util/log.h"

// O U0TXD sai em dreno aberto: o pino só puxa pra 0 e o pull-up interno
// (~45 k) faz o 1. Assim o botão pode aterrar o pino sem resistor (não há
// 3,3 V forçado pra dar curto) e a serial continua saindo. Com a UART parada
// o nível é 1, e 0 quer dizer botão apertado.
void button_init() {
  const gpio_num_t pin = (gpio_num_t)PIN_BUTTON;
  Serial.flush();
  // Dreno aberto antes de sair do IOMUX, e a UART pela matriz: pelo IOMUX
  // direto o dreno aberto pode não valer. O gpio_set_direction desfaz o
  // roteamento, por isso a matriz vem depois dele.
  gpio_set_level(pin, 1);
  gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
  gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_matrix_out(pin, U0TXD_OUT_IDX, false, false);
  PIN_FUNC_SELECT(GPIO_PIN_MUX_REG[pin], PIN_FUNC_GPIO);
  LOG_I("button", "GPIO %d: dreno_aberto=%d sinal=%u iomux=%u", PIN_BUTTON,
        (int)GPIO.pin[pin].pad_driver, (unsigned)GPIO.func_out_sel_cfg[pin].func_sel,
        (unsigned)REG_GET_FIELD(GPIO_PIN_MUX_REG[pin], MCU_SEL));
}

bool button_sample(bool *down) {
  if (uart_wait_tx_done(UART_NUM_0, 0) != ESP_OK) return false;
  *down = gpio_get_level((gpio_num_t)PIN_BUTTON) == 0;
  return true;
}
