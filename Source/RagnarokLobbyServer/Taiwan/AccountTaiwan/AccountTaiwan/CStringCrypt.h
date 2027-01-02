#pragma once

#include "RagnarokLobbyServer/common/NStringCrypt.h"

struct CResult;

class CStringCrypt : public NStringCrypt {
public:
  CStringCrypt(unsigned long in_Seed, unsigned long in_Multiplier, unsigned long in_Adder, std::string in_Key);
  virtual ~CStringCrypt();

  CResult Decrypt(std::string in_Data);
};

static_assert(sizeof(CStringCrypt) == 0x28, "");
