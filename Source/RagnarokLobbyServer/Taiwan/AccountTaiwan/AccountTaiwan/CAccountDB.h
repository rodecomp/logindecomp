#pragma once

class CAccountDB {
public:
  static CAccountDB* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;

  // INLINED
  CAccountDB() {
    m_bOK = true;
  }
  // INLINED
  virtual ~CAccountDB() {
  }

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};
