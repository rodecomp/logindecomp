#pragma once

#include <vector>

class NAsyncWorkPtr;
class NAsyncWorkRequestQueue;
class NAsyncWorkResponseQueue;
class NAsyncWorkThread;

class NAsyncWorkMgr {
public:
  /* 0004 */ bool m_bOK;
  /* 0008 */ NAsyncWorkRequestQueue* m_cpRequestQueue;
  /* 000C */ NAsyncWorkResponseQueue* m_cpResponseQueue;
  /* 0010 */ std::vector<NAsyncWorkThread*> m_ThreadContainer;
  /* 001C */ const unsigned int m_ThreadNum;

  NAsyncWorkMgr(const unsigned int in_ThreadNum);
  virtual void Process(const unsigned int in_MaxCnt);
  virtual ~NAsyncWorkMgr();

  bool Create(const unsigned int in_ThreadNum);
  void Destroy();
  void Push(NAsyncWorkPtr& in_WorkPtr);
  bool Start();
  void Stop();
};

static_assert(sizeof(NAsyncWorkMgr) == 0x20, "");
