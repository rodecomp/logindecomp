#include <cstdlib>
#include <cstring>
#include <string>
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NLinearPacketQueue.h"
#include <timeapi.h>

class NFileLog {
public:
  void WriteFmt(const char* in_pSourceFileName, const int in_SourceLineNum, const char* in_pFmt, ...);
};

class CCriticalErrorLog : public NFileLog {
public:
  static CCriticalErrorLog* m_cpSelf;

  // INLINED
  static CCriticalErrorLog* GetObj() {
    return m_cpSelf;
  }
};

class CAsyncWorkMgr {
public:
  static CAsyncWorkMgr* m_cpSelf;

  // INLINED
  static CAsyncWorkMgr* GetObj() {
    return m_cpSelf;
  }

  void fn_00530(const unsigned int in_SessionID, const std::string in_ID);
};

class CAdminSessionObject {
public:
  /* 0004 */ char unknown_0004[0x20];
  /* 0024 */ unsigned int m_objectId;
  /* 0028 */ char unknown_0028[0x74];
  /* 009C */ unsigned int m_IdentityKey;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);
  virtual ~CAdminSessionObject();
  virtual void AddDisconnectReqCnt(const char* in_pSourceFileName, const int in_SourceLineNum) = 0;
  virtual int GetDisconnectReqCnt() = 0;
};

class NPacketHandler {
public:
  /* 0004 */ NLinearPacketQueue* m_recvQueue;

  virtual unsigned int GetObjectId() = 0;
  virtual int OnProcess() = 0;
  virtual void Slot5(int param1, int param2);
};

class CAdminSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CAdminSessionObject* field_0008;
  /* 000C */ DWORD m_LastPacketTime;

  unsigned int GetObjectId() override;
  int OnProcess() override;

  void ResetField8();
  void DispatchPacket(const unsigned short in_Header, const int in_PacketSize, const char* in_pPacket);
  void OnIdPacket(const int in_PacketSize, const char* in_pPacket);
};

// OFFSET: 0x00413427
// FUNCTION: fn_00717
unsigned int CAdminSessionObjectPacketHandler::GetObjectId() {
  if (this->field_0008 != nullptr) {
    return this->field_0008->m_objectId;
  }
  return 0;
}

// OFFSET: 0x00413435
// FUNCTION: fn_00718
void CAdminSessionObjectPacketHandler::ResetField8() {
  this->field_0008 = nullptr;
}

// OFFSET: 0x0041343A
// FUNCTION: fn_00719
void NPacketHandler::Slot5(int, int) {
}

// OFFSET: 0x004133D9
// FUNCTION: fn_00716
void CAdminSessionObjectPacketHandler::DispatchPacket(const unsigned short in_Header, const int in_PacketSize, const char* in_pPacket) {
  switch (in_Header) {
  case 10:
    this->OnIdPacket(in_PacketSize, in_pPacket);
    break;
  default:
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        124, "unknown packet found header:%d", in_Header);
    this->field_0008->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        125);
    break;
  }
}

// OFFSET: 0x0041353F
// FUNCTION: fn_00721
int CAdminSessionObjectPacketHandler::OnProcess() {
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
void CAdminSessionObjectPacketHandler::OnIdPacket(const int in_PacketSize, const char* in_pPacket) {
  std::string packet(in_pPacket + 8, in_pPacket + in_PacketSize);
  char key[] = "id=";
  std::string::size_type pos = packet.find(key, 0);
  if (pos == std::string::npos) {
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        104, "not found id");
    this->field_0008->AddDisconnectReqCnt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\server\\adminserver\\cadminsessionobjectpackethandler.cpp",
        105);
  } else {
    std::string id(packet.c_str() + pos + 3, packet.c_str() + packet.size());
    CAsyncWorkMgr::GetObj()->fn_00530(this->field_0008->m_IdentityKey, id);
  }
}
