#include "speaker.h"

#include <Arduino.h>
#include <driver/dac_common.h>
#include <driver/rtc_io.h>
#include <soc/rtc_io_reg.h>
#include <soc/sens_reg.h>

#include "board_pins.h"
#include "util/log.h"

// Canal 2 = timer 1 do ledc. O backlight está no canal 0 (timer 0); canais
// 0 e 1 dividem o timer, e mudar a frequência ali mexeria no PWM da tela.
static const int kChannel = 2;
static const uint32_t kToneHz = 2400;
static const uint32_t kClickMs = 12;
// Duty do ledc a 100 %. A onda quadrada tem o máximo em 50 % de duty (128);
// a 50 % de volume (padrão) o clique fica em 32, o de antes do ajuste.
static const uint32_t kClickDutyMax = 128;
static const uint32_t kChimeDutyMax = 128;
static uint8_t s_click_duty = 32, s_chime_duty = 32;
static uint32_t s_until = 0;
static bool s_on = false;

// Bipe do aviso: tom, pausa, tom mais agudo. {Hz (0 = silêncio), ms}.
struct Step {
  uint16_t hz, ms;
};
static const Step kChime[] = {{1800, 70}, {0, 50}, {2400, 90}};
static const uint8_t kChimeSteps = sizeof(kChime) / sizeof(kChime[0]);
static uint8_t s_step = kChimeSteps;  // = parado

// ---- PCM pelo DAC2 ----
// Cry: o cry já vem normalizado do build_sd.py, mas no alto-falante saía bem
// mais baixo que o clique (onda quadrada). Uma curva tanh(k·x)/tanh(k) sobe o
// som baixo ~k vezes e arredonda os picos em vez de cortar seco; depois o
// volume escala. Tabela de 256 B refeita no speaker_set_volume; a ISR só indexa.
static const float kDrive = 3.0f;
static DRAM_ATTR uint8_t s_lut[256];
// Centro da onda no DAC. O amplificador do CYD (SC8002B) passa o nível DC
// pro alto-falante com ganho alto: medido na placa pelo USB do Mac, o DAC
// parado em 4 passos (~50 mV) por 1 s já derruba a alimentação (a porta corta,
// POWERON_RESET); 0–2 passa. Em 128 (o meio, o natural) soava estalo, chiado,
// estalo em toda espécie e reiniciava. O centro acompanha a amplitude (onda de
// 0 a 2×centro, DC mínimo) e kMaxAmp é o pico a 100 %: 4 = o maior que tocou
// um cry inteiro sem reiniciar. Provisório: falta medir com fonte de parede.
static const float kMaxAmp = 4.0f;
static const float kMinAmp = 0.7f;  // o menor que ainda toca o cry (40 % antes)
static DRAM_ATTR uint8_t s_center = 0;
// Rampa de 0 até o centro (e de volta) antes e depois do som: o DAC parado
// fica em 0 e pular direto pro centro estala.
static const uint16_t kRampMs = 15;
static hw_timer_t *s_timer = nullptr;
static const uint8_t *s_pcm = nullptr;
static void (*s_done)(const uint8_t *) = nullptr;
static uint32_t s_pcm_len = 0;
static uint32_t s_ramp = 0;  // amostras de cada rampa
// Prazo no millis() pra cortar mesmo se a ISR não marcar o fim (timer que não
// dispara deixaria o alto-falante preso: sem clique nem bipe até reiniciar).
static uint32_t s_deadline = 0;
// Posição na sequência rampa de subida + PCM + rampa de descida.
static volatile uint32_t s_pos = 0;
static volatile bool s_finished = false;
static volatile uint32_t s_isr_count = 0;  // diagnóstico
static uint32_t s_started_ms = 0;

static inline void IRAM_ATTR dac_put(uint8_t v) {
  SET_PERI_REG_BITS(RTC_IO_PAD_DAC2_REG, RTC_IO_PDAC2_DAC, v, RTC_IO_PDAC2_DAC_S);
}

static void IRAM_ATTR on_sample() {
  s_isr_count = s_isr_count + 1;
  uint32_t p = s_pos;
  uint32_t v;
  if (p < s_ramp) {
    v = s_center * p / s_ramp;
  } else if (p < s_ramp + s_pcm_len) {
    v = s_lut[s_pcm[p - s_ramp]];
  } else if (p < 2 * s_ramp + s_pcm_len) {
    v = s_center * (2 * s_ramp + s_pcm_len - p) / s_ramp;
  } else {
    v = 0;
    s_finished = true;
  }
  dac_put((uint8_t)v);
  if (!s_finished) s_pos = p + 1;
}

static void play(uint16_t hz, uint16_t ms) {
  if (hz) {
    ledcWriteTone(kChannel, hz);
    ledcWrite(kChannel, s_chime_duty);
  } else {
    ledcWrite(kChannel, 0);
  }
  s_until = millis() + ms;
  s_on = true;
}

