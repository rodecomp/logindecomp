#include "CAccountServerMgr.h"
#include "AccountTaiwan.h"
#include "CCharacterServerInfo.h"
#include "CEnterTraceLog.h"
#include "RagnarokLobbyServer/common/CriticalSection.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"

#include <timeapi.h>
#include <windows.h>
#include "CAccountConfig.h"
#include "CUserList.h"
#include "CUserVerify.h"
#include "AsyncDBLog/CAsyncDBLogMgr.h"
#include "AsyncWork/CAsyncWorkMgr.h"
#include "BSS/CBSSAuthTokenMgr.h"
#include "GoogleOTP/CGoogleOTPMgr.h"
#include "Server/CServerMgr.h"
#include "RagnarokLobbyServer/common/CServerInfoList.h"
#include "RagnarokLobbyServer/common/NUtil.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NNetworkMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionMgr.h"

#include <cstdlib>
#include <cstring>
#include <list>
#include <new>
#include <vector>

enum {
  ASYNCWORKTHREADNUM = 128,
};

class CCompletionPort {
public:
  /* 0004 */ HANDLE m_hCompletionPort;
  /* 0008 */ CCriticalSection m_cs;
  /* 0020 */ volatile LONG m_lWorkingThreadNum;
  /* 0024 */ LONG m_lWorkerThreadNum;
  /* 0028 */ int m_nWorkerThreadNum;

  CCompletionPort();
  virtual ~CCompletionPort();

  bool Create(const int in_WorkerThreadNum);
  void Destroy();
};

// GLOBAL: gl_00173
static CCompletionPort s_completionPort4CCC;

// GLOBAL: gl_00172
static CCompletionPort s_completionPort4D4C;

// GLOBAL: gl_00174
static CCompletionPort s_completionPort4DA8;

// GLOBAL: gl_00151
const char* g_LoginDSN = "nlogin";

// GLOBAL: gl_00152
const char* g_UserCountLogDSN = "usercountlog";

// GLOBAL: gl_00153
const char* g_ConnectLogDSN = "connectlog";

// GLOBAL: gl_00154
const char* g_GlobalDSN = "global";

// GLOBAL: gl_00155
const char* g_BSSAgencyDSN = "BSSAgency";

// GLOBAL: gl_00203
int g_nVersion;

// GLOBAL: gl_00204
bool g_bXMLFileUserCheck;

// GLOBAL: gl_00052
CAccountServerMgr* CAccountServerMgr::m_cpSelf = nullptr;

// OFFSET: 0x0040A33E
// FUNCTION: fn_00394
CAccountServerMgr::CAccountServerMgr() : NThread(std::string("CAccountServerMgr", sizeof("CAccountServerMgr") - 1)), m_bOK(false) {
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  m_bOK = true;
}

// OFFSET: 0x0040A5F5
// FUNCTION: fn_00403
CAccountServerMgr::~CAccountServerMgr() {
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x0040A6E5
// FUNCTION: fn_00409
void CAccountServerMgr::CleanupAll() {
  CAsyncWorkMgr::m_cpSelf->Stop();
  CAsyncDBLogMgr::m_cpSelf->Stop();
  CServerMgr::m_cpSelf->Stop();
  NNetworkMgr::m_cpSelf->Stop();
  CBSSAuthTokenMgr::DestroyInstance();
  CAsyncWorkMgr::DestroyInstance();
  CAsyncDBLogMgr::DestroyInstance();
  CServerMgr::DestroyInstance();
  NNetworkMgr::DestroyInstance();
  CGoogleOTPMgr::DestroyInstance();
  CUserVerify::DestroyInstance();
  CUserList::DestroyInstance();
  Cleanup();
  CServerInfoList::DestroyInstance();
}

// INLINED
static inline NOutputTextMgr* GetOutputTextMgr() {
  return NOutputTextMgr::m_cpSelf;
}

// OFFSET: 0x0040A743
// FUNCTION: fn_00410
void CAccountServerMgr::Cleanup() {
  GetOutputTextMgr()->Insert("CAccountServerMgr::Cleanup");
  MMRESULT result = timeEndPeriod(1);
  if (result != 0) {
    CEnterTraceLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp",
        313, "timeEndPeriod failed, ret %u", result);
  }
  s_completionPort4D4C.Destroy();
  s_completionPort4DA8.Destroy();
  s_completionPort4CCC.Destroy();
  CCharacterServerInfo::DestroyInstance();
  Sleep(300);
  CleanupNetwork();
}

// OFFSET: 0x0040A7E7
// FUNCTION: fn_00411
bool CAccountServerMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAccountServerMgr();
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

// OFFSET: 0x0040A851
// FUNCTION: fn_00412
void CAccountServerMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040A869
// FUNCTION: fn_00413
std::string CAccountConfig::GetBSSAgencyDBPasswd() const {
  return m_BSSAgencyDBPasswd;
}

// OFFSET: 0x0040A8A5
// FUNCTION: fn_00414
std::string CAccountConfig::GetGlobalInfoDBPasswd() const {
  return m_GlobalInfoDBPasswd;
}

