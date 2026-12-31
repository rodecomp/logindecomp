#include "NStreamObject.h"
#include "NNetworkMgr.h"
#include "NPacketHandler.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NDataTransferMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "NStreamOperationPacketLength.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

namespace {

// STRING: st_00002
static const char sendQueueErrorFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// STRING: st_00003
static const char sendDataErrorFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// STRING: st_00004
static const char onSendErrorFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// STRING: st_00005
static const char sendCompletionErrorFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// STRING: st_00006
static const char onRecvErrorFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// STRING: st_00007
static const char recvCompletionErrorFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// STRING: st_00008
static const char invalidOperationFile[] =
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver"
    "\\common\\nsf(nexus server framework)\\network(iocp)\\nstreamobject.cpp";

// INLINED
inline NMessageMgr* GetMessageMgr() {
  return NMessageMgr::m_cpSelf;
}

// INLINED
inline NNetworkMgr* GetNetworkMgr() {
  return NNetworkMgr::m_cpSelf;
}

// GLOBAL: gl_00160
ULONG_PTR g_lastStreamCompletionKey = 0;

// GLOBAL: gl_00159
NStreamOperationPacketLength g_defaultStreamPacketLength;

}

// OFFSET: 0x00424E91
// FUNCTION: fn_01328
NStreamObject::NStreamObject(int in_recvSize, int in_sendSize)
    : NRecycleObject("StreamObject"), m_sendQueue(in_sendSize), m_recvQueue(in_recvSize) {
  InitializeCriticalSection(&m_CS);
  m_socket = INVALID_SOCKET;
  m_error = 0;
  m_pendingRecv = 0;
  m_pendingSend = 0;
  m_recvQueue.Init();
  m_sendQueue.Init();

  SecureZeroMemory(&m_recv, sizeof(m_recv));
  m_recv.bytes = 0;
  m_recv.buffer.buf = m_recv.data;
  m_recv.buffer.len = sizeof(m_recv.data);
  m_recv.type = Operation::Recv;
  m_recv.stream = this;
  m_recv.packetLength = &g_defaultStreamPacketLength;

  SecureZeroMemory(&m_send, sizeof(m_send));
  m_send.bytes = 0;
  m_send.buffer.len = 0;
  m_send.buffer.buf = m_send.data;
  m_send.type = Operation::Send;
  m_send.stream = this;
  m_send.packetLength = &g_defaultStreamPacketLength;
}

