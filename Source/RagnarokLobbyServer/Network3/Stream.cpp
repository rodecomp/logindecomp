#include <winsock2.h>
#include <windows.h>
#include <timeapi.h>
#include <stddef.h>
#include <string.h>
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"

class CStreamSession;

#pragma pack(push, 1)
struct OVERLAPPEDEX {
  /* 0000 */ OVERLAPPED overlapped;
  /* 0014 */ unsigned char type;
  /* 0015 */ char buffer[0x1000];
  /* 1015 */ DWORD m_dwTryBytes;
  /* 1019 */ DWORD m_dwTransferredBytes;
};
#pragma pack(pop)

static_assert(sizeof(OVERLAPPEDEX) == 0x101D, "");

class CPacketQueue {
public:
  /* 0000 */ int m_nCapacity;
  /* 0004 */ char* m_pBuf;
  /* 0008 */ int m_nFront;
  /* 000C */ int m_nRear;
  /* 0010 */ int m_nSize;
  /* 0014 */ CRITICAL_SECTION m_cs;

  bool Empty();
  int fn_03228();
  bool fn_03229(char* out_pBuffer, int in_Size);
  bool fn_03230(int in_Size);
};

class CStream {
public:
  /* 0000 */ char unknown_0000[0x4];
  /* 0004 */ bool m_bLog;
  /* 0005 */ char unknown_0005[0x3];
  /* 0008 */ SOCKET m_socket;
  /* 000C */ volatile LONG m_lRefCount;
  /* 0010 */ unsigned long m_IP;
  /* 0014 */ bool m_bActive;
  /* 0018 */ DWORD m_dwCloseDelay;
  /* 001C */ DWORD m_dwLastTime;
  /* 0020 */ char unknown_0020[0x4];
  /* 0024 */ int m_nRecvBufSize;
  /* 0028 */ char* m_pRecvBuf;
  /* 002C */ int m_nRecvPos;
  /* 0030 */ OVERLAPPEDEX m_ovRecv;
  /* 1050 */ CPacketQueue m_SendQueue;
  /* 107C */ bool m_bSending;
  /* 107D */ OVERLAPPEDEX m_ovSend;
  /* 209C */ CStreamSession* m_pSession;
  /* 20A0 */ int unknown_20A0;
  /* 20A4 */ CRITICAL_SECTION m_cs;

  void Close(const char* file, int line, DWORD delay);
  void InternalClose(const char* file, int line);
  bool HandleIo(OVERLAPPEDEX* overlapped, DWORD bytesTransferred);
  bool OnRecv(OVERLAPPEDEX* overlapped, DWORD bytesTransferred);
  bool OnSendCompleted(OVERLAPPEDEX* overlapped, DWORD bytesTransferred);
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

class CSubRef {
public:
  /* 0000 */ CStream* m_pStream;

  ~CSubRef();
};

class CNetwork {
public:
  static CNetwork* m_cpSelf;

  int fn_03227(const unsigned long in_IP, char* out_pBuffer);
};

static_assert(offsetof(CStream, m_SendQueue) == 0x1050, "");
static_assert(offsetof(CStream, m_ovSend) == 0x107D, "");
static_assert(offsetof(CStream, m_pSession) == 0x209C, "");
static_assert(offsetof(CStream, m_cs) == 0x20A4, "");
static_assert(offsetof(CStreamSession, m_connected) == 0x30, "");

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
  if (!delay) {
    EnterCriticalSection(&m_cs);
    InternalClose(file, line);
    LeaveCriticalSection(&m_cs);
  } else {
    EnterCriticalSection(&m_cs);
    m_dwLastTime = timeGetTime();
    m_dwCloseDelay = delay;
    m_bActive = false;
    m_bSending = false;
    LeaveCriticalSection(&m_cs);
  }
}

// OFFSET: 0x00441C93
// FUNCTION: fn_02009
bool CStream::HandleIo(OVERLAPPEDEX* overlapped, DWORD bytesTransferred) {
  bool result = false;
  switch (overlapped->type) {
    case 1:
      result = OnRecv(overlapped, bytesTransferred);
      break;
    case 2:
      result = OnSendCompleted(overlapped, bytesTransferred);
      break;
  }
  return result;
}

