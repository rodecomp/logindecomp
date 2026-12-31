#include <windows.h>
#include <process.h>
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/CriticalSection.h"

class CCompletionPort {
public:
  /* 0004 */ HANDLE m_hCompletionPort;
  /* 0008 */ CCriticalSection m_cs;
  /* 0020 */ volatile LONG m_lWorkingThreadNum;
  /* 0024 */ volatile LONG m_lWorkerThreadNum;
  /* 0028 */ int m_nWorkerThreadNum;

  CCompletionPort();
  virtual ~CCompletionPort();

  void Destroy();
};

struct MemberThreadParam {
  /* 0000 */ CCompletionPort* pObj;
  /* 0004 */ void (CCompletionPort::*pFunc)(void*);
  /* 0008 */ void* pParam;
};

#pragma pack(push, 1)
struct CompletionOverlapped {
  /* 0000 */ OVERLAPPED overlapped;
  /* 0014 */ char unknown_0014[0x1009];
};
#pragma pack(pop)

unsigned int WINAPI MemberThreadProc(void* lpParam);

// OFFSET: 0x0044178E
// FUNCTION: fn_01998
uintptr_t CreateMemberThread(CCompletionPort* obj, void (CCompletionPort::*func)(void*), void* param) {
  MemberThreadParam* thread = new MemberThreadParam;
  thread->pObj = obj;
  thread->pFunc = func;
  thread->pParam = param;
  return _beginthreadex(nullptr, 0, MemberThreadProc, thread, 0, nullptr);
}

// OFFSET: 0x004417BF
// FUNCTION: fn_01999
CCompletionPort::CCompletionPort() {
  m_hCompletionPort = INVALID_HANDLE_VALUE;
  m_lWorkingThreadNum = 0;
  m_lWorkerThreadNum = 0;
  m_nWorkerThreadNum = 0;
}

// OFFSET: 0x00441803
// FUNCTION: fn_02000
CCompletionPort::~CCompletionPort() {
  this->Destroy();
}

// OFFSET: 0x004419E9
// FUNCTION: fn_02003
void CCompletionPort::Destroy() {
  int waitCount = 0;
  if (m_hCompletionPort == INVALID_HANDLE_VALUE) {
    return;
  }

  for (int i = 0; i < m_nWorkerThreadNum; ++i) {
    CompletionOverlapped* overlapped = new CompletionOverlapped;
    memset(overlapped, 0, sizeof(OVERLAPPED));
    if (PostQueuedCompletionStatus(m_hCompletionPort, 0, 0, &overlapped->overlapped) == FALSE) {
      CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 111, "%s - PostQueuedCompletionStatus failed! gle %d", "CCompletionPort::Destroy", GetLastError());
    }
  }

  while (m_lWorkerThreadNum > 0) {
    Sleep(100);
    ++waitCount;
    if (waitCount >= 40) {
      break;
    }
  }

  CloseHandle(m_hCompletionPort);
  m_hCompletionPort = INVALID_HANDLE_VALUE;
}

// OFFSET: 0x00441A90
// FUNCTION: fn_02004
unsigned int WINAPI MemberThreadProc(void* lpParam) {
  MemberThreadParam* p = static_cast<MemberThreadParam*>(lpParam);
  MemberThreadParam param = *p;
  delete p;
  (param.pObj->*param.pFunc)(param.pParam);
  return 0;
}
