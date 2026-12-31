#include "NStreamObject.h"
#include "NPacketHandler.h"
#include "NStreamOperationPacketLength.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

namespace {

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
