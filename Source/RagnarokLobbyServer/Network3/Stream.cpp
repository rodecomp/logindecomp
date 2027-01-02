#include <winsock2.h>
#include <windows.h>
#include <timeapi.h>
#include <stddef.h>
#include <string.h>
#include "RagnarokLobbyServer/Network3/Network.h"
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
  int GetSize();
  int Peek(char* out_pBuffer, int in_Size);
  bool RemoveFrontData(int in_Size);
};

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
  /* 0020 */ char unknown_0020[0x4];
  /* 0024 */ int m_nRecvBufSize;
  /* 0028 */ char* m_pRecvBuf;
  /* 002C */ int m_nRecvPos;
  /* 0030 */ OVERLAPPEDEX m_ovRecv;
  /* 1050 */ CPacketQueue m_SendQueue;
  /* 107C */ bool m_bSending;
  /* 107D */ OVERLAPPEDEX m_ovSend;
  /* 209C */ CStreamSession* m_pSession;
  /* 20A0 */ int m_nSessionID;
  /* 20A4 */ CRITICAL_SECTION m_cs;

  void Close(const char* file, int line, DWORD delay);
  void InternalClose(const char* file, int line);
  bool HandleIo(OVERLAPPEDEX* overlapped, DWORD bytesTransferred);
  bool OnRecv(OVERLAPPEDEX* overlapped, DWORD bytesTransferred);
  bool OnSendCompleted(OVERLAPPEDEX* overlapped, DWORD bytesTransferred);
  void UpdateLastTime();
  void LogClose(unsigned long ip, const char* function, const char* reason, int line);
};

class CStreamSession {
public:
  /* 0004 */ CRITICAL_SECTION m_cs;
  /* 001C */ char m_szIP[0x10];
  /* 002C */ int m_IP;
  /* 0030 */ int m_connected;

  virtual ~CStreamSession() = 0;
  virtual bool CloseOuter(DWORD dwSessionID, DWORD dwTime) = 0;
  virtual void Send(char* in_pBuf, DWORD in_dwLen, DWORD in_dwSessionID, bool in_bBroadCast) = 0;
  virtual bool OnRecv(char* buffer, int* processed) = 0;
  virtual bool OnConnect() = 0;
  virtual void OnClose(const char* file, int line) = 0;

  void Close(const char* file, int line);
};

class CSubRef {
public:
  /* 0000 */ CStream* m_pStream;

  inline ~CSubRef();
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

// OFFSET: 0x00470EA3
// FUNCTION: fn_03228
int CPacketQueue::GetSize() {
  EnterCriticalSection(&m_cs);
  int size = m_nSize;
  LeaveCriticalSection(&m_cs);
  return size;
}

// OFFSET: 0x00470EC0
// FUNCTION: fn_03229
int CPacketQueue::Peek(char* out_pBuffer, int in_Size) {
  int result;
  EnterCriticalSection(&m_cs);
  if (m_nSize - in_Size < 0) {
    result = 0;
  } else {
    int tailSize = m_nCapacity - m_nFront;
    char* front = m_pBuf + m_nFront;
    if (in_Size <= tailSize) {
      memcpy(out_pBuffer, front, in_Size);
    } else {
      memcpy(out_pBuffer, front, tailSize);
      memcpy(out_pBuffer + tailSize, m_pBuf, in_Size - tailSize);
    }
    result = 1;
  }
  LeaveCriticalSection(&m_cs);
  return result;
}

// OFFSET: 0x00470F34
// FUNCTION: fn_03230
bool CPacketQueue::RemoveFrontData(int in_Size) {
  bool result;
  EnterCriticalSection(&m_cs);
  int remaining = m_nSize - in_Size;
  if (remaining < 0) {
    result = false;
  } else {
    int tailSize = m_nCapacity - m_nFront;
    if (in_Size <= tailSize) {
      m_nFront = (m_nFront + in_Size) % m_nCapacity;
    } else {
      m_nFront = in_Size - tailSize;
    }
    m_nSize = remaining;
    result = true;
  }
  LeaveCriticalSection(&m_cs);
  return result;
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
  m_IP = 0;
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
    m_nSessionID = 0;
    if (closesocket(socket) != 0) {
      const char* ip = NIPAddrcnv(NIPAddr(m_IP));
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

// INLINED
__forceinline void CStream::LogClose(unsigned long ip, const char* function, const char* reason, int line) {
  if (m_bLog) {
    char address[100];
    memset(address, 0, sizeof(address));
    CNetwork::m_cpSelf->IPToString(ip, address);
    CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", line,
                                         "closed %s) func %s, reason %s", address, function, reason);
  }
}

// OFFSET: 0x00441D6C
// FUNCTION: fn_02011
bool CStream::OnRecv(OVERLAPPEDEX* operation, DWORD bytes) {
  CSubRef ref = {this};
  if (bytes == 0) {
    LogClose(m_IP, "CStream::OnRecv", "dwTransferredBytes==0", 257);
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 258, 0);
    return false;
  }

  UpdateLastTime();
  m_nRecvPos += bytes;
  if (m_nRecvPos > m_nRecvBufSize) {
    LogClose(m_IP, "CStream::OnRecv", "m_nRecvPos>RECV_BUF_SIZE", 267);
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 268, 0);
    return false;
  }

