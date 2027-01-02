#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"

class CUserSessionObject;
struct SUserData;

class CUserSessionObjectPacketHandler : public NPacketHandler {
public:
  static void SendPacket_AC_ACCEPT_LOGIN3(CUserSessionObject* in_cpSession, const SUserData& in_UserData);
  static void SendPacket_AC_REFUSE_LOGIN(CUserSessionObject* in_cpSession, const unsigned char in_ErrorCode, const char* in_pBlockDate,
                                         const char* in_pSourceFileName, const int in_SourceLineNum, const unsigned long in_Delay);

  /* 0008 */ CUserSessionObject* m_session;

  CUserSessionObjectPacketHandler();
  virtual ~CUserSessionObjectPacketHandler();
  unsigned int GetObjectID() override;
  int Process() override;

  void DispatchPacket(short header, int packetSize, const char* packet);
  void OnCA_GOOGLE_OTP(const char* packet);
  bool OnCA_LOGIN(const char* packet);
  void SetSessionObject(CUserSessionObject* in_cpSession);
  void Clear();
  void OnOpen();
  void OnClose();
};

static_assert(sizeof(CUserSessionObjectPacketHandler) == 0xC, "");