// OFFSET: 0x0040A8E1
// FUNCTION: fn_00415
std::string CAccountConfig::GetLogDBPasswd() const {
  return m_LogDBPasswd;
}

// OFFSET: 0x0040A91D
// FUNCTION: fn_00416
std::string CAccountConfig::GetWUCSDBPasswd() const {
  return m_WUCSDBPasswd;
}

// OFFSET: 0x0040A959
// FUNCTION: fn_00417
std::string CAccountConfig::GetLoginDBPasswd() const {
  return m_LoginDBPasswd;
}

// OFFSET: 0x0040A995
// FUNCTION: fn_00418
void CAccountServerMgr::PostThreadQuitMessage() {
  m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x0040A9A7
// FUNCTION: fn_00419
void CAccountServerMgr::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x0040A9B3
// FUNCTION: fn_00420
bool CAccountServerMgr::Start() {
  if (!NThread::Begin()) {
    return false;
  }
  return true;
}

// OFFSET: 0x0040A9BE
// FUNCTION: fn_00421
std::pair<bool, std::string> CAccountServerMgr::Startup2nd() {
  memset(g_szModuleFileName, 0, sizeof(g_szModuleFileName));
  GetModuleFileNameA(nullptr, g_szModuleFileName, sizeof(g_szModuleFileName) - 1);

  CEnterTraceLog::m_cpSelf->WriteFmt(
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 403,
    "build date(%s %s) ModuleFileName - %s ", "Nov 29 2019", "10:18:13", g_szModuleFileName);
  CEnterTraceLog::m_cpSelf->WriteFmt(
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 417,
    "Account Server Version : %s, %s", "Nov 29 2019", "10:18:13");

  g_nVersion = atol(g_AccountConfigInfo.GetInfo("TAIWAN"));
  CEnterTraceLog::m_cpSelf->WriteFmt(
    "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 432,
    "set version");

  const char* pszUserCheck = g_AccountConfigInfo.GetInfo("XML_FILE_USER_CHECK");
  if (pszUserCheck != nullptr) {
    g_bXMLFileUserCheck = atol(pszUserCheck) != 0;
  } else {
    g_bXMLFileUserCheck = false;
  }

  CAccountConfig::m_cpSelf->m_nSID = CServerInfoList::GetObj()->GetSID(GetLocalIP(), 1);

  if (!CCharacterServerInfo::CreateInstance()) {
    return std::make_pair(false, "CCharacterServerInfo::CreateInstance()");
  }

  std::vector<SSERVERINFO> serverInfoList = CServerInfoList::GetObj()->GetServerInfoList(2, CAccountConfig::m_cpSelf->m_nSID);
  for (std::vector<SSERVERINFO>::iterator iter = serverInfoList.begin(); iter != serverInfoList.end(); ++iter) {
    CCharacterServerInfo::m_cpSelf->Insert(*iter);
  }

  s_completionPort4D4C.Create(20);
  s_completionPort4DA8.Create(CAccountConfig::m_cpSelf->m_dwIOCPWorkerThreadNum);
  s_completionPort4CCC.Create(1);

  std::list<int> unusedList;
  return std::make_pair(true, "good");
}


// OFFSET: 0x0040AB8A
// FUNCTION: fn_00422
std::tuple<bool, std::string, std::string, int> CAccountServerMgr::Startup() {
  std::tuple<bool, std::string, std::string, int> result1st = Startup1st();
  if (!std::get<0>(result1st)) {
    return result1st;
  }

  std::pair<bool, std::string> result2nd = Startup2nd();
  if (!result2nd.first) {
    return std::tuple<bool, std::string, std::string, int>(result2nd.first, result2nd.second,
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 1006);
  }

  std::pair<bool, std::string> result3rd = Startup3rd();
  if (!result3rd.first) {
    return std::tuple<bool, std::string, std::string, int>(result3rd.first, result3rd.second,
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 1009);
  }

  return std::tuple<bool, std::string, std::string, int>(true, "good",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 1011);
}

// OFFSET: 0x0040AD00
// FUNCTION: fn_00423
std::pair<bool, std::string> CAccountServerMgr::Startup3rd() {
  if (!CUserList::CreateInstance()) {
    return std::make_pair(false, "CUserList::CreateInstance()");
  }

  if (!CUserVerify::CreateInstance()) {
    return std::make_pair(false, "CUserVerify::CreateInstance()");
  }

  if (!NNetworkMgr::CreateInstance()) {
    return std::make_pair(false, "NNetworkMgr::CreateInstance()");
  }

  if (!CServerMgr::CreateInstance()) {
    return std::make_pair(false, "CServerMgr::CreateInstance()");
  }

  if (!CAsyncWorkMgr::CreateInstance(ASYNCWORKTHREADNUM)) {
    return std::make_pair(false, "CAsyncWorkMgr::CreateInstance( ASYNCWORKTHREADNUM )");
  }

  std::string loginConnectionStr = std::string("FILEDSN=.\\", sizeof("FILEDSN=.\\") - 1) + std::string("nlogin.dsn", sizeof("nlogin.dsn") - 1)
    + std::string(";PWD=", sizeof(";PWD=") - 1) + CAccountConfig::m_cpSelf->GetLoginDBPasswd() + std::string(";", sizeof(";") - 1);
  std::tuple<bool, std::string, std::string, int> loginResult = NODBCSessionMgr::GetObj()->AddSession(
    g_LoginDSN, loginConnectionStr, CAsyncWorkMgr::m_cpSelf->m_ThreadNum + 2);
  if (!std::get<0>(loginResult)) {
    return std::make_pair(false, std::get<1>(loginResult));
  }

  if (!CAsyncDBLogMgr::CreateInstance(20)) {
    return std::make_pair(false, "CAsyncDBLogMgr::CreateInstance()");
  }

  std::string userCountLogConnectionStr = std::string("FILEDSN=.\\", sizeof("FILEDSN=.\\") - 1) + std::string("usercountlog.dsn", sizeof("usercountlog.dsn") - 1)
    + std::string(";PWD=", sizeof(";PWD=") - 1) + CAccountConfig::m_cpSelf->GetWUCSDBPasswd() + std::string(";", sizeof(";") - 1);
  std::tuple<bool, std::string, std::string, int> userCountLogResult = NODBCSessionMgr::GetObj()->AddSession(
    g_UserCountLogDSN, userCountLogConnectionStr, CAsyncDBLogMgr::m_cpSelf->m_ThreadNum + 2);
  if (!std::get<0>(userCountLogResult)) {
    return std::make_pair(false, std::get<1>(userCountLogResult));
  }

  std::string connectLogConnectionStr = std::string("FILEDSN=.\\", sizeof("FILEDSN=.\\") - 1) + std::string("log.dsn", sizeof("log.dsn") - 1)
    + std::string(";PWD=", sizeof(";PWD=") - 1) + CAccountConfig::m_cpSelf->GetLogDBPasswd() + std::string(";", sizeof(";") - 1);
  std::tuple<bool, std::string, std::string, int> connectLogResult = NODBCSessionMgr::GetObj()->AddSession(
    g_ConnectLogDSN, connectLogConnectionStr, CAsyncDBLogMgr::m_cpSelf->m_ThreadNum + 2);
  if (!std::get<0>(connectLogResult)) {
    return std::make_pair(false, std::get<1>(connectLogResult));
  }

  if (!CGoogleOTPMgr::CreateInstance()) {
    return std::make_pair(false, "CGoogleOTPMgr::CreateInstance()");
  }

  std::string bssConnectionStr = std::string("FILEDSN=.\\", sizeof("FILEDSN=.\\") - 1) + std::string("bss.dsn", sizeof("bss.dsn") - 1)
    + std::string(";PWD=", sizeof(";PWD=") - 1) + CAccountConfig::m_cpSelf->GetBSSAgencyDBPasswd() + std::string(";", sizeof(";") - 1);
  std::tuple<bool, std::string, std::string, int> bssResult = NODBCSessionMgr::GetObj()->AddSession(
    g_BSSAgencyDSN, bssConnectionStr, 3);
  if (!std::get<0>(bssResult)) {
    return std::make_pair(false, GetResultString(bssResult));
  }

  if (!CBSSAuthTokenMgr::CreateInstance()) {
    return std::make_pair(false, "CBSSAuthTokenMgr::CreateInstance()");
  }

  if (!CServerMgr::m_cpSelf->Start()) {
    return std::make_pair(false, "InstanceCServerMgr()->Start()");
  }

  if (!NNetworkMgr::m_cpSelf->Start()) {
    return std::make_pair(false, "InstanceNNetworkMgr()->Start()");
  }

  if (!CAsyncDBLogMgr::m_cpSelf->Start()) {
    return std::make_pair(false, "InstanceCAsyncWorkMgr()->Start()");
  }

  if (!CAsyncWorkMgr::m_cpSelf->Start()) {
    return std::make_pair(false, "InstanceCAsyncWorkMgr()->Start()");
  }

  return std::make_pair(true, "good");
}

// OFFSET: 0x0040BAD5
// FUNCTION: fn_00424
std::tuple<bool, std::string, std::string, int> CAccountServerMgr::Startup1st() {
  std::string connectionStr = std::string("FILEDSN=.\\", sizeof("FILEDSN=.\\") - 1) + std::string("globalinfo.dsn", sizeof("globalinfo.dsn") - 1)
    + std::string(";PWD=", sizeof(";PWD=") - 1) + CAccountConfig::m_cpSelf->GetGlobalInfoDBPasswd() + std::string(";", sizeof(";") - 1);
  std::tuple<bool, std::string, std::string, int> result = NODBCSessionMgr::GetObj()->AddSession(g_GlobalDSN, connectionStr, 4);
  if (!std::get<0>(result)) {
    return result;
  }

  if (!CServerInfoList::CreateInstance()) {
    return std::tuple<bool, std::string, std::string, int>(false, "CServerInfoList::CreateInstance()",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 990);
  }

  return std::tuple<bool, std::string, std::string, int>(true, "good",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\accounttaiwan\\accounttaiwan\\caccountservermgr.cpp", 994);
}
