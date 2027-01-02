#include <cstring>
#include <string>
#include <tuple>
#include <utility>
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NLinearPacketQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"
#include <timeapi.h>

class NFileLog {
public:
  void WriteFmt(const char* in_pSourceFileName, const int in_SourceLineNum, const char* in_pMessage, ...);
};

class CCriticalErrorLog : public NFileLog {
public:
  static CCriticalErrorLog* m_cpSelf;

  // INLINED
  static CCriticalErrorLog* GetObj() {
    return m_cpSelf;
  }
};

class CEnterTraceLog : public NFileLog {
public:
  static CEnterTraceLog* m_cpSelf;

  // INLINED
  static CEnterTraceLog* GetObj() {
    return m_cpSelf;
  }
};

class NIPAddr {
public:
  /* 0004 */ unsigned long m_IP;

  virtual ~NIPAddr();

  NIPAddr(const unsigned long in_IP);
};

struct SUserData {
  /* 0000 */ int m_nSex;
  /* 0004 */ unsigned int m_nAuthCode;
  /* 0008 */ unsigned int m_nAID;
  /* 000C */ char m_szID[24];
  /* 0024 */ char m_szPersonalNum[25];
  /* 003D */ char m_szEmail[40];
  /* 0068 */ int m_nTotalUsingTime;
  /* 006C */ unsigned long m_dwIP;
  /* 0070 */ int m_nSID;
  /* 0074 */ int m_bIsConnected;
  /* 0078 */ char unknown_0078[4];
  /* 007C */ unsigned short m_nRateType;
  /* 0080 */ unsigned long m_dwExpireTime;
  /* 0084 */ char m_szAuthToken[0x14];
};

class CUserList {
public:
  static CUserList* m_cpSelf;

  // INLINED
  static CUserList* GetObj() {
    return m_cpSelf;
  }

  SUserData* Find(const unsigned int in_AID);
  std::pair<bool, SUserData> Get(const unsigned int in_AID);
  void Delete(const unsigned int in_AID);
};

class CUserVerify {
public:
  static CUserVerify* m_cpSelf;

  // INLINED
  static CUserVerify* GetObj() {
    return m_cpSelf;
  }

  void UpdateUserVerify(const unsigned int in_AID, const int in_VerifyTime);
};

class CCharacterServerInfo {
public:
  static CCharacterServerInfo* m_cpSelf;

  // INLINED
  static CCharacterServerInfo* GetObj() {
    return m_cpSelf;
  }

  void SetUserCount(const int in_SID, const int in_UserCount);
};

class CAsyncDBLogMgr {
public:
  static CAsyncDBLogMgr* m_cpSelf;

  // INLINED
  static CAsyncDBLogMgr* GetObj() {
    return m_cpSelf;
  }

  void AddConnectDBLog(const unsigned char in_Type, const unsigned int in_AID, const std::string in_ID, const NIPAddr in_IP);
};

class CBSSAuthTokenMgr {
public:
  static CBSSAuthTokenMgr* m_cpSelf;

  // INLINED
  static CBSSAuthTokenMgr* GetObj() {
    return m_cpSelf;
  }

  void UpdateAuthToken(const unsigned int in_AID, const char* in_pToken);
};

class CCharacterServerPacketLengthMgr {
public:
  static CCharacterServerPacketLengthMgr* m_cpSelf;

  // INLINED
  static CCharacterServerPacketLengthMgr* GetObj() {
    return m_cpSelf;
  }

  std::tuple<int, unsigned int, unsigned int> GetPacketLength(const int in_Header);
};

class CCharacterSessionObject {
public:
  /* 0004 */ char hiddenMembers_0004[0x20];
  /* 0024 */ unsigned int m_MyID;
  /* 0028 */ int m_UserCount;
  /* 002C */ char hiddenMembers_002C[0x24];
  /* 0050 */ int m_SID;

  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) = 0;
  virtual ~CCharacterSessionObject() = 0;
  virtual void AddDisconnectReqCnt(const char* in_pSourceFileName, const int in_SourceLineNum) = 0;

  bool Send(const void* in_pData, const unsigned int in_Len);
};

#pragma pack(push, 1)
struct PACKET_HA_LOGON {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ unsigned int AuthCode;
  /* 000A */ unsigned char Sex;
  /* 000B */ int userCount;
  /* 000F */ int SID;
};

struct PACKET_AH_LOGON_NOTEXIST {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ char ID[24];
  /* 001E */ char PersonalNumber[24];
  /* 0036 */ char emailAddress[40];
  /* 005E */ unsigned int TotalUsingTime;
};

struct PACKET_AH_LOGON_EXIST {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ char ID[24];
  /* 001E */ char PersonalNumber[24];
  /* 0036 */ char emailAddress[40];
  /* 005E */ unsigned int TotalUsingTime;
  /* 0062 */ unsigned short RateType;
};

