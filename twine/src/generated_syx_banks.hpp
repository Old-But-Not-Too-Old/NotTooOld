// FICHIER GENERE par scripts/generate_syx_banks.py - NE PAS MODIFIER.
#ifndef FM6_GENERATED_SYX_BANKS_HPP_
#define FM6_GENERATED_SYX_BANKS_HPP_

#include <stdint.h>

namespace fm6banks {

const int kMaxBanks = 12;
const int kPatchesPerBank = 32;
const int kBankBytes = 4096;
const int kPatchNameBytes = 11;      // 10 caracteres + '\0'
const int kBankNameBytes = 32;
const int kSourceNameBytes = 64;

extern const int kLoadedBankCount;                       // nombre d'emplacements non vides
extern const bool kBankLoaded[kMaxBanks];
extern const char kBankNames[kMaxBanks][kBankNameBytes];
extern const char kBankSources[kMaxBanks][kSourceNameBytes];   // fichier d'origine
extern const char kPatchNames[kMaxBanks][kPatchesPerBank][kPatchNameBytes];
extern const uint8_t kBankData[kMaxBanks][kBankBytes];   // 32 voix DX7 packees par banque

}  // namespace fm6banks

#endif  // FM6_GENERATED_SYX_BANKS_HPP_
