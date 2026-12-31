#pragma once

#include <winsock2.h>
#include "NLinearPacketQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"

class NPacketHandler;
class NStreamOperationPacketLength;

class NStreamObject : public NRecycleObject {
public:
  struct Operation {
    /* 0000 */ WSAOVERLAPPED overlapped;
    /* 0014 */ WSABUF buffer;
    /* 001C */ char data[0xA000];
    /* A01C */ enum Type { Recv, Send } type;
    /* A020 */ NStreamObject* stream;
    /* A024 */ unsigned int bytes;
    /* A028 */ NStreamOperationPacketLength* packetLength;
  };

  /* 001C */ SOCKET m_socket;
  /* 0020 */ NLinearPacketQueue m_sendQueue;
  /* 0050 */ NLinearPacketQueue m_recvQueue;
  /* 0080 */ CRITICAL_SECTION m_CS;
  /* 0098 */ Operation m_recv;
  /* A0C4 */ Operation m_send;
  /* 140F0 */ NPacketHandler* m_handler;
  /* 140F4 */ int m_error;
  /* 140F8 */ ULONG_PTR m_completionKey;
  /* 140FC */ int m_pendingRecv;
  /* 14100 */ int m_pendingSend;

  virtual void Init();
  virtual ~NStreamObject();

  NStreamObject(int in_recvSize, int in_sendSize);
  void CloseSync(const char* in_pSourceFileName, int in_SourceLineNum);
  void Close(const char* in_pSourceFileName, int in_SourceLineNum);
  void Init(NPacketHandler* in_handler, NStreamOperationPacketLength* in_packetLength);
  void OnComplete(const bool in_success, const unsigned int in_bytes, Operation* in_operation);
  bool OnRecv(const unsigned int in_bytes);
  bool OnSend(unsigned int in_bytes);
  bool fn_01338(const SOCKET in_socket);
  bool Send(const char* in_data, const int in_size);
  bool SendData();
};

static_assert(sizeof(NStreamObject::Operation) == 0xA02C, "");
static_assert(offsetof(NStreamObject::Operation, stream) == 0xA020, "");
static_assert(offsetof(NStreamObject, m_send) == 0xA0C4, "");
static_assert(sizeof(NStreamObject) == 0x14104, "");
