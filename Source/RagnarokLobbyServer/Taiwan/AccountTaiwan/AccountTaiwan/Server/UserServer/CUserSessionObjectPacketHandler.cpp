#include "CUserSessionObjectPacketHandler.h"

#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CCharacterServerInfo.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncWork/CAsyncWorkMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CEnterTraceLog.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CPermistionIP.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/Rijndael.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CUserList.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NLinearPacketQueue.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <tuple>
#include <vector>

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
  /* 0004 */ char unknown_0004[0x20];
  /* 0024 */ unsigned int m_MyID;
  /* 0028 */ int m_State;
  /* 002C */ char unknown_002C[0x60];
  /* 008C */ NIPAddr m_IPAddr;
  /* 0094 */ char unknown_0094[0xC];
  /* 00A0 */ unsigned int m_SessionID;
  /* 00A4 */ unsigned int m_AID;
  /* 00A8 */ unsigned int m_AuthCode;
  /* 00AC */ unsigned int m_ClientType;

  virtual void Slot0() = 0;
  virtual ~CUserSessionObject() = 0;
  virtual void Close(const char* file, int line, unsigned long delay) = 0;

  NIPAddr GetIPAddr();
  // INLINED
  unsigned int GetSessionID() const {
    return m_SessionID;
  }
  unsigned int GetAID();
  std::string GetID();
  bool Send(const char* in_pBuf, const int in_Len);
};

#pragma pack(push, 1)
struct PACKET_AC_ACCEPT_LOGIN3 {
  /* 0000 */ short PacketType;
  /* 0002 */ short PacketLength;
  /* 0004 */ int AuthCode;
  /* 0008 */ unsigned long AID;
  /* 000C */ unsigned long userLevel;
  /* 0010 */ unsigned long lastLoginIP;
  /* 0014 */ char lastLoginTime[26];
  /* 002E */ unsigned char Sex;
  /* 002F */ char webAuthToken[16];
};

struct PACKET_CA_GOOGLE_OTP {
  /* 0000 */ short PacketType;
  /* 0002 */ char otpCode[6];
};

struct PACKET_CA_LOGIN {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int version;
  /* 0006 */ char id[24];
  /* 001E */ char password[24];
  /* 0036 */ unsigned char clientType;
};

struct PACKET_AC_REFUSE_LOGIN {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned char ErrorCode;
  /* 0003 */ char blockDate[20];
};
#pragma pack(pop)

static_assert(sizeof(PACKET_AC_ACCEPT_LOGIN3) == 0x3F, "");
static_assert(sizeof(PACKET_CA_GOOGLE_OTP) == 8, "");
static_assert(sizeof(PACKET_CA_LOGIN) == 0x37, "");
static_assert(sizeof(PACKET_AC_REFUSE_LOGIN) == 0x17, "");

namespace {

// INLINED
inline CEnterTraceLog* GetEnterTraceLog() {
  return CEnterTraceLog::m_cpSelf;
}

// INLINED
inline CAsyncWorkMgr* GetAsyncWorkMgr() {
  return CAsyncWorkMgr::m_cpSelf;
}

}

// OFFSET: 0x004116EF
// FUNCTION: fn_00621
NIPAddr CUserSessionObject::GetIPAddr() {
  return m_IPAddr;
}

// OFFSET: 0x00417BAC
// FUNCTION: fn_00908
CUserSessionObjectPacketHandler::CUserSessionObjectPacketHandler() : m_session(nullptr) {
}

// OFFSET: 0x00417BDC
// FUNCTION: fn_00909
CUserSessionObjectPacketHandler::~CUserSessionObjectPacketHandler() {
}

// FOLDED: fn_00717
unsigned int CUserSessionObjectPacketHandler::GetObjectID() {
  if (this->m_session != nullptr) {
    return this->m_session->m_MyID;
  }
  return 0;
}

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

// OFFSET: 0x00417C84
// FUNCTION: fn_00912
void CUserSessionObjectPacketHandler::fn_00912(const char* packet) {
  const auto* request = reinterpret_cast<const PACKET_CA_GOOGLE_OTP*>(packet);
  const char* file =
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
      "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
      "cusersessionobjectpackethandler.cpp";
  GetEnterTraceLog()->WriteTraceFmt(file, 410, m_session->GetSessionID(), m_session->GetAID(), "receive CA_GOOGLE_OTP");
  if (m_session->m_State != 2) {
    m_session->Close(file, 415, 5000);
    return;
  }

  std::string code(request->otpCode, request->otpCode + sizeof(request->otpCode));
  m_session->m_State = 3;
  GetAsyncWorkMgr()->RequestGoogleOTP(m_session->GetSessionID(), m_session->GetID(), code);
}

