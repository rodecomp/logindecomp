#pragma once

#include <deque>

class CUserVerify {
public:
  class lcData {
  public:
    /* 0004 */ unsigned int m_AID;
    /* 0008 */ unsigned long m_time;

    // INLINED
    virtual ~lcData() {
    }
  };

  static CUserVerify* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::deque<lcData> m_queue;

  CUserVerify();
  virtual ~CUserVerify();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};
