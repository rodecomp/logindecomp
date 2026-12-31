#include "CAccountConfig.h"
#include "CConnectionIPRestriction.h"
#include "CPermistionIP.h"

#include <windows.h>

// GLOBAL: gl_00048
CAccountConfig* CAccountConfig::m_cpSelf = nullptr;

// OFFSET: 0x00405D74
// FUNCTION: fn_00195
CAccountConfig::CAccountConfig() : m_bUnknown_011C(false), m_bUnknown_011E(false), m_nSID(0) {
  m_bOK = false;
  GetModuleFileNameA(nullptr, m_szModuleFileName, sizeof(m_szModuleFileName) - 1);
  SYSTEM_INFO sysInfo;
  GetSystemInfo(&sysInfo);
  unsigned long threadCnt = sysInfo.dwNumberOfProcessors * 8;
  if (threadCnt > 256) {
    threadCnt = 256;
  }
  m_dwIOCPWorkerThreadNum = threadCnt;
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x00405EA1
// FUNCTION: fn_00197
CAccountConfig::~CAccountConfig() {
  CPermistionIP::DestroyInstance();
  CConnectionIPRestriction::DestroyInstance();
}

// OFFSET: 0x00405FA4
// FUNCTION: fn_00200
bool CAccountConfig::Create() {
  if (!CPermistionIP::CreateInstance()) {
    return false;
  }

  if (!CConnectionIPRestriction::CreateInstance()) {
    return false;
  }

  return true;
}

// OFFSET: 0x0040604E
// FUNCTION: fn_00202
void CAccountConfig::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x004107F6
// FUNCTION: fn_00592
std::string CAccountConfig::GetGoogleOTPURL() const {
  return m_GoogleOTPURL;
}

// OFFSET: 0x004065D2
// FUNCTION: fn_00205
void CAccountConfig::SetGoogleOTPURL(const std::string in_URL) {
  m_GoogleOTPURL = in_URL;
}