void speaker_set_volume(uint8_t pct) {
  if (pct > 100) pct = 100;
  const float amp = (pct / 100.0f) * (pct / 100.0f);
  // Pico em passos do DAC, de kMinAmp (1 %) a kMaxAmp (100 %). Abaixo de ~0,7
  // o centro arredondava pra 0 e o cry sumia (o DAC não vai abaixo de 0): só
  // sobravam os estalos de ligar e desligar o DAC (medido: < 40 % no kMaxAmp 4).
  const float peak = pct ? kMinAmp + (kMaxAmp - kMinAmp) * amp : 0;
  s_center = pct ? (uint8_t)(lroundf(peak) < 1 ? 1 : lroundf(peak)) : 0;
  const float norm = tanhf(kDrive);
  for (int i = 0; i < 256; i++) {
    float y = tanhf(kDrive * (i - 128) / 127.0f) / norm;
    int v = s_center + (int)lroundf(y * peak);
    s_lut[i] = (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v));
  }
  auto duty = [&](uint32_t max) -> uint8_t {
    if (pct == 0) return 0;
    uint32_t d = (uint32_t)lroundf(max * amp);
    return (uint8_t)(d < 1 ? 1 : d);
  };
  s_click_duty = duty(kClickDutyMax);
  s_chime_duty = duty(kChimeDutyMax);
}

void speaker_init() {
  speaker_set_volume(50);
  ledcSetup(kChannel, kToneHz, 8);
  ledcAttachPin(PIN_SPEAKER, kChannel);
  ledcWrite(kChannel, 0);
}

void speaker_click() {
  if (s_step < kChimeSteps || s_pcm) return;  // não corta o bipe nem o cry
  ledcWriteTone(kChannel, kToneHz);
  ledcWrite(kChannel, s_click_duty);
  s_until = millis() + kClickMs;
  s_on = true;
}

void speaker_chime() {
  if (s_pcm) return;
  s_step = 0;
  play(kChime[0].hz, kChime[0].ms);
}

bool speaker_pcm_busy() { return s_pcm != nullptr; }

bool speaker_play_pcm(const uint8_t *data, uint32_t len, uint16_t rate, void (*done)(const uint8_t *)) {
  if (s_pcm || !data || len == 0 || rate < 4000) return false;
  // Para o bipe/clique e tira o ledc do pino: o DAC assume o GPIO 26.
  s_step = kChimeSteps;
  s_on = false;
  ledcWrite(kChannel, 0);
  ledcDetachPin(PIN_SPEAKER);
  dac_output_enable(DAC_CHANNEL_2);
  // Pela IDF uma vez: além do valor, zera o SENS_DAC_CW_EN2, que vem ligado
  // do reset e faz o DAC seguir o gerador de cosseno, ignorando o registrador
  // que a ISR escreve (saía só estalo + chiado, igual em toda espécie).
  dac_output_voltage(DAC_CHANNEL_2, 0);

  s_pcm = data;
  s_pcm_len = len;
  s_done = done;
  s_ramp = (uint32_t)rate * kRampMs / 1000;
  s_pos = 0;
  s_finished = false;
  s_deadline = millis() + (len + 2 * s_ramp) * 1000UL / rate + 500;
  s_isr_count = 0;
  s_started_ms = millis();
  LOG_I("speaker", "pcm: %u B a %u Hz, 1o=%u meio=%u lut[meio]=%u sens_dac2=0x%08x pad_dac2=0x%08x", (unsigned)len,
        rate, data[0], data[len / 2], s_lut[data[len / 2]], (unsigned)READ_PERI_REG(SENS_SAR_DAC_CTRL2_REG),
        (unsigned)READ_PERI_REG(RTC_IO_PAD_DAC2_REG));

  // Timer 1 (nenhum outro é usado): 80 MHz / 80 = 1 MHz, alarme a cada 1e6/rate.
  s_timer = timerBegin(1, 80, true);
  timerAttachInterrupt(s_timer, on_sample, true);
  timerAlarmWrite(s_timer, 1000000UL / rate, true);
  timerAlarmEnable(s_timer);
  return true;
}

void speaker_stop() {
  if (!s_pcm) return;
  LOG_I("speaker", "pcm: %u de %u amostras, %u ISRs em %u ms%s pad_dac2=0x%08x sens_dac2=0x%08x", (unsigned)s_pos,
        (unsigned)(s_pcm_len + 2 * s_ramp), (unsigned)s_isr_count, (unsigned)(millis() - s_started_ms),
        s_finished ? "" : " (cortado)", (unsigned)READ_PERI_REG(RTC_IO_PAD_DAC2_REG),
        (unsigned)READ_PERI_REG(SENS_SAR_DAC_CTRL2_REG));
  if (s_timer) {
    timerAlarmDisable(s_timer);
    timerDetachInterrupt(s_timer);
    timerEnd(s_timer);
    s_timer = nullptr;
  }
  dac_put(0);
  dac_output_disable(DAC_CHANNEL_2);
  // O dac_output_enable passa o pino pro mux do RTC, e o ledcAttachPin não
  // volta: sem isto o ledc sai na matriz digital mas não chega no pino (o
  // clique e o bipe ficavam mudos depois do 1º cry).
  rtc_gpio_deinit((gpio_num_t)PIN_SPEAKER);
  ledcAttachPin(PIN_SPEAKER, kChannel);  // de volta pro clique e o bipe
  ledcWrite(kChannel, 0);
  const uint8_t *buf = s_pcm;
  void (*done)(const uint8_t *) = s_done;
  s_pcm = nullptr;
  s_done = nullptr;
  if (done) done(buf);
}

void speaker_update() {
  if (s_pcm && (s_finished || (int32_t)(millis() - s_deadline) >= 0)) speaker_stop();
  if (!s_on || (int32_t)(millis() - s_until) < 0) return;
  if (s_step + 1 < kChimeSteps) {
    s_step++;
    play(kChime[s_step].hz, kChime[s_step].ms);
    return;
  }
  s_step = kChimeSteps;
  ledcWrite(kChannel, 0);
  s_on = false;
}