struct PACKET_HA_CHAR_EXIT {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int TotalUsingTime;
  /* 0006 */ unsigned int AID;
};

struct PACKET_HA_PCINFOUPDATE {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
};

struct PACKET_AH_DISCONNECT {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ unsigned char reason;
};
#pragma pack(pop)

// VTABLE: vt_00091
class CCharacterSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CCharacterSessionObject* m_cpCharacterSessionObject;
  /* 000C */ unsigned long m_LastPacketTime;

  CCharacterSessionObjectPacketHandler();
  ~CCharacterSessionObjectPacketHandler() override;
  unsigned int GetObjectID() override;
  int Process() override;

  void Clear();
  void Init(CCharacterSessionObject* in_cpSessionObject);
  void OnOpen();
  void OnClose();
  void DispatchPacket(const unsigned short in_Header, const int in_PacketSize, const char* in_pPacket);
  void OnHA_CHAR_EXIT(const PACKET_HA_CHAR_EXIT* in_pPacket);
  void OnHA_LOGON(const PACKET_HA_LOGON* in_pPacket);
  void OnHA_PCINFOUPDATE(const PACKET_HA_PCINFOUPDATE* in_pPacket);
};

// OFFSET: 0x00415296
// FUNCTION: fn_00807
CCharacterSessionObjectPacketHandler::CCharacterSessionObjectPacketHandler()
    : m_cpCharacterSessionObject(nullptr), m_LastPacketTime(timeGetTime()) {
}

// OFFSET: 0x004152CF
// FUNCTION: fn_00808
CCharacterSessionObjectPacketHandler::~CCharacterSessionObjectPacketHandler() {
}

// FOLDED: fn_00717
unsigned int CCharacterSessionObjectPacketHandler::GetObjectID() {
  return m_cpCharacterSessionObject ? m_cpCharacterSessionObject->m_MyID : 0;
}

// FOLDED: fn_00718
void CCharacterSessionObjectPacketHandler::Clear() {
  this->m_cpCharacterSessionObject = nullptr;
}

// FOLDED: fn_00723
void CCharacterSessionObjectPacketHandler::Init(CCharacterSessionObject* in_cpSessionObject) {
  this->m_cpCharacterSessionObject = in_cpSessionObject;
  this->m_LastPacketTime = timeGetTime();
}

// OFFSET: 0x00415333
// FUNCTION: fn_00810
void CCharacterSessionObjectPacketHandler::DispatchPacket(const unsigned short in_Header, const int in_PacketSize, const char* in_pPacket) {
  switch (in_Header) {
  case 0x2905:
    this->OnHA_LOGON(reinterpret_cast<const PACKET_HA_LOGON*>(in_pPacket));
    break;
  case 0x290c:
    this->OnHA_CHAR_EXIT(reinterpret_cast<const PACKET_HA_CHAR_EXIT*>(in_pPacket));
    break;
  case 0x2932:
    this->OnHA_PCINFOUPDATE(reinterpret_cast<const PACKET_HA_PCINFOUPDATE*>(in_pPacket));
    break;
  case 0x297f:
  case 0x29b8:
  case 0x2adc:
    break;
  default:
    CCriticalErrorLog::GetObj()->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobjectpackethandler.cpp",
        0x108, "unknown packet found header:%d", in_Header);
    break;
  }
}

// OFFSET: 0x0041539E
// FUNCTION: fn_00811
void CCharacterSessionObjectPacketHandler::OnHA_CHAR_EXIT(const PACKET_HA_CHAR_EXIT* in_pPacket) {
  std::pair<bool, SUserData> ret = CUserList::GetObj()->Get(in_pPacket->AID);
  if (ret.first == true) {
    const SUserData& user = ret.second;
    CAsyncDBLogMgr::GetObj()->AddConnectDBLog(0, user.m_nAID, user.m_szID, NIPAddr(user.m_dwIP));
    CBSSAuthTokenMgr::GetObj()->UpdateAuthToken(ret.second.m_nAID, "");
    CUserList::GetObj()->Delete(in_pPacket->AID);
  }
}