// OFFSET: 0x00417D65
// FUNCTION: fn_00913
bool CUserSessionObjectPacketHandler::fn_00913(const char* packet) {
  const auto* request = reinterpret_cast<const PACKET_CA_LOGIN*>(packet);
  const char* file =
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
      "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
      "cusersessionobjectpackethandler.cpp";
  CEnterTraceLog* log = CEnterTraceLog::m_cpSelf;
  const unsigned int sessionID = m_session->m_SessionID;
  log->WriteTraceFmt(file, 210, sessionID, m_session->GetAID(), "recive PACKET_CA_LOGIN");
  if (m_session->m_State != 0) {
    SendPacket_AC_REFUSE_LOGIN(m_session, 0x77, nullptr, file, 214, 5000);
    return true;
  }

  char id[24] = {};
  _snprintf_s(id, sizeof(id), _TRUNCATE, "%s", request->id);
  if (std::strlen(id) == 0) {
    SendPacket_AC_REFUSE_LOGIN(m_session, 0x77, nullptr, file, 225, 5000);
    return true;
  }
  if (request->clientType != 5) {
    SendPacket_AC_REFUSE_LOGIN(m_session, 5, nullptr, file, 232, 5000);
    return true;
  }
  if (!CPermistionIP::m_cpSelf->IsPermitted(m_session->GetIPAddr())) {
    SendPacket_AC_REFUSE_LOGIN(m_session, 0x16, nullptr, file, 240, 5000);
    log = CEnterTraceLog::m_cpSelf;
    const unsigned int deniedSessionID = m_session->GetSessionID();
    log->WriteTraceFmt(file, 241, deniedSessionID, m_session->GetAID(), "fail: During the inspection it can be accessed only from specified IP.");
    return true;
  }

  char decrypted[25] = {};
  AESDecrypt(request->password, decrypted);
  char password[24] = {};
  _snprintf_s(password, sizeof(password), _TRUNCATE, "%s", decrypted);
  m_session->m_ClientType = request->clientType;
  m_session->m_State = 1;
  CAsyncWorkMgr::m_cpSelf->RequestLogin(m_session->GetSessionID(), id, password);

  log = CEnterTraceLog::m_cpSelf;
  const unsigned int loginSessionID = m_session->GetSessionID();
  log->WriteTraceFmt(file, 265, loginSessionID, m_session->GetAID(), "login asyncwork request id:[%s] pwd:[%s]", id, password);
  return true;
}

// OFFSET: 0x00417FBC
// FUNCTION: fn_00914
int CUserSessionObjectPacketHandler::Process() {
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
      CEnterTraceLog::m_cpSelf->WriteFmt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
          "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
          "cusersessionobjectpackethandler.cpp",
          0x58, "variable packet size minimum guarantee. header(%d) packetSize(%d) min(%d) max(%d)", header, packetSize, std::get<1>(info),
          std::get<2>(info));
      this->m_session->Close(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
          "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
          "cusersessionobjectpackethandler.cpp",
          0x5D, 0);
      return -1;
    }
  } else {
    this->m_session->Close(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\server\\userserver\\"
        "cusersessionobjectpackethandler.cpp",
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

// OFFSET: 0x0041809A
// FUNCTION: fn_00915
void CUserSessionObjectPacketHandler::SendPacket_AC_ACCEPT_LOGIN3(CUserSessionObject* in_cpSession, const SUserData& in_UserData) {
  PACKET_AC_ACCEPT_LOGIN3 packet;
  SecureZeroMemory(&packet, sizeof(packet));
  packet.lastLoginIP = 0;
  packet.PacketType = 0x0B6A;
  packet.AuthCode = in_UserData.m_nAuthCode;
  packet.AID = in_UserData.m_nAID;
  packet.Sex = static_cast<unsigned char>(in_UserData.m_nTotalUsingTime);
  packet.userLevel = in_cpSession->m_AuthCode;
  memcpy_s(packet.webAuthToken, sizeof(packet.webAuthToken), in_UserData.unknown_0084, 16);

  std::vector<SERVER_ADDR> serverList = CCharacterServerInfo::m_cpSelf->GetServerList();
  int serverListBytes = static_cast<int>(serverList.size()) * sizeof(SERVER_ADDR);
  packet.PacketLength = static_cast<short>(sizeof(packet) + serverListBytes);
  in_cpSession->Send(reinterpret_cast<const char*>(&packet), sizeof(packet));
  in_cpSession->Send(reinterpret_cast<const char*>(serverList.data()), serverListBytes);
}

// OFFSET: 0x00418162
// FUNCTION: fn_00916
void CUserSessionObjectPacketHandler::SendPacket_AC_REFUSE_LOGIN(CUserSessionObject* in_cpSession, const unsigned char in_ErrorCode,
                                                                 const char* in_pBlockDate, const char* in_pSourceFileName,
                                                                 const int in_SourceLineNum, const unsigned long in_Delay) {
  PACKET_AC_REFUSE_LOGIN packet = {};
  packet.PacketType = 0x6A;
  packet.ErrorCode = in_ErrorCode;
  if (in_pBlockDate != nullptr) {
    _snprintf_s(packet.blockDate, sizeof(packet.blockDate), _TRUNCATE, "%s", in_pBlockDate);
  }
  in_cpSession->Send(reinterpret_cast<const char*>(&packet), sizeof(packet));
  in_cpSession->Close(in_pSourceFileName, in_SourceLineNum, in_Delay);
}

// OFFSET: 0x004181DE
// FUNCTION: fn_00917
void CUserSessionObjectPacketHandler::SetSessionObject(CUserSessionObject* in_cpSession) {
  this->m_session = in_cpSession;
}

// FOLDED: fn_00718
void CUserSessionObjectPacketHandler::ResetField8() {
  this->m_session = nullptr;
}

