#pragma once

#include <string>

class NStringCrypt {
protected:
  /* 0004 */ unsigned long m_Seed;
  /* 0008 */ unsigned long m_Multiplier;
  /* 000C */ unsigned long m_Adder;
  /* 0010 */ std::string m_RadixTable;

public:
  NStringCrypt(unsigned long in_Seed, unsigned long in_Multiplier, unsigned long in_Adder, std::string in_RadixTable);
  virtual ~NStringCrypt();
};

static_assert(sizeof(NStringCrypt) == 0x28, "");
