#pragma once

#include <windows.h>
#include <vector>

class NNetworkWorkThread;

class NNetworkMgr {
public:
  static NNetworkMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ HANDLE m_hCompletionPort;
  /* 000C */ const int m_threadCount;
  /* 0010 */ std::vector<NNetworkWorkThread*> m_threads;

  NNetworkMgr();
  virtual ~NNetworkMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  // INLINED
  HANDLE GetCompletionPort() const {
    return m_hCompletionPort;
  }
  bool Create();
  void Destroy();
  bool Start();
  void Stop();
  void* ScalarDeletingDestructor(unsigned char flags);
};

static_assert(sizeof(NNetworkMgr) == 0x1C, "");
