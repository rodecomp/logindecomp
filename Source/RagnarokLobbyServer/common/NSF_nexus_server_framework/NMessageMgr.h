#pragma once

#include <windows.h>
#include <map>

class NInter;

class NMessageMgr {
public:
  static NMessageMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ CRITICAL_SECTION m_CS;
  /* 001C */ bool m_bOK;
  /* 0020 */ std::map<unsigned int, NInter* const> m_ObjContainer;

  NMessageMgr();
  virtual ~NMessageMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Insert(const unsigned int in_hID, NInter* in_cpInter);
  bool Post(const unsigned int in_ToInter, const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  void Remove(const unsigned int in_hID, NInter* in_cpInter);
};

static_assert(sizeof(NMessageMgr) == 0x28, "");
