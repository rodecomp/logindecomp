#include "CCharacterServerInfo.h"

#include <windows.h>
#include <cstdio>
#include <new>

// GLOBAL: gl_00040
CCharacterServerInfo* CCharacterServerInfo::m_cpSelf = nullptr;

// OFFSET: 0x00407142
// FUNCTION: fn_00232
CCharacterServerInfo::CCharacterServerInfo() {
  m_bOK = true;
}

// OFFSET: 0x00407278
// FUNCTION: fn_00237
CCharacterServerInfo::~CCharacterServerInfo() {
}

// OFFSET: 0x0040737F
// FUNCTION: fn_00241
void CCharacterServerInfo::Insert(const SSERVERINFO& in_ServerInfo) {
  lcData data;
  data.m_nSID = in_ServerInfo.m_nSID;
  data.m_dwIP = in_ServerInfo.m_dwIP;
  data.m_nPort = static_cast<short>(in_ServerInfo.m_nPort);
  data.m_wState = 0;
  _snprintf_s(data.m_szName, sizeof(data.m_szName), _TRUNCATE, "%s", in_ServerInfo.m_szName);
  data.m_nUserCount = 0;
  m_Container[data.m_nSID] = data;
}

// OFFSET: 0x004073FA
// FUNCTION: fn_00242
bool CCharacterServerInfo::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CCharacterServerInfo();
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

// OFFSET: 0x00407464
// FUNCTION: fn_00243
void CCharacterServerInfo::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040747C
// FUNCTION: fn_00244
std::vector<SERVER_ADDR> CCharacterServerInfo::GetServerList() {
  std::vector<SERVER_ADDR> result;
  for (std::map<int, lcData>::iterator iter = m_Container.begin(); iter != m_Container.end(); ++iter) {
    SERVER_ADDR info;
    SecureZeroMemory(&info, sizeof(info));
    info.ip = iter->second.m_dwIP;
    info.port = iter->second.m_nPort;
    _snprintf_s(reinterpret_cast<char*>(info.name), sizeof(info.name), _TRUNCATE, "%s", iter->second.m_szName);
    info.usercount = static_cast<unsigned short>(iter->second.m_nUserCount);
    info.state = iter->second.m_wState;
    info.property = iter->second.m_wProperty;
    info.unknown = iter->second.m_nSID;
    result.push_back(info);
  }
  return result;
}

// OFFSET: 0x00407531
// FUNCTION: fn_00245
void CCharacterServerInfo::SetUserCount(const int in_nSID, const int in_nUserCount) {
  std::map<int, lcData>::iterator iter = m_Container.find(in_nSID);
  if (iter != m_Container.end()) {
    iter->second.m_nUserCount = in_nUserCount;
  }
}