// OFFSET: 0x00415442
// FUNCTION: fn_00812
void CCharacterSessionObjectPacketHandler::OnHA_LOGON(const PACKET_HA_LOGON* in_pPacket) {
  CCharacterServerInfo::GetObj()->SetUserCount(in_pPacket->SID, in_pPacket->userCount);
  this->m_cpCharacterSessionObject->m_UserCount = in_pPacket->userCount;
  SUserData* pUser = CUserList::GetObj()->Find(in_pPacket->AID);
  if (pUser == nullptr) {
    PACKET_AH_LOGON_NOTEXIST sendPacket = {};
    sendPacket.PacketType = 0x2907;
    sendPacket.AID = in_pPacket->AID;
    this->m_cpCharacterSessionObject->Send(&sendPacket, sizeof(sendPacket));
    return;
  }
  if (in_pPacket->AuthCode != pUser->m_nAuthCode) {
    PACKET_AH_LOGON_NOTEXIST sendPacket = {};
    sendPacket.PacketType = 0x2907;
    sendPacket.AID = in_pPacket->AID;
    this->m_cpCharacterSessionObject->Send(&sendPacket, sizeof(sendPacket));
    return;
  }
  if (pUser->m_bIsConnected != 0 && pUser->m_nSID != this->m_cpCharacterSessionObject->m_SID) {
    PACKET_AH_LOGON_NOTEXIST sendPacket = {};
    sendPacket.PacketType = 0x2907;
    sendPacket.AID = in_pPacket->AID;
    this->m_cpCharacterSessionObject->Send(&sendPacket, sizeof(sendPacket));
    return;
  }
  CUserVerify::GetObj()->UpdateUserVerify(in_pPacket->AID, 1200000);
  pUser->m_bIsConnected = 1;
  pUser->m_nSID = this->m_cpCharacterSessionObject->m_SID;
  PACKET_AH_LOGON_EXIST sendPacket;
  SecureZeroMemory(&sendPacket, sizeof(sendPacket));
  sendPacket.RateType = pUser->m_nRateType;
  sendPacket.PacketType = 0x29d0;
  sendPacket.AID = pUser->m_nAID;
  std::memcpy(sendPacket.PersonalNumber, pUser->m_szPersonalNum, sizeof(sendPacket.PersonalNumber));
  std::memcpy(sendPacket.emailAddress, pUser->m_szEmail, sizeof(sendPacket.emailAddress));
  std::memcpy(sendPacket.ID, pUser->m_szID, sizeof(sendPacket.ID));
  _strlwr_s(sendPacket.ID, sizeof(sendPacket.ID));
  this->m_cpCharacterSessionObject->Send(&sendPacket, sizeof(sendPacket));
}

// OFFSET: 0x004155D7
// FUNCTION: fn_00813
void CCharacterSessionObjectPacketHandler::OnHA_PCINFOUPDATE(const PACKET_HA_PCINFOUPDATE* in_pPacket) {
  CUserVerify::GetObj()->UpdateUserVerify(in_pPacket->AID, 1200000);
  SUserData* pUser = CUserList::GetObj()->Find(in_pPacket->AID);
  if (pUser == nullptr || pUser->m_bIsConnected == 0 || pUser->m_nSID != this->m_cpCharacterSessionObject->m_SID) {
    PACKET_AH_DISCONNECT sendPacket;
    sendPacket.PacketType = 0x290d;
    sendPacket.AID = in_pPacket->AID;
    sendPacket.reason = 0;
    this->m_cpCharacterSessionObject->Send(&sendPacket, sizeof(sendPacket));
  }
}

// OFFSET: 0x00415640
// FUNCTION: fn_00814
int CCharacterSessionObjectPacketHandler::Process() {
  for (int cnt = 1; cnt <= 100; ++cnt) {
    int size = this->m_recvQueue->GetDataSize();
    if (size < 2) {
      return 0;
    }
    const char* pPacket = this->m_recvQueue->GetData(2);
    unsigned short header = *reinterpret_cast<const unsigned short*>(pPacket);
    std::tuple<int, unsigned int, unsigned int> info = CCharacterServerPacketLengthMgr::GetObj()->GetPacketLength(header);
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
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
            "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobjectpackethandler.cpp",
            0x58, "variable packet size minimum guarantee. header(%d) packetSize(%d) min(%d) max(%d)", header, packetSize, std::get<1>(info),
            std::get<2>(info));
        this->m_cpCharacterSessionObject->AddDisconnectReqCnt(
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
            "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobjectpackethandler.cpp",
            0x5d);
        return -1;
      }
    } else {
      this->m_cpCharacterSessionObject->AddDisconnectReqCnt(
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
          "taiwan\\accounttaiwan\\accounttaiwan\\server\\characterserver\\ccharactersessionobjectpackethandler.cpp",
          0x64);
      return -1;
    }
    if (packetSize > size) {
      return 0;
    }
    this->DispatchPacket(header, packetSize, pPacket);
    this->m_recvQueue->Remove(packetSize);
    this->m_LastPacketTime = timeGetTime();
  }
  return 1;
}

// FOLDED: fn_00515
void CCharacterSessionObjectPacketHandler::OnOpen() {
}

// FOLDED: fn_00515
void CCharacterSessionObjectPacketHandler::OnClose() {
}
