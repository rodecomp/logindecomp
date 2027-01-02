#include "CStringCrypt.h"

// OFFSET: 0x00409029
// FUNCTION: fn_00332
CStringCrypt::CStringCrypt(unsigned long in_Seed, unsigned long in_Multiplier, unsigned long in_Adder, std::string in_Key)
  : NStringCrypt(in_Seed, in_Multiplier, in_Adder, in_Key) {
}

// OFFSET: 0x0040909A
// FUNCTION: fn_00333
CStringCrypt::~CStringCrypt() {
}
