#pragma once

class NIPAddr {
public:
  /* 0004 */ unsigned long m_IPAddr;

  NIPAddr();
  virtual ~NIPAddr();

  // INLINED
  operator unsigned long() const {
    return m_IPAddr;
  }
};
