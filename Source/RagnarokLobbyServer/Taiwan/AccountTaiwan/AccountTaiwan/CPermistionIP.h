#pragma once

#include "RagnarokLobbyServer/common/NIPAddr.h"

#include <set>

class CPermistionIP {
public:
  static CPermistionIP* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  // INLINED
  static CPermistionIP* GetObj() {
    return m_cpSelf;
  }

  /* 0000 */ bool m_bOK;
  /* 0004 */ std::set<NIPAddr> m_Container;
  /* 000C */ bool m_bEnable;

  CPermistionIP();
  ~CPermistionIP();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }

  bool Insert(const NIPAddr in_IP);
  bool IsPermitted(const NIPAddr in_IP);
};
