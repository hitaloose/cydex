#include "SaveFormat.h"

#include "saves/gen1/Gen1Save.h"
#include "saves/gen2/Gen2Save.h"
#include "saves/gen3/Gen3Dex.h"
#include "saves/gen4/Gen4Save.h"
#include "saves/gen9/Gen9Save.h"

// O Gen2 vem antes do Gen1: os dois têm 32 KB, e o Gen2 confere mais (dois
// marcadores e um checksum de 16 bits contra 1 byte no Gen1).
static const SaveFormat *const kFormats[] = {
    &GEN2_SAVE_FORMAT,
    &GEN1_SAVE_FORMAT,
    &GEN3_SAVE_FORMAT,
    &GEN4_SAVE_FORMAT,
    &GEN9_SAVE_FORMAT,
};

const char *save_merge_dex(const SaveReader &r, DexStatus &out) {
  for (const SaveFormat *f : kFormats) {
    if (!f->detect(r)) continue;
    if (f->merge_dex(r, out)) return f->name;
  }
  return nullptr;
}

bool save_open(const SaveReader &r, SaveHandle *out) {
  for (const SaveFormat *f : kFormats) {
    if (!f->detect(r)) continue;
    out->format = f;
    out->reader = r;
    if (f->open(*out)) return true;
  }
  out->format = nullptr;
  return false;
}
