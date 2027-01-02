#pragma once

#include <string>

class CBSSAuthTokenMgr {
public:
  static CBSSAuthTokenMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;

  // INLINED
  CBSSAuthTokenMgr() {
    m_bOK = true;
  }
  // INLINED
  virtual ~CBSSAuthTokenMgr() {
  }

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  std::string GetAuthToken();
  void UpdateAuthToken(const unsigned int in_AID, const char* in_pToken);
};
