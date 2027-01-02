#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <errno.h>
#include <new>
#include "RagnarokLobbyServer/Network3/Network.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/CriticalSection.h"

class CCompletionPort {
public:
  /* 0004 */ HANDLE m_hCompletionPort;
  /* 0008 */ CCriticalSection m_cs;
  /* 0020 */ volatile LONG m_lWorkingThreadNum;
  /* 0024 */ LONG m_lWorkerThreadNum;
  /* 0028 */ int m_nWorkerThreadNum;

  CCompletionPort();
  virtual ~CCompletionPort();

  bool Create(const int in_WorkerThreadNum);
  void Destroy();
  void WorkerThread(void* in_pParam);
  void* ScalarDeletingDestructor(unsigned char flags);
};

struct MemberThreadParam {
  /* 0000 */ CCompletionPort* pObj;
  /* 0004 */ void (CCompletionPort::*pFunc)(void*);
  /* 0008 */ void* pParam;
};

#pragma pack(push, 1)
struct CompletionOverlapped {
  /* 0000 */ OVERLAPPED overlapped;
  /* 0014 */ unsigned char type;
  /* 0015 */ char buffer[0x1000];
  /* 1015 */ DWORD m_dwTryBytes;
  /* 1019 */ DWORD m_dwTransferredBytes;
};
#pragma pack(pop)

class CStream {
public:
  /* 0000 */ char hiddenMembers_0000[0x4];
  /* 0004 */ bool m_bLog;
  /* 0005 */ char padding_0005[0x3];
  /* 0008 */ SOCKET m_socket;
  /* 000C */ volatile LONG m_lRefCount;
  /* 0010 */ unsigned long m_IP;
  /* 0014 */ bool m_bActive;
  /* 0018 */ DWORD m_dwCloseDelay;
  /* 001C */ DWORD m_dwLastTime;
  /* 0020 */ char hiddenMembers_0020[0x2084];
  /* 20A4 */ CRITICAL_SECTION m_cs;

  void Close(const char* file, int line, int closeDelay);
  bool HandleIo(OVERLAPPED* overlapped, DWORD bytesTransferred);
};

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

// OFFSET: 0x00441857
// FUNCTION: fn_02001
void* CCompletionPort::ScalarDeletingDestructor(unsigned char flags) {
  this->CCompletionPort::~CCompletionPort();
  if (flags & 1) {
    ::operator delete(this, sizeof(CCompletionPort));
  }
  return this;
}

// OFFSET: 0x00441879
// FUNCTION: fn_02002
bool CCompletionPort::Create(const int in_WorkerThreadNum) {
  if (in_WorkerThreadNum <= 0) {
    return false;
  }

  m_nWorkerThreadNum = in_WorkerThreadNum;
  if (m_hCompletionPort != INVALID_HANDLE_VALUE) {
    CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 36, "%s - CreateIoCompletionPort fail! already Created", "CCompletionPort::Create");
    return false;
  }

  m_hCompletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
  if (m_hCompletionPort == nullptr) {
    CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 44, "%s - CreateIoCompletionPort failed! gle - %d", "CCompletionPort::Create", GetLastError());
    return false;
  }

  for (int i = 0; i < m_nWorkerThreadNum; ++i) {
    int* pThreadIndex = new int;
    if (pThreadIndex == nullptr) {
      CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 55, "%s - not enough memory!", "CCompletionPort::Create");
      return false;
    }

    *pThreadIndex = i;
    if (CreateMemberThread(this, &CCompletionPort::WorkerThread, pThreadIndex) == static_cast<uintptr_t>(-1)) {
      if (errno == EAGAIN) {
        CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 65, "CreateMemberThread<CCompletionPort> fail! errno EAGAIN(%d)", errno);
      } else if (errno == EINVAL) {
        CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 71, "CreateMemberThread<CCompletionPort> fail! errno EINVAL(%d)", errno);
      } else {
        CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 77, "CreateMemberThread<CCompletionPort> fail! errno %d", errno);
      }
      return false;
    }
  }

  int waitCount = 0;
  while (m_lWorkerThreadNum < m_nWorkerThreadNum) {
    Sleep(500);
    ++waitCount;
    if (waitCount >= 6) {
      CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 91, "%s - Worker Thread Create failed", "CCompletionPort::Create");
      Destroy();
      return false;
    }
  }
  return true;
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

// OFFSET: 0x00441ABE
// FUNCTION: fn_02005
void CCompletionPort::WorkerThread(void* in_pParam) {
  delete static_cast<int*>(in_pParam);
  InterlockedIncrement(&m_lWorkerThreadNum);
  InterlockedIncrement(&m_lWorkingThreadNum);

  DWORD dwTransferredBytes;
  CStream* pStream;
  OVERLAPPED* pOverlapped;
  while (true) {
    InterlockedDecrement(&m_lWorkingThreadNum);
    BOOL bResult = GetQueuedCompletionStatus(m_hCompletionPort, &dwTransferredBytes, reinterpret_cast<PULONG_PTR>(&pStream), &pOverlapped, INFINITE);
    DWORD dwLastError = GetLastError();
    InterlockedIncrement(&m_lWorkingThreadNum);

    if (bResult == FALSE) {
      if (pOverlapped == nullptr) {
        CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 154, "%s - ov null, GQCS fail gle %d", "CCompletionPort::WorkerThread", dwLastError);
        continue;
      }

      if (pStream->m_bLog) {
        unsigned long ip = pStream->m_IP;
        char address[100];
        memset(address, 0, sizeof(address));
        CNetwork::m_cpSelf->IPToString(ip, address);
        CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 166, "%s closed %s/%s GLE: %d wsagle: %u", address, "CCompletionPort::WorkerThread", "GetQueuedCompletionStatus returned false", dwLastError, WSAGetLastError());
      }
      pStream->Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\completionport.cpp", 170, 0);
      InterlockedDecrement(&pStream->m_lRefCount);
      continue;
    }

    if (dwTransferredBytes == 0 && pStream == nullptr) {
      delete reinterpret_cast<CompletionOverlapped*>(pOverlapped);
      break;
    }
    pStream->HandleIo(pOverlapped, dwTransferredBytes);
  }

  InterlockedDecrement(&m_lWorkingThreadNum);
  InterlockedDecrement(&m_lWorkerThreadNum);
}

