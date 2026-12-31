#pragma once

#include <deque>

class CUserVerify {
public:
  class lcData {
  public:
    /* 0004 */ unsigned int m_AID;
    /* 0008 */ unsigned long m_time;

    // INLINED
    lcData(const unsigned int in_AID, const unsigned long in_time) : m_AID(in_AID), m_time(in_time) {
    }
    // OFFSET: 0x00409BD4
    // FUNCTION: fn_00369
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
  void fn_00374();
  void UpdateUserVerify(const unsigned int in_AID, const int in_VerifyTime);
};
