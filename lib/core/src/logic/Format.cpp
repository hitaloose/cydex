#include "Format.h"

#include <cstdio>

void format_tenths(uint16_t tenths, const char *sep, char *out, size_t size) {
  snprintf(out, size, "%u%s%u", (unsigned)(tenths / 10), sep, (unsigned)(tenths % 10));
}

void format_remaining(uint32_t s, const char *fmt_d, const char *fmt_h, const char *fmt_m, char *out,
                      size_t size) {
  if (s >= 86400u) snprintf(out, size, fmt_d, (unsigned)(s / 86400u));
  else if (s >= 3600u) snprintf(out, size, fmt_h, (unsigned)(s / 3600u));
  else snprintf(out, size, fmt_m, (unsigned)(s ? (s < 60u ? 1u : s / 60u) : 0u));
}
