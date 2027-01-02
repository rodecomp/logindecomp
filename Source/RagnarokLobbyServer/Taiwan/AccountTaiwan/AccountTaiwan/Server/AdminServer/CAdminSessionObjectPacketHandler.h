#pragma once

#include <windows.h>
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"

class CAdminSessionObject;

class CAdminSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CAdminSessionObject* m_cpSession;
  /* 000C */ DWORD m_LastPacketTime;

  CAdminSessionObjectPacketHandler();
  virtual ~CAdminSessionObjectPacketHandler();
  unsigned int GetObjectID() override;
  int Process() override;

  void Clear();
  void OnOpen();
  void OnClose();
  void DispatchPacket(const unsigned short in_Header, const int in_PacketSize, const char* in_pPacket);
  void OnUserKick(const int in_PacketSize, const char* in_pPacket);
  void SetSessionObject(CAdminSessionObject* in_cpSession);
};

static_assert(sizeof(CAdminSessionObjectPacketHandler) == 0x10, "");