// OFFSET: 0x00424FB6
// FUNCTION: fn_01329
NStreamObject::~NStreamObject() {
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0042505A
// FUNCTION: fn_01331
void NStreamObject::CloseSync(const char* in_pSourceFileName, int in_SourceLineNum) {
  NSyncObject sync(m_CS);
  Close(in_pSourceFileName, in_SourceLineNum);
}

// OFFSET: 0x0042509C
// FUNCTION: fn_01332
void NStreamObject::Close(const char* in_pSourceFileName, int in_SourceLineNum) {
  if (m_socket != INVALID_SOCKET) {
    linger option;
    option.l_onoff = 1;
    option.l_linger = 0;
    setsockopt(m_socket, SOL_SOCKET, SO_LINGER, reinterpret_cast<const char*>(&option), sizeof(option));
    closesocket(m_socket);
    m_socket = INVALID_SOCKET;

    GetMessageMgr()->Post(m_handler->GetObjectID(), 0x20000, NDataTransferMgr::GetObj()->Put(in_pSourceFileName), in_SourceLineNum);
  }
}

// OFFSET: 0x0042512F
// FUNCTION: fn_01333
void NStreamObject::Init(NPacketHandler* in_handler, NStreamOperationPacketLength* in_packetLength) {
  NSyncObject sync(m_CS);
  m_socket = INVALID_SOCKET;
  m_error = 0;
  m_recvQueue.Init();
  m_sendQueue.Init();
  m_handler = in_handler;
  m_handler->SetRecvQueue(&m_recvQueue);

  m_recv.packetLength = in_packetLength;
  m_recv.bytes = 0;
  m_recv.buffer.buf = m_recv.data;
  m_recv.buffer.len = sizeof(m_recv.data);
  m_send.packetLength = in_packetLength;
  m_send.bytes = 0;
  m_send.buffer.len = 0;
  m_send.buffer.buf = m_send.data;
  m_pendingRecv = 0;
  m_pendingSend = 0;
}

// OFFSET: 0x004251DF
// FUNCTION: fn_01334
void NStreamObject::Init() {
  NSyncObject sync(m_CS);
}

// OFFSET: 0x004251FD
// FUNCTION: fn_01335
void NStreamObject::OnComplete(const bool in_success, const unsigned int in_bytes, Operation* in_operation) {
  NSyncObject sync(m_CS);
  if (in_operation->type == Operation::Send) {
    --m_pendingSend;
    if (in_success == true && in_bytes > 0) {
      if (!OnSend(in_bytes)) {
        Close(onSendErrorFile, 321);
      }
    } else {
      Close(sendCompletionErrorFile, 327);
    }
  } else if (in_operation->type == Operation::Recv) {
    --m_pendingRecv;
    if (in_success == true && in_bytes > 0) {
      if (!OnRecv(in_bytes)) {
        Close(onRecvErrorFile, 338);
      }
    } else {
      Close(recvCompletionErrorFile, 344);
    }
  } else {
    Close(invalidOperationFile, 350);
  }
}

// OFFSET: 0x004252C3
// FUNCTION: fn_01336
bool NStreamObject::OnRecv(const unsigned int in_bytes) {
  DWORD received;
  DWORD flags;
  Operation& recv = m_recv;
  recv.bytes += in_bytes;

  int length = recv.packetLength->GetPacketLength(recv.data, recv.bytes);
  while (length >= 0) {
    if (length <= 0) {
      received = 0;
      flags = 0;
      if (WSARecv(m_socket, &recv.buffer, 1, &received, &flags, &recv.overlapped, nullptr) == SOCKET_ERROR && WSAGetLastError() != WSA_IO_PENDING) {
        m_error = WSAGetLastError();
        return false;
      }
      ++m_pendingRecv;
      return true;
    }

    if (!m_recvQueue.Put(recv.data, length)) {
      m_error = 1;
      return false;
    }

    unsigned int available;
    if (recv.bytes <= static_cast<unsigned int>(length)) {
      m_recv.bytes = 0;
      available = sizeof(m_recv.data);
    } else {
      memmove_s(m_recv.data, sizeof(m_recv.data), m_recv.data + length, m_recv.bytes - length);
      m_recv.bytes -= length;
      available = sizeof(m_recv.data) - m_recv.bytes;
    }
    m_recv.buffer = {available, m_recv.data + m_recv.bytes};
    length = recv.packetLength->GetPacketLength(recv.data, recv.bytes);
  }

  m_error = 3;
  return false;
}

// OFFSET: 0x0042542F
// FUNCTION: fn_01337
bool NStreamObject::OnSend(unsigned int in_bytes) {
  return m_sendQueue.Remove(in_bytes) && SendData();
}

// OFFSET: 0x0042545A
// FUNCTION: fn_01338
bool NStreamObject::fn_01338(const SOCKET in_socket) {
  DWORD received;
  DWORD flags;
  NSyncObject sync(m_CS);
  const ULONG_PTR key = ++g_lastStreamCompletionKey;
  m_completionKey = key;
  m_socket = in_socket;
  bool attached = false;
  if (!CreateIoCompletionPort(reinterpret_cast<HANDLE>(m_socket), GetNetworkMgr()->GetCompletionPort(), key, 0)) {
    m_socket = INVALID_SOCKET;
  } else if (m_pendingRecv != 0) {
    m_socket = INVALID_SOCKET;
  } else {
    Operation& recv = m_recv;
    received = 0;
    flags = 0;
    int error;
    if (WSARecv(m_socket, &recv.buffer, 1, &received, &flags, &recv.overlapped, nullptr) == SOCKET_ERROR && (error = WSAGetLastError()) != WSA_IO_PENDING) {
      m_error = error;
      m_socket = INVALID_SOCKET;
    } else {
      ++m_pendingRecv;
      attached = true;
    }
  }
  return attached;
}

// OFFSET: 0x00425513
// FUNCTION: fn_01339
bool NStreamObject::Send(const char* in_data, const int in_size) {
  NSyncObject sync(m_CS);
  if (in_size <= 0u) {
    return false;
  }
  if (!m_sendQueue.Put(in_data, in_size)) {
    m_error = 2;
    Close(sendQueueErrorFile, 167);
    return false;
  }
  if (!SendData()) {
    Close(sendDataErrorFile, 173);
    return false;
  }
  return true;
}

// OFFSET: 0x00425598
// FUNCTION: fn_01340
bool NStreamObject::SendData() {
  Operation& send = m_send;
  if (m_pendingSend > 0) {
    return true;
  }
  int size = m_sendQueue.GetDataSize();
  if (size <= 0) {
    return true;
  }
  unsigned int bytes = min(size, sizeof(m_send.data));
  char* data = m_sendQueue.GetData(bytes);
  if (data == nullptr) {
    return true;
  }

  memcpy_s(m_send.data, sizeof(m_send.data), data, bytes);
  send.bytes = bytes;
  send.buffer.buf = m_send.data;
  send.buffer.len = bytes;
  DWORD sent = 0;
  if (WSASend(m_socket, &send.buffer, 1, &sent, 0, &send.overlapped, nullptr) == SOCKET_ERROR && WSAGetLastError() != WSA_IO_PENDING) {
    m_error = WSAGetLastError();
    return false;
  }
  ++m_pendingSend;
  return true;
}
