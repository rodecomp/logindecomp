#include "CAdminSessionObject.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/CAsyncWorkMgr.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NLinearPacketQueue.h"

#include <cstdlib>
#include <cstring>
#include <string>

// OFFSET: 0x00413339
// FUNCTION: fn_00712
CAdminSessionObjectPacketHandler::CAdminSessionObjectPacketHandler() : m_cpSession(nullptr), m_LastPacketTime(timeGetTime()) {
}

// OFFSET: 0x00413372
// FUNCTION: fn_00713
CAdminSessionObjectPacketHandler::~CAdminSessionObjectPacketHandler() {
}

// OFFSET: 0x00413427
// FUNCTION: fn_00717
unsigned int CAdminSessionObjectPacketHandler::GetObjectID() {
  if (m_cpSession != nullptr) {
    return m_cpSession->GetMyID();
  }
  return 0;
}

// OFFSET: 0x00413435
// FUNCTION: fn_00718
void CAdminSessionObjectPacketHandler::Clear() {
  m_cpSession = nullptr;
}

// OFFSET: 0x004133D9
// FUNCTION: fn_00716
void CAdminSessionObjectPacketHandler::DispatchPacket(const unsigned short in_Header, const int in_PacketSize, const char* in_pPacket) {
  switch (in_Header) {
  case 10:
    this->OnUserKick(in_PacketSize, in_pPacket);
    break;
  default:
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        124, "unknown packet found header:%d", in_Header);
    m_cpSession->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        125);
    break;
  }
}

// OFFSET: 0x0041353F
// FUNCTION: fn_00721
int CAdminSessionObjectPacketHandler::Process() {
  int dataSize = m_recvQueue->GetDataSize();
  if (dataSize < 8) {
    return 0;
  }

  char header[5] = {};
  memcpy_s(header, sizeof(header), m_recvQueue->GetData(8), 4);
  char size[5] = {};
  memcpy_s(size, sizeof(size), m_recvQueue->GetData(8) + 4, 4);

  int packetHeader = atol(header);
  int packetSize = atol(size);
  if (packetSize > dataSize) {
    return 0;
  }

  DispatchPacket(static_cast<unsigned short>(packetHeader), packetSize, m_recvQueue->GetData(packetSize));
  m_recvQueue->Remove(packetSize);
  m_LastPacketTime = timeGetTime();
  return 1;
}

// OFFSET: 0x0041343D
// FUNCTION: fn_00720
void CAdminSessionObjectPacketHandler::OnUserKick(const int in_PacketSize, const char* in_pPacket) {
  const unsigned char* data = reinterpret_cast<const unsigned char*>(in_pPacket);
  std::string packet(data + 8, data + in_PacketSize);
  char key[] = "id=";
  std::string::size_type pos = packet.find(key, 0);
  if (pos == std::string::npos) {
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        104, "not found id");
    m_cpSession->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        105);
  } else {
    std::string id(packet.begin() + pos + strlen(key), packet.end());
    CAsyncWorkMgr::GetObj()->RequestUserKick(m_cpSession->GetIdentityKey(), id);
  }
}

// OFFSET: 0x0041360D
// FUNCTION: fn_00723
void CAdminSessionObjectPacketHandler::SetSessionObject(CAdminSessionObject* in_cpSession) {
  m_cpSession = in_cpSession;
  m_LastPacketTime = timeGetTime();
}

// FOLDED: fn_00515
void CAdminSessionObjectPacketHandler::OnOpen() {
}

// FOLDED: fn_00515
void CAdminSessionObjectPacketHandler::OnClose() {
}
