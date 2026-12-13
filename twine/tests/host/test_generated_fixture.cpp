// Verifie le code genere a partir des fixtures de tests/py/make_fixtures.py
// (compilation sous -std=c++11 : trigraphes, echappements, tailles, noms).
#include <cstdio>
#include <cstring>

#include "generated_syx_banks.hpp"

static int g_fail = 0;
#define CHECK(cond)                                                          \
  do {                                                                       \
    if (!(cond)) { std::printf("ECHEC %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } \
  } while (0)

static void testGeneratedBanks() {
  using namespace fm6banks;
  CHECK(kMaxBanks == 12 && kPatchesPerBank == 32 && kBankBytes == 4096);
  CHECK(kLoadedBankCount == 6);
  const bool expected[12] = {true, true, true, true, true, false, false, false,
                             false, true, false, false};
  for (int i = 0; i < 12; ++i) CHECK(kBankLoaded[i] == expected[i]);
  CHECK(std::strcmp(kBankNames[0], "first") == 0);
  CHECK(std::strcmp(kBankNames[3], "multi (1/2)") == 0);
  CHECK(std::strcmp(kBankNames[5], "(empty)") == 0);
  CHECK(std::strcmp(kBankSources[1], "02_second.syx") == 0);
  CHECK(std::strcmp(kPatchNames[0][0], "F01") == 0);
  CHECK(std::strcmp(kPatchNames[3][31], "M32") == 0);
  CHECK(std::strcmp(kPatchNames[4][0], "N01") == 0);
  CHECK(std::strcmp(kPatchNames[9][0], "A?\?/B") == 0);
  CHECK(std::strcmp(kPatchNames[9][1], "Q\"uote\\") == 0);
  CHECK(std::strcmp(kPatchNames[9][2], "ctl  x") == 0);
  CHECK(std::strcmp(kPatchNames[9][3], "") == 0);
  CHECK(std::strcmp(kPatchNames[5][0], "") == 0);
  // Les octets de nom sont bien ceux des donnees.
  CHECK(kBankData[0][118] == 'F' && kBankData[0][119] == '0' && kBankData[0][120] == '1');
  CHECK(kBankData[0][128 + 118] == 'F' && kBankData[0][128 + 119] == '0' && kBankData[0][128 + 120] == '2');
  bool allZero = true;
  for (int i = 0; i < kBankBytes; ++i) allZero = allZero && kBankData[5][i] == 0;
  CHECK(allZero);
  bool any = false;
  for (int i = 0; i < kBankBytes; ++i) any = any || kBankData[1][i] != 0;
  CHECK(any);
}

int main() {
  testGeneratedBanks();
  if (g_fail) { std::printf("%d echec(s)\n", g_fail); return 1; }
  std::printf("test_generated_fixture : OK\n");
  return 0;
}
