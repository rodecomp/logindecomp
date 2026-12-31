#include <windows.h>

class CCompletionPort {
public:
  /* 0004 */ HANDLE m_hCompletionPort;
  /* 0008 */ CRITICAL_SECTION m_cs;
  /* 0020 */ volatile LONG m_lWorkingThreadNum;
  /* 0024 */ volatile LONG m_lWorkerThreadNum;
  /* 0028 */ int m_nWorkerThreadNum;

  virtual ~CCompletionPort();
};

struct MemberThreadParam {
  /* 0000 */ CCompletionPort* pObj;
  /* 0004 */ void (CCompletionPort::*pFunc)(void*);
  /* 0008 */ void* pParam;
};

// OFFSET: 0x00441A90
// FUNCTION: fn_02004
unsigned int WINAPI MemberThreadProc(void* lpParam) {
  MemberThreadParam* p = static_cast<MemberThreadParam*>(lpParam);
  MemberThreadParam param = *p;
  delete p;
  (param.pObj->*param.pFunc)(param.pParam);
  return 0;
}
