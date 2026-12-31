#pragma once

class CNetwork {
public:
  static CNetwork* m_cpSelf;

  int IPToString(const unsigned long in_IP, char* out_pBuffer);
};
