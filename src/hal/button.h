#pragma once

// Botão físico entre o TX e o GND do conector P1 (PIN_BUTTON). O pino é o
// mesmo da serial do USB: ver button.cpp.

// Chamar logo depois do Serial.begin().
void button_init();
// Lê o botão. Retorna false (sem leitura) com a serial transmitindo.
bool button_sample(bool *down);
