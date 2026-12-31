#pragma once

#include <windows.h>
#include <list>

class NStreamObject;

class NStreamObjectMgr {
public:
  static NStreamObjectMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::list<NStreamObject*> m_freeList;
  /* 0010 */ CRITICAL_SECTION m_CS;

  NStreamObjectMgr();
  virtual ~NStreamObjectMgr();
  void* ScalarDeletingDestructor(unsigned char flags);

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  NStreamObject* Alloc(int in_recvSize, int in_sendSize);
  void Free(NStreamObject* in_stream);
};

static_assert(sizeof(NStreamObjectMgr) == 0x28, "");
