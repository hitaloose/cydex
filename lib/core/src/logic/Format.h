#pragma once

#include <cstddef>
#include <cstdint>

// Valor em décimos com 1 casa e o separador do idioma: 7 -> "0,7", 1000 -> "100,0".
// Usado pra altura (dm -> m) e peso (hg -> kg) na Ficha e na Vitrine.
void format_tenths(uint16_t tenths, const char *sep, char *out, size_t size);

// Tempo restante curto, na maior unidade inteira: >= 1 dia "3d", >= 1 h "3h",
// senão minutos ("57m"; no mínimo 1 enquanto s > 0, "0m" só quando acabou).
// Sempre arredondado pra baixo. fmt_* = "%ud", "%uh", "%um" (do idioma).
// Usado nos indicadores da Vitrine com contagem (PUT /status "until").
void format_remaining(uint32_t s, const char *fmt_d, const char *fmt_h, const char *fmt_m, char *out,
                      size_t size);