// OFFSET: 0x00441CC7
// FUNCTION: fn_02010
void CStream::InternalClose(const char* file, int line) {
  if (m_socket != INVALID_SOCKET) {
    m_bSending = false;
    m_pSession->Close(file, line);
    SOCKET socket = m_socket;
    m_socket = INVALID_SOCKET;
    unknown_20A0 = 0;
    if (closesocket(socket) != 0) {
      const char* ip = fn_01133(NIPAddr(m_IP));
      CCriticalErrorLog* log = CCriticalErrorLog::m_cpSelf;
      log->WriteFmt(
        file, line, "%s - closesocket error, wsagle - %d, %s",
        "CStream::InternalClose", WSAGetLastError(), ip);
    }
    m_dwLastTime = 0;
    m_dwCloseDelay = 0;
    m_bActive = false;
    m_IP = 0;
    InterlockedDecrement(&m_lRefCount);
  }
}

// OFFSET: 0x00441D6C
// FUNCTION: fn_02011
bool CStream::OnRecv(OVERLAPPEDEX* overlapped, DWORD bytesTransferred) {
  CSubRef subRef = { this };
  if (bytesTransferred == 0) {
    if (m_bLog) {
      char szIP[100] = {0};
      CNetwork::m_cpSelf->fn_03227(m_IP, szIP);
      CCriticalErrorLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 257,
        "closed %s) func %s, reason %s", szIP, "CStream::OnRecv", "dwTransferredBytes==0");
    }
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 258, 0);
    return false;
  }
  UpdateLastTime();
  m_nRecvPos += bytesTransferred;
  if (m_nRecvPos > m_nRecvBufSize) {
    if (m_bLog) {
      char szIP[100] = {0};
      CNetwork::m_cpSelf->fn_03227(m_IP, szIP);
      CCriticalErrorLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 267,
        "closed %s) func %s, reason %s", szIP, "CStream::OnRecv", "m_nRecvPos>RECV_BUF_SIZE");
    }
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 268, 0);
    return false;
  }
  int processed_len = m_nRecvPos;
  if (!m_pSession->OnRecv(m_pRecvBuf, &processed_len)) {
    if (m_bLog) {
      char szIP[100] = {0};
      CNetwork::m_cpSelf->fn_03227(m_IP, szIP);
      CCriticalErrorLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 278,
        "closed %s) func %s, reason %s", szIP, "CStream::OnRecv", "!m_pProcess->OnRecv(m_pRecvBuf,&processed_len)");
    }
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 279, 0);
    return false;
  }
  if (processed_len < 0 || processed_len > m_nRecvPos) {
    if (m_bLog) {
      char szIP[100] = {0};
      CNetwork::m_cpSelf->fn_03227(m_IP, szIP);
      CCriticalErrorLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 284,
        "closed %s) func %s, reason %s", szIP, "CStream::OnRecv", "processed_len<0||processed_len>m_nRecvPos");
    }
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 285, 0);
    return false;
  }
  if (processed_len == 0) {
    if (m_nRecvPos >= m_nRecvBufSize) {
      if (m_bLog) {
        char szIP[100] = {0};
        CNetwork::m_cpSelf->fn_03227(m_IP, szIP);
        CCriticalErrorLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 290,
          "closed %s) func %s, reason %s", szIP, "CStream::OnRecv", "processed_len==0&&m_nRecvPos>=RECV_BUF_SIZE");
      }
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 291, 0);
      return false;
    }
  } else if (processed_len > 0) {
    int remaining = m_nRecvPos - processed_len;
    if (remaining <= 0) {
      m_nRecvPos = 0;
    } else {
      memmove(m_pRecvBuf, m_pRecvBuf + processed_len, remaining);
      m_nRecvPos = remaining;
    }
  }
  memset(&m_ovRecv, 0, sizeof(m_ovRecv));
  WSABUF wsabuf;
  wsabuf.buf = m_pRecvBuf + m_nRecvPos;
  wsabuf.len = m_nRecvBufSize - m_nRecvPos;
  DWORD flags = 0;
  DWORD bytesRecvd = 0;
  m_ovRecv.type = 1;
  m_ovRecv.m_dwTryBytes = wsabuf.len;
  m_ovRecv.m_dwTransferredBytes = 0;
  if (WSARecv(m_socket, &wsabuf, 1, &bytesRecvd, &flags, &m_ovRecv.overlapped, NULL) == SOCKET_ERROR) {
    if (WSAGetLastError() != WSA_IO_PENDING) {
      if (m_bLog) {
        char szIP[100] = {0};
        CNetwork::m_cpSelf->fn_03227(m_IP, szIP);
        CCriticalErrorLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 321,
          "closed %s) func %s, reason %s", szIP, "CStream::OnRecv", "WSAGetLastError()!=WSA_IO_PENDING");
      }
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 322, 0);
      return false;
    }
  }
  InterlockedIncrement(&m_lRefCount);
  return true;
}

