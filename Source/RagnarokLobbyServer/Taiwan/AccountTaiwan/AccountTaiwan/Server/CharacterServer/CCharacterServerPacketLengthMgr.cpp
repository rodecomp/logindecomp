#include "CCharacterServerPacketLengthMgr.h"
#include "RagnarokLobbyServer/common/PacketLengthMap.h"

#include <new>

// GLOBAL: gl_00036
CCharacterServerPacketLengthMgr* CCharacterServerPacketLengthMgr::m_cpSelf = nullptr;

// OFFSET: 0x00414290
// FUNCTION: fn_00749
CCharacterServerPacketLengthMgr::CCharacterServerPacketLengthMgr() {
  m_bOK = true;
}

// OFFSET: 0x00414392
// FUNCTION: fn_00753
CCharacterServerPacketLengthMgr::~CCharacterServerPacketLengthMgr() {
}

// OFFSET: 0x00414400
// FUNCTION: fn_00755
bool CCharacterServerPacketLengthMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CCharacterServerPacketLengthMgr();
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

// OFFSET: 0x0041446A
// FUNCTION: fn_03283
void CCharacterServerPacketLengthMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00414482
// FUNCTION: fn_00756
std::tuple<int, unsigned int, unsigned int> CCharacterServerPacketLengthMgr::GetPacketLength(const int in_Header) {
  const auto info = g_packetLengthMap.GetPacketLength(in_Header);
  if (info.first == 1) {
    return {1, info.second, info.second};
  }
  if (info.first == 0) {
    return {0, info.second, 5120};
  }
  return {-1, 0, 0};
}
