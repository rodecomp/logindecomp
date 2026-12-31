#include <windows.h>
#include <timeapi.h>
#include <stddef.h>

class CStream {
public:
  /* 0000 */ char unknown_0000[0xC];
  /* 000C */ volatile LONG m_lRefCount;
  /* 0010 */ unsigned long m_IP;
  /* 0014 */ bool m_bActive;
  /* 0018 */ DWORD m_dwCloseDelay;
  /* 001C */ DWORD m_dwLastTime;
  /* 0020 */ char unknown_0020[0x105C];
  /* 107C */ bool m_bSending;
  /* 107D */ char unknown_107D[0x1027];
  /* 20A4 */ CRITICAL_SECTION m_cs;

  void Close(const char* file, int line, DWORD delay);
  void InternalClose(const char* file, int line);
  void UpdateLastTime();
};

class CStreamSession {
public:
  /* 0004 */ CRITICAL_SECTION m_cs;
  /* 001C */ char unknown_001C[0x10];
  /* 002C */ int unknown_002C;
  /* 0030 */ int m_connected;

  virtual void Slot0() = 0;
  virtual void Slot1() = 0;
  virtual void Slot2() = 0;
  virtual bool OnRecv(char* buffer, int* processed) = 0;
  virtual void Slot4() = 0;
  virtual void OnClose(const char* file, int line) = 0;

  void Close(const char* file, int line);
};

static_assert(offsetof(CStream, m_cs) == 0x20A4, "");
static_assert(offsetof(CStreamSession, m_connected) == 0x30, "");

class CSubRef {
public:
  /* 0000 */ CStream* m_pStream;

  ~CSubRef();
};

class CPacketQueue {
public:
  /* 0000 */ int m_nCapacity;
  /* 0004 */ char* m_pBuf;
  /* 0008 */ int m_nFront;
  /* 000C */ int m_nRear;
  /* 0010 */ int m_nSize;
  /* 0014 */ CRITICAL_SECTION m_cs;

  bool Empty();
};

// OFFSET: 0x00441C17
// FUNCTION: fn_02006
CSubRef::~CSubRef() {
  InterlockedDecrement(&m_pStream->m_lRefCount);
}

// OFFSET: 0x00441C70
// FUNCTION: fn_02008
bool CPacketQueue::Empty() {
  EnterCriticalSection(&m_cs);
  bool bEmpty = (m_nSize == 0);
  LeaveCriticalSection(&m_cs);
  return bEmpty;
}

// OFFSET: 0x004426DF
// FUNCTION: fn_02013
void CStream::UpdateLastTime() {
  EnterCriticalSection(&m_cs);
  m_dwLastTime = timeGetTime();
  LeaveCriticalSection(&m_cs);
}

// OFFSET: 0x00442703
// FUNCTION: fn_02014
void CStreamSession::Close(const char* file, int line) {
  EnterCriticalSection(&m_cs);
  if (m_connected) {
    m_connected = 0;
    LeaveCriticalSection(&m_cs);
    OnClose(file, line);
  } else {
    LeaveCriticalSection(&m_cs);
  }
  unknown_002C = 0;
}

// OFFSET: 0x00441C20
// FUNCTION: fn_02007
void CStream::Close(const char* file, int line, DWORD delay) {
  EnterCriticalSection(&m_cs);
  if (!delay) {
    InternalClose(file, line);
  } else {
    m_dwLastTime = timeGetTime();
    m_dwCloseDelay = delay;
    m_bActive = false;
    m_bSending = false;
  }
  LeaveCriticalSection(&m_cs);
}
