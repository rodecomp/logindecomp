#pragma once

#include <string>

class NRecycleObject {
public:
  /* 0004 */ const std::string m_Name;

  // OFFSET: 0x0040DF76
  // FUNCTION: fn_00507
  NRecycleObject(const std::string in_Name) : m_Name(in_Name) {
  }
  virtual void Init() = 0;
  // OFFSET: 0x0040E06F
  // FUNCTION: fn_00510
  virtual ~NRecycleObject() {
  }

  // OFFSET: 0x00411756
  // FUNCTION: fn_00623
  const std::string GetName() const {
    return m_Name;
  }
};

static_assert(sizeof(NRecycleObject) == 0x1C, "");
