#include "NStringCrypt.h"

#include <vector>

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
  unsigned long Modulate(unsigned long in_Value) {
    m_Seed = m_Seed * m_Multiplier + m_Adder;
    return in_Value ^ static_cast<unsigned char>(m_Seed);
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

// OFFSET: 0x0042127F
// FUNCTION: fn_01144
std::pair<bool, std::string> NStringCrypt::Decrypt(std::string in_Data) {
  if (in_Data.size() % 3 != 0) {
    return std::make_pair(false, "radix error");
  }

  CStringModulatorPseudoRandom modulator(m_Seed, m_Multiplier, m_Adder);
  std::vector<unsigned long> digits;

  for (std::string::iterator it = in_Data.begin(); it != in_Data.end(); ++it) {
    for (size_t i = 0; i < m_RadixTable.size(); ++i) {
      if (m_RadixTable[i] == *it) {
        digits.push_back(i);
        break;
      }
    }
  }

  std::string result;
  unsigned long radix = m_RadixTable.size() - 1;
  size_t count = digits.size() / 3;
  std::vector<unsigned long>::iterator digit = digits.begin();

  for (size_t i = 1; i <= count; ++i) {
    result += static_cast<char>(modulator.Modulate((digit[0] * radix + digit[1]) * radix + digit[2]));
    digit += 3;
  }

  return std::make_pair(true, result);
}
