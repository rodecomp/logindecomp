#pragma once

#include "RagnarokLobbyServer/common/NStringCrypt.h"

struct CResult;

class CStringCrypt : public NStringCrypt {
public:
  CStringCrypt(unsigned long in_1, unsigned long in_2, unsigned long in_3, std::string in_Key);
  virtual ~CStringCrypt();

  CResult fn_01144(std::string in_Data);
};

static_assert(sizeof(CStringCrypt) == 0x28, "");
