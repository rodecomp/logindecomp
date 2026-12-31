#pragma once

#include "RagnarokLobbyServer/common/NIPAddr.h"

#include <map>
#include <string>
#include <vector>

class CConnectionIPRestriction {
public:
  static CConnectionIPRestriction* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  // INLINED
  static CConnectionIPRestriction* GetObj() {
    return m_cpSelf;
  }

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::map<std::string, std::vector<NIPAddr>> m_Container;

  CConnectionIPRestriction();
  virtual ~CConnectionIPRestriction();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }

  bool Insert(const std::string in_ID, const NIPAddr in_IP);
  bool IsPermitted(const std::string in_ID, const NIPAddr in_IP);
};
