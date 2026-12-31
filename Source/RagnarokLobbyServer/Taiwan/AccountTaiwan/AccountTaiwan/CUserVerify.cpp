#include "CUserVerify.h"
#include "CUserList.h"
#include "Server/CharacterServer/CCharacterServer.h"
#include "AsyncDBLog/CAsyncDBLogMgr.h"
#include "BSS/CBSSAuthTokenMgr.h"

#include <windows.h>
#include <timeapi.h>
#include <new>

#pragma pack(push, 1)
struct PACKET_AH_DISCONNECT {
  /* 0000 */ short PacketType;
  /* 0002 */ unsigned int AID;
  /* 0006 */ unsigned char reason;
};
#pragma pack(pop)

static_assert(sizeof(PACKET_AH_DISCONNECT) == 7, "");

// GLOBAL: gl_00034
CUserVerify* CUserVerify::m_cpSelf = nullptr;

// OFFSET: 0x00409AC3
// FUNCTION: fn_00365
CUserVerify::CUserVerify() {
  m_bOK = true;
}

// OFFSET: 0x00409B8F
// FUNCTION: fn_00368
CUserVerify::~CUserVerify() {
}

// OFFSET: 0x00409C20
// FUNCTION: fn_00372
bool CUserVerify::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CUserVerify();
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x00409C8A
// FUNCTION: fn_00373
void CUserVerify::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00409CA2
// FUNCTION: fn_00374
void CUserVerify::fn_00374() {
  const DWORD now = timeGetTime();
  for (int count = 1; count <= 1000 && !m_queue.empty(); ++count) {
    const lcData& entry = m_queue.front();
    if (entry.m_time > now) {
      break;
    }

    auto result = CUserList::m_cpSelf->fn_00352(entry.m_AID);
    const SUserData& user = result.second;
    if (result.first == true && entry.m_time == user.m_dwExpireTime) {
      if (user.m_nSID > 0) {
        PACKET_AH_DISCONNECT packet;
        packet.PacketType = 0x290D;
        packet.AID = user.m_nAID;
        packet.reason = 0;
        CCharacterServer::m_cpSelf->Send(user.m_nSID, &packet, sizeof(packet));
      }

      CAsyncDBLogMgr::GetObj()->AddConnectDBLog(0, user.m_nAID, user.m_szID, NIPAddr(user.m_dwIP));
      CBSSAuthTokenMgr::m_cpSelf->fn_00582(user.m_nAID, "");
      CUserList::m_cpSelf->fn_00349(entry.m_AID);
    }

    m_queue.pop_front();
  }
}

// OFFSET: 0x00409DD6
// FUNCTION: fn_00375
void CUserVerify::UpdateUserVerify(const unsigned int in_AID, const int in_VerifyTime) {
  DWORD expireTime = timeGetTime() + in_VerifyTime;
  CUserList::m_cpSelf->UpdateVerifyTime(in_AID, expireTime);
  m_queue.push_back(lcData(in_AID, expireTime));
}
