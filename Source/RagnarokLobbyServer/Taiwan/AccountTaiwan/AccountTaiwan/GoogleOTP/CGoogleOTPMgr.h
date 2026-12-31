#pragma once

class CGoogleOTPMgr {
public:
  static CGoogleOTPMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;

  CGoogleOTPMgr();
  // INLINED
  virtual ~CGoogleOTPMgr() {
  }

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};
