#pragma once

#include <string>

class NIPAddr {
public:
  /* 0004 */ unsigned long m_IPAddr;

  NIPAddr(const unsigned long in_IP);
  NIPAddr(const std::string in_IP);
  NIPAddr();
  virtual ~NIPAddr();

  void SetIPAddr(const std::string in_IP);

  // INLINED
  operator unsigned long() const {
    return m_IPAddr;
  }
};

const char* fn_01133(const NIPAddr in_IP);

const char* NIPAddrcnv(const NIPAddr in_IPAddr);
