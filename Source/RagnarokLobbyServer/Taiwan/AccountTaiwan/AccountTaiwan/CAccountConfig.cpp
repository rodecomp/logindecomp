#include "CAccountConfig.h"
#include "CConnectionIPRestriction.h"
#include "CPermistionIP.h"
#include "CStringCrypt.h"
#include "Server/AdminServer/CAdminServerConfig.h"
#include "RagnarokLobbyServer/common/InfoScript.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NUtil.h"

#include <windows.h>
#include <new>

// GLOBAL: gl_00048
CAccountConfig* CAccountConfig::m_cpSelf = nullptr;

struct lua_State;

int fn_01166(lua_State* L, int idx);
int fn_01167(lua_State* L, int idx);
void fn_01175(lua_State* L, int b);
const char* fn_01183(lua_State* L, const char* s);
void fn_01176(lua_State* L, int (*fn)(lua_State*), int n);
void fn_01195(lua_State* L, int idx, const char* k);
void fn_01159(lua_State* L, int idx, const char* k);
int fn_01174(lua_State* L, int nargs, int nresults, int errfunc);
int fn_01204(lua_State* L, int idx);
const char* fn_01205(lua_State* L, int idx, unsigned int* len);
int fn_01202(lua_State* L, int idx);
int fn_01239(lua_State* L, const char* filename);
void fn_01213(lua_State* L);
int fn_00212(lua_State* L);
int fn_00213(lua_State* L);
int fn_00214(lua_State* L);
int fn_00215(lua_State* L);
int fn_00216(lua_State* L);

std::string fn_00190(const std::string& in_Left, const std::string& in_Right);

struct CResultSource {
  /* 0000 */ bool m_bOK;
  /* 0004 */ const char* m_pszMessage;
};

struct CResult {
  /* 0000 */ bool m_bOK;
  /* 0004 */ std::string m_strMessage;

  CResult(const CResultSource& in_Source);
};

class NLuaState {
public:
  /* 0000 */ void* m_vtable;
  /* 0004 */ lua_State* m_pState;
  /* 0008 */ bool m_bOK;

  NLuaState();
  ~NLuaState();
};

class NIPAddrRange {
public:
  /* 0000 */ NIPAddr* m_pFirst;
  /* 0004 */ NIPAddr* m_pLast;

  void Destroy();
};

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

