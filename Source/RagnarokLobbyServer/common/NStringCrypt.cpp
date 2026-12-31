#include "NStringCrypt.h"

namespace {
class CStringModulatorPseudoRandom {
private:
  /* 0004 */ unsigned long m_Seed;
  /* 0008 */ unsigned long m_Multiplier;
  /* 000C */ unsigned long m_Adder;

public:
  // INLINED
  CStringModulatorPseudoRandom(unsigned long in_Seed, unsigned long in_Multiplier, unsigned long in_Adder)
    : m_Seed(in_Seed), m_Multiplier(in_Multiplier), m_Adder(in_Adder) {
  }

  virtual ~CStringModulatorPseudoRandom();

  // INLINED
  unsigned char GetNext() {
    m_Seed = m_Seed * m_Multiplier + m_Adder;
    return static_cast<unsigned char>(m_Seed);
  }
};

// OFFSET: 0x004211EE
// FUNCTION: fn_01140
CStringModulatorPseudoRandom::~CStringModulatorPseudoRandom() {
}
}

// OFFSET: 0x00421195
// FUNCTION: fn_01139
NStringCrypt::NStringCrypt(unsigned long in_Seed, unsigned long in_Multiplier, unsigned long in_Adder, std::string in_RadixTable)
  : m_Seed(in_Seed), m_Multiplier(in_Multiplier), m_Adder(in_Adder), m_RadixTable(in_RadixTable) {
}

// OFFSET: 0x004211F5
// FUNCTION: fn_01141
NStringCrypt::~NStringCrypt() {
}

