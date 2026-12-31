#include <windows.h>

class CStream {
public:
  /* 0000 */ char unknown_0000[0xC];
  /* 000C */ volatile LONG m_lRefCount;
};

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