// OFFSET: 0x00405E86
// FUNCTION: fn_00196
void NIPAddrRange::Destroy() {
  NIPAddr* it = m_pFirst;
  NIPAddr* end = m_pLast;
  for (; it != end; ++it) {
    it->~NIPAddr();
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

// OFFSET: 0x00405FBC
// FUNCTION: fn_00201
bool CAccountConfig::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAccountConfig();
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  if (!m_cpSelf->LoadLua()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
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

// OFFSET: 0x00406076
// FUNCTION: fn_00203
CResult CAccountConfig::LoadDBPasswords() {
  CStringCrypt crypt(0xa5c0a01, 0x40b00502, 0x30ed253, std::string("G1F2AEBJKNHLCD3IM", 17));

  const char* pszDBPW = reinterpret_cast<CInfoScript*>(0x004B4CA8)->GetInfo("DBPW");
  if (pszDBPW == nullptr) {
    return CResult(CResultSource{false, "db password fail account.config.txt->DBPW"});
  }

  CResult dbpw = crypt.fn_01144(std::string(pszDBPW));
  if (!dbpw.m_bOK) {
    return CResult(CResultSource{false, "db password fail account.config.txt->DBPW"});
  }

  m_GlobalInfoDBPasswd = dbpw.m_strMessage;
  m_LoginDBPasswd = dbpw.m_strMessage;
  m_LogDBPasswd = dbpw.m_strMessage;
  m_UnknownDBPasswd = dbpw.m_strMessage;

  const char* pszWUCS = reinterpret_cast<CInfoScript*>(0x004B4CA8)->GetInfo("WUCS_DB_PASSWD");
  if (pszWUCS == nullptr) {
    return CResult(CResultSource{false, "db password fail account.config.txt->WUCS_DB_PASSWD"});
  }

  CResult wucs = crypt.fn_01144(std::string(pszWUCS));
  if (!wucs.m_bOK) {
    return CResult(CResultSource{false, "db password fail account.config.txt->WUCS_DB_PASSWD"});
  }

  m_WUCSDBPasswd = wucs.m_strMessage;

  const char* pszBSS = reinterpret_cast<CInfoScript*>(0x004B4CA8)->GetInfo("BSSAGENCY_DB_PASSWD");
  if (pszBSS == nullptr) {
    return CResult(CResultSource{false, "db password fail account.config.txt->BSSAGENCY_DB_PASSWD"});
  }

  CResult bss = crypt.fn_01144(std::string(pszBSS));
  if (!bss.m_bOK) {
    return CResult(CResultSource{false, "db password fail account.config.txt->BSSAGENCY_DB_PASSWD"});
  }

  m_BSSAgencyDBPasswd = bss.m_strMessage;
  return CResult(CResultSource{true, "good"});
}

// OFFSET: 0x004063AF
// FUNCTION: fn_00204
bool CAccountConfig::LoadLua() {
  NLuaState luaState;
  if (!luaState.m_bOK) {
    return false;
  }

  fn_01213(luaState.m_pState);

  fn_01176(luaState.m_pState, fn_00213, 0);
  fn_01195(luaState.m_pState, -10002, "AddPermistionIP");
  fn_01176(luaState.m_pState, fn_00212, 0);
  fn_01195(luaState.m_pState, -10002, "AddConnectionIPRestriction");
  fn_01176(luaState.m_pState, fn_00216, 0);
  fn_01195(luaState.m_pState, -10002, "SetGoogleOTPURL");
  fn_01176(luaState.m_pState, fn_00215, 0);
  fn_01195(luaState.m_pState, -10002, "AdminServer_ListenIPandPort");
  fn_01176(luaState.m_pState, fn_00214, 0);
  fn_01195(luaState.m_pState, -10002, "AdminServer_AddPermistionIP");

  if (fn_01239(luaState.m_pState, "AccountConfig.lua") != 0 || fn_01174(luaState.m_pState, 0, 0, 0) != 0) {
    MessageBoxA(nullptr, fn_01205(luaState.m_pState, -1, nullptr), "CAccountConfig", 0);
    return false;
  }

  fn_01159(luaState.m_pState, -10002, "main");
  if (fn_01174(luaState.m_pState, 0, 2, 0) != 0) {
    MessageBoxA(nullptr, fn_01205(luaState.m_pState, -1, nullptr), "CAccountConfig", 0);
    return false;
  }

  if (!fn_01167(luaState.m_pState, -1)) {
    MessageBoxA(nullptr, "second return value is not string...", "CAccountConfig", 0);
    return false;
  }

  if (fn_01202(luaState.m_pState, -2)) {
    return true;
  }

  std::string strMessage = fn_00190(std::string("error found :", 13), std::string(fn_01205(luaState.m_pState, -1, nullptr)));
  MessageBoxA(nullptr, strMessage.c_str(), "CAccountConfig", 0);
  return false;
}

// OFFSET: 0x004065D2
// FUNCTION: fn_00205
void CAccountConfig::SetGoogleOTPURL(const std::string in_URL) {
  m_GoogleOTPURL = in_URL;
}

// OFFSET: 0x0040670A
// FUNCTION: fn_00212
int fn_00212(lua_State* L) {
  if (!fn_01167(L, -2)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  if (!fn_01167(L, -1)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 2nd is must string"));
    return 2;
  }

  const char* pszAccount = fn_01205(L, -2, nullptr);
  const char* pszIP = fn_01205(L, -1, nullptr);
  if (!CConnectionIPRestriction::GetObj()->Insert(pszAccount, NIPAddr(pszIP))) {
    fn_01175(L, 0);
    fn_01183(L, "insert failed");
    return 2;
  }

  fn_01175(L, 1);
  fn_01183(L, "good");
  return 2;
}

// OFFSET: 0x004067F5
// FUNCTION: fn_00213
int fn_00213(lua_State* L) {
  if (!fn_01167(L, -1)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  const char* pszIP = fn_01205(L, -1, nullptr);
  if (!CPermistionIP::GetObj()->Insert(NIPAddr(pszIP))) {
    fn_01175(L, 0);
    fn_01183(L, "insert failed");
    return 2;
  }

  fn_01175(L, 1);
  fn_01183(L, "good");
  return 2;
}

// OFFSET: 0x004068A3
// FUNCTION: fn_00214
int fn_00214(lua_State* L) {
  if (!fn_01167(L, -1)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  const char* pszIP = fn_01205(L, -1, nullptr);
  CAdminServerConfig::GetObj()->AddAllow(NIPAddr(pszIP));
  fn_01175(L, 1);
  fn_01183(L, "good");
  return 2;
}

// OFFSET: 0x0040693E
// FUNCTION: fn_00215
int fn_00215(lua_State* L) {
  if (!fn_01167(L, -2)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  if (!fn_01166(L, -1)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 2nd is must number"));
    return 2;
  }

  const char* pszIP = fn_01205(L, -2, nullptr);
  int nPort = fn_01204(L, -1);
  CAdminServerConfig::GetObj()->SetListen(NIPAddr(pszIP), nPort);
  fn_01175(L, 1);
  fn_01183(L, "good");
  return 2;
}
// OFFSET: 0x00406A05
// FUNCTION: fn_00216
int fn_00216(lua_State* L) {
  if (!fn_01167(L, -1)) {
    fn_01175(L, 0);
    fn_01183(L, GetFormatString("argument 1st is must string"));
  } else {
    const char* pszURL = fn_01205(L, -1, nullptr);
    CAccountConfig::m_cpSelf->SetGoogleOTPURL(pszURL);
    fn_01175(L, 1);
    fn_01183(L, "good");
  }
  return 2;
}

// OFFSET: 0x004107F6
// FUNCTION: fn_00592
std::string CAccountConfig::GetGoogleOTPURL() const {
  return m_GoogleOTPURL;
}