  int processed_len = m_nRecvPos;
  if (!m_pSession->OnRecv(m_pRecvBuf, &processed_len)) {
    LogClose(m_IP, "CStream::OnRecv", "!m_pProcess->OnRecv(m_pRecvBuf,&processed_len)", 278);
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 279, 0);
    return false;
  }
  if (processed_len < 0 || processed_len > m_nRecvPos) {
    LogClose(m_IP, "CStream::OnRecv", "processed_len<0||processed_len>m_nRecvPos", 284);
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 285, 0);
    return false;
  }
  if (processed_len == 0 && m_nRecvPos >= m_nRecvBufSize) {
    LogClose(m_IP, "CStream::OnRecv", "processed_len==0&&m_nRecvPos>=RECV_BUF_SIZE", 290);
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 291, 0);
    return false;
  }

  if (processed_len > 0) {
    int remaining = m_nRecvPos - processed_len;
    if (remaining > 0) {
      memmove(m_pRecvBuf, m_pRecvBuf + processed_len, remaining);
      m_nRecvPos = remaining;
    } else {
      m_nRecvPos = 0;
    }
  }

  memset(&m_ovRecv, 0, sizeof(m_ovRecv));
  m_ovRecv.type = 1;
  m_ovRecv.m_dwTransferredBytes = 0;
  m_ovRecv.m_dwTryBytes = m_nRecvBufSize - m_nRecvPos;
  WSABUF buffer;
  buffer.buf = m_pRecvBuf + m_nRecvPos;
  buffer.len = m_ovRecv.m_dwTryBytes;
  DWORD received = 0;
  DWORD flags = 0;
  if (WSARecv(m_socket, &buffer, 1, &received, &flags, &m_ovRecv.overlapped, nullptr) == SOCKET_ERROR) {
    if (WSAGetLastError() != WSA_IO_PENDING) {
      LogClose(m_IP, "CStream::OnRecv", "WSAGetLastError()!=WSA_IO_PENDING", 321);
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 322, 0);
      return false;
    }
  }

  InterlockedIncrement(&m_lRefCount);
  return true;
}

