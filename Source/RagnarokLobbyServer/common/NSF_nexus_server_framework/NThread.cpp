#include "NThread.h"

#include <process.h>

// OFFSET: 0x00419A53
// FUNCTION: fn_00966
static void SetThreadName(DWORD in_ThreadID, const char* in_Name) {
#pragma pack(push, 8)
  struct THREADNAME_INFO {
    DWORD dwType;
    LPCSTR szName;
    DWORD dwThreadID;
    DWORD dwFlags;
  };
#pragma pack(pop)

  THREADNAME_INFO info;
  info.dwType = 0x1000;
  info.szName = in_Name;
  info.dwThreadID = in_ThreadID;
  info.dwFlags = 0;

  __try {
    RaiseException(0x406D1388, 0, sizeof(info) / sizeof(ULONG_PTR), reinterpret_cast<ULONG_PTR*>(&info));
  } __except (EXCEPTION_EXECUTE_HANDLER) {
  }
}

// OFFSET: 0x0041998B
// FUNCTION: fn_00963
bool NThread::Begin() {
  if (m_hThread != nullptr || m_State != STATE_NONE) {
    return false;
  }

  m_hThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, ThreadFunctionCaller, this, CREATE_SUSPENDED, &m_ThreadID));
  if (m_hThread == nullptr) {
    return false;
  }

  ResumeThread(m_hThread);
  m_State = STATE_RUN;
  SetThreadName(m_ThreadID, m_Name.c_str());
  return true;
}

// OFFSET: 0x004199E4
// FUNCTION: fn_00964
void NThread::End() {
  switch (m_State) {
  case STATE_NONE:
    return;
  case STATE_SUSPEND:
    this->Resume();
  case STATE_RUN:
    this->PostThreadQuitMessage();
    WaitForSingleObject(m_hThread, 3000);
  case STATE_END:
    if (m_hThread != nullptr) {
      CloseHandle(m_hThread);
      m_hThread = nullptr;
    }
    m_State = STATE_NONE;
    break;
  }
}

// OFFSET: 0x00419A33
// FUNCTION: fn_00965
void NThread::Resume() {
  if (m_State != STATE_SUSPEND) {
    return;
  }
  if (ResumeThread(m_hThread) != static_cast<DWORD>(-1)) {
    m_State = STATE_RUN;
  }
}

// OFFSET: 0x00419AAC
// FUNCTION: fn_00967
unsigned int __stdcall NThread::ThreadFunctionCaller(void* in_pParam) {
  NThread* thread = static_cast<NThread*>(in_pParam);
  unsigned int result = thread->ThreadFunction();
  thread->m_State = STATE_END;
  return result;
}

// OFFSET: 0x00419AC6
// FUNCTION: fn_00968
bool NThread::isRunning() {
  return WaitForSingleObject(m_hThread, 0) != WAIT_OBJECT_0;
}

// OFFSET: 0x004198BF
// FUNCTION: fn_00960
NThread::NThread(const std::string in_Name) : m_State(STATE_NONE), m_Name(in_Name) {
  m_hThread = nullptr;
  m_ThreadID = 0;
  m_bOK = true;
}

// OFFSET: 0x00419917
// FUNCTION: fn_00961
NThread::~NThread() {
  this->End();
}
