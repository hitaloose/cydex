#include "Gen9Species.h"

namespace {

constexpr uint16_t kFirst = 917;
// SpeciesConverter.Table9InternalToNational: nacional = interno + delta.
const int8_t kDelta[] = {
    65,  -1,  -1,  -1,  -1,  31,  31,  47,  47,  29,  29,  53,  31,  31,  46,  44,  30,  30,  -7,  -7,  -7,
    13,  13,  -2,  -2,  23,  23,  24,  -21, -21, 27,  27,  47,  47,  47,  26,  14,  -33, -33, -33, -17, -17,
    3,   -29, 12,  -12, -31, -31, -31, 3,   3,   -24, -24, -44, -44, -30, -30, -28, -28, 23,  23,  6,   7,
    29,  8,   3,   4,   4,   20,  4,   23,  6,   3,   3,   4,   -1,  13,  9,   7,   5,   7,   9,   9,   -43,
    -43, -43, -68, -68, -68, -58, -58, -25, -29, -31, 6,   -1,  6,   0,   0,   0,   3,   3,   4,   2,   3,
    3,   -5,  -12, -12,
};
constexpr uint16_t kCount = sizeof(kDelta);

}  // namespace

uint16_t gen9_species_national(uint16_t internal) {
  uint16_t shift = (uint16_t)(internal - kFirst);
  if (internal < kFirst || shift >= kCount) return internal;
  return (uint16_t)(internal + kDelta[shift]);
}

uint16_t gen9_species_internal(uint16_t national) {
  if (national < kFirst) return national;
  for (uint16_t i = 0; i < kCount; i++)
    if ((uint16_t)(kFirst + i + kDelta[i]) == national) return (uint16_t)(kFirst + i);
  return national;
}