// OFFSET: 0x004420CB
// FUNCTION: fn_02012
bool CStream::OnSendCompleted(OVERLAPPEDEX* operation, DWORD bytes) {
  CSubRef ref = {this};
  if (bytes == 0) {
    LogClose(m_IP, "CStream::OnSendCompleted", "if(dwTransferredBytes == 0)", 439);
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 440, 0);
    return false;
  }

  operation->m_dwTransferredBytes += bytes;
  if (operation->m_dwTransferredBytes == operation->m_dwTryBytes) {
    if (!m_SendQueue.RemoveFrontData(operation->m_dwTryBytes)) {
      LogClose(m_IP, "CStream::OnSendCompleted", "if(!m_SendQueue.RemoveFrontData(lpOverlappedEx->m_dwTryBytes))", 448);
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 449, 0);
      return false;
    }
    if (m_SendQueue.Empty()) {
      EnterCriticalSection(&m_cs);
      m_bSending = true;
      LeaveCriticalSection(&m_cs);
      return true;
    }

    int size = m_SendQueue.GetSize();
    int nCopy = size <= 4096 ? size : 4096;
    if (nCopy <= 0) {
      LogClose(m_IP, "CStream::OnSendCompleted", "if(nCopy<=0)", 465);
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 466, 0);
      return false;
    }
    if (!m_SendQueue.Peek(m_ovSend.buffer, nCopy)) {
      LogClose(m_IP, "CStream::OnSendCompleted", "if(!m_SendQueue.Peek(m_ovSend.m_pBuf, nCopy))", 471);
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 472, 0);
      return false;
    }

    memset(&m_ovSend.overlapped, 0, sizeof(OVERLAPPED));
    m_ovSend.type = 2;
    m_ovSend.m_dwTryBytes = nCopy;
    m_ovSend.m_dwTransferredBytes = 0;
    WSABUF buffer;
    buffer.buf = m_ovSend.buffer;
    buffer.len = nCopy;
    DWORD sent = 0;
    if (WSASend(m_socket, &buffer, 1, &sent, 0, &m_ovSend.overlapped, nullptr) == SOCKET_ERROR) {
      if (WSAGetLastError() != WSA_IO_PENDING) {
        LogClose(m_IP, "CStream::OnSendCompleted", "if(WSAGetLastError()!=WSA_IO_PENDING)", 490);
        Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 491, 0);
        return false;
      }
    }
  } else if (static_cast<int>(operation->m_dwTransferredBytes) < static_cast<int>(operation->m_dwTryBytes)) {
    unsigned long ip = m_IP;
    char address[100];
    memset(address, 0, sizeof(address));
    CNetwork::m_cpSelf->IPToString(ip, address);
    CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 508,
                                         "send retry %d %d %s", operation->m_dwTransferredBytes, operation->m_dwTryBytes, address);
    if (static_cast<int>(operation->m_dwTransferredBytes) >= 4096) {
      LogClose(m_IP, "CStream::OnSendCompleted", "if(lpOverlappedEx->m_dwTransferredBytes>=WSABUFFER_SIZE)", 513);
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 514, 0);
      return false;
    }

    memset(&operation->overlapped, 0, sizeof(OVERLAPPED));
    operation->type = 2;
    WSABUF buffer;
    int retry_len = operation->m_dwTryBytes - operation->m_dwTransferredBytes;
    buffer.len = retry_len;
    buffer.buf = operation->buffer + operation->m_dwTransferredBytes;
    if (retry_len > 4096 || retry_len <= 0) {
      LogClose(m_IP, "CStream::OnSendCompleted", "if(retry_len>WSABUFFER_SIZE||retry_len<=0)", 526);
      Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 527, 0);
      return false;
    }

    DWORD sent = 0;
    if (WSASend(m_socket, &buffer, 1, &sent, 0, &operation->overlapped, nullptr) == SOCKET_ERROR) {
      if (WSAGetLastError() != WSA_IO_PENDING) {
        LogClose(m_IP, "CStream::OnSendCompleted", "if(WSAGetLastError()!=WSA_IO_PENDING)", 536);
        Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 537, 0);
        return false;
      }
    }
  } else {
    unsigned long ip = m_IP;
    SOCKET socket = m_socket;
    Close("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 551, 0);
    char address[100];
    memset(address, 0, sizeof(address));
    CNetwork::m_cpSelf->IPToString(ip, address);
    CCriticalErrorLog::GetObj()->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\network3\\stream.cpp", 558,
                                         "lpOverlappedEx->m_dwTransferredBytes(%d) > lpOverlappedEx->m_dwTryBytes(%d) %s sock %d !!",
                                         operation->m_dwTransferredBytes, operation->m_dwTryBytes, address, socket);
    return false;
  }

  InterlockedIncrement(&m_lRefCount);
  return true;
}
