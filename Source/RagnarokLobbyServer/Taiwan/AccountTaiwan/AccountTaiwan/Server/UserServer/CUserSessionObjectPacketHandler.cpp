#include <string>
#include <tuple>
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NLinearPacketQueue.h"

class NFileLog {
public:
  void WriteFmt(const char* in_pSourceFileName, const int in_SourceLineNum, const char* in_pFmt, ...);
};

class CEnterTraceLog : public NFileLog {
public:
  static CEnterTraceLog* m_cpSelf;

  // INLINED
  static CEnterTraceLog* GetObj() {
    return m_cpSelf;
  }
};

class CUserServerPacketLengthMgr {
public:
  static CUserServerPacketLengthMgr* m_cpSelf;

  // INLINED
  static CUserServerPacketLengthMgr* GetObj() {
    return m_cpSelf;
  }

  std::tuple<int, unsigned int, unsigned int> fn_00756(const int in_Header);
};

class CUserSessionObject {
public:
  /* 0004 */ char unknown_0004[0x24];
  /* 0028 */ int m_State;
  /* 002C */ char unknown_002C[0x74];
  /* 00A0 */ unsigned int m_SessionID;
  /* 00A4 */ unsigned int m_AID;
  /* 00A8 */ unsigned int m_AuthCode;
  /* 00AC */ unsigned int m_ClientType;

  virtual void Slot0() = 0;
  virtual ~CUserSessionObject() = 0;
  virtual void Close(const char* file, int line, unsigned long delay) = 0;

};


class NPacketHandler {
public:
  /* 0004 */ NLinearPacketQueue* m_recvQueue;

  virtual unsigned int GetObjectId() = 0;
  virtual int OnProcess() = 0;
};

class CUserSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CUserSessionObject* m_session;

  virtual int OnProcess();

  void DispatchPacket(short header, int packetSize, const char* packet);
  void fn_00912(const char* packet);
  bool fn_00913(const char* packet);
};

// OFFSET: 0x00417C40
// FUNCTION: fn_00911
void CUserSessionObjectPacketHandler::DispatchPacket(short header, int packetSize, const char* packet) {
  switch (header) {
  case 0x64:
    this->fn_00913(packet);
    break;
  case 0xA74:
    this->fn_00912(packet);
    break;
  default:
    this->m_session->Close(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
        "cusersessionobjectpackethandler.cpp",
        442, 5000);
    break;
  }
}

// OFFSET: 0x00417FBC
// FUNCTION: fn_00914
int CUserSessionObjectPacketHandler::OnProcess() {
  int size = this->m_recvQueue->GetDataSize();
  if (size < 2) {
    return 0;
  }
  const char* pPacket = this->m_recvQueue->GetData(2);
  unsigned short header = *reinterpret_cast<const unsigned short*>(pPacket);
  std::tuple<int, unsigned int, unsigned int> info = CUserServerPacketLengthMgr::GetObj()->fn_00756(header);
  unsigned short packetSize = 0;
  if (std::get<0>(info) == 1) {
    packetSize = static_cast<unsigned short>(std::get<1>(info));
  } else if (std::get<0>(info) == 0) {
    if (size < 4) {
      return 0;
    }
    packetSize = *reinterpret_cast<const unsigned short*>(pPacket + 2);
    if (packetSize < std::get<1>(info) || packetSize > std::get<2>(info)) {
      CEnterTraceLog::GetObj()->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobjectpackethandler.cpp",
          0x58, "variable packet size minimum guarantee. header(%d) packetSize(%d) min(%d) max(%d)", header, packetSize, std::get<1>(info),
          std::get<2>(info));
      this->m_session->Close(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobjectpackethandler.cpp",
          0x5D, 0);
      return -1;
    }
  } else {
    this->m_session->Close(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\cusersessionobjectpackethandler.cpp",
        0x64, 0);
    return -1;
  }
  if (packetSize > size) {
    return 0;
  }
  this->DispatchPacket(static_cast<short>(header), packetSize, pPacket);
  this->m_recvQueue->Remove(packetSize);
  return 1;
}
