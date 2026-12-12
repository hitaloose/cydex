#pragma once

#include <cstdint>

// Botão físico: leituras cruas -> Press (apertou), Short (soltou antes de
// 1 s) ou Long (segurou 1 s; uma vez por aperto, e aí soltar não dá Short).
// O botão já apertado no boot só passa a valer depois de solto.
//
// Os tempos são do millis() (32 bits, conta com a volta).
enum class ButtonEvent : uint8_t { None, Press, Short, Long };

class ButtonPress {
 public:
  static constexpr uint32_t kDebounceMs = 30;
  static constexpr uint32_t kLongMs = 1000;

  ButtonEvent update(bool down, uint32_t now_ms);
  // Ignora o aperto atual até soltar.
  void swallow() { done_ = true; }

 private:
  bool stable_ = true;  // nível já sem repique (começa "apertado e ignorado")
  bool raw_ = true;     // última leitura
  bool done_ = true;    // este aperto não dá mais evento
  uint32_t raw_ms_ = 0;   // quando raw_ mudou
  uint32_t press_ms_ = 0;
};
