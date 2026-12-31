#pragma once

#include <string>

class NStringCrypt {
public:
  /* 0004 */ unsigned long m_unknown_0004;
  /* 0008 */ unsigned long m_unknown_0008;
  /* 000C */ unsigned long m_unknown_000C;
  /* 0010 */ std::string m_unknown_0010;

  NStringCrypt(unsigned long in_1, unsigned long in_2, unsigned long in_3, std::string in_Key);
  virtual ~NStringCrypt();
};

static_assert(sizeof(NStringCrypt) == 0x28, "");
