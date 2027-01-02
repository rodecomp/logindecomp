#include "CAccountConfig.h"
#include "AccountTaiwan.h"
#include "CConnectionIPRestriction.h"
#include "CPermistionIP.h"
#include "CStringCrypt.h"
#include "Server/AdminServer/CAdminServerConfig.h"
#include "RagnarokLobbyServer/common/InfoScript.h"
#include "RagnarokLobbyServer/common/NIPAddr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NLuaState.h"
#include "RagnarokLobbyServer/common/NUtil.h"

#include <windows.h>
#include <new>

// GLOBAL: gl_00048
CAccountConfig* CAccountConfig::m_cpSelf = nullptr;

extern "C" {
int lua_isnumber(lua_State* L, int idx);
int lua_isstring(lua_State* L, int idx);
void lua_pushboolean(lua_State* L, int b);
void lua_pushstring(lua_State* L, const char* s);
void lua_pushcclosure(lua_State* L, int (*fn)(lua_State*), int n);
void lua_setfield(lua_State* L, int idx, const char* k);
void lua_getfield(lua_State* L, int idx, const char* k);
int lua_pcall(lua_State* L, int nargs, int nresults, int errfunc);
const char* lua_tolstring(lua_State* L, int idx, unsigned int* len);
int lua_toboolean(lua_State* L, int idx);
int luaL_loadfile(lua_State* L, const char* filename);
void luaL_openlibs(lua_State* L);
}
int lua_tointeger(lua_State* L, int idx);
int LuaGlueFunc_AddConnectionIPRestriction(lua_State* L);
int LuaGlueFunc_AddPermistionIP(lua_State* L);
int LuaGlueFunc_AdminServer_AddPermistionIP(lua_State* L);
int LuaGlueFunc_AdminServer_ListenIPandPort(lua_State* L);
int LuaGlueFunc_SetGoogleOTPURL(lua_State* L);

std::string ConcatStrings(const std::string& in_Left, const std::string& in_Right);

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

  const char* pszDBPW = g_AccountConfigInfo.GetInfo("DBPW");
  if (pszDBPW == nullptr) {
    return CResult(CResultSource{false, "db password fail account.config.txt->DBPW"});
  }

  CResult dbpw = crypt.Decrypt(std::string(pszDBPW));
  if (!dbpw.m_bOK) {
    return CResult(CResultSource{false, "db password fail account.config.txt->DBPW"});
  }

  m_GlobalInfoDBPasswd = dbpw.m_strMessage;
  m_LoginDBPasswd = dbpw.m_strMessage;
  m_LogDBPasswd = dbpw.m_strMessage;
  m_UnusedDBPasswd = dbpw.m_strMessage;

  const char* pszWUCS = g_AccountConfigInfo.GetInfo("WUCS_DB_PASSWD");
  if (pszWUCS == nullptr) {
    return CResult(CResultSource{false, "db password fail account.config.txt->WUCS_DB_PASSWD"});
  }

  CResult wucs = crypt.Decrypt(std::string(pszWUCS));
  if (!wucs.m_bOK) {
    return CResult(CResultSource{false, "db password fail account.config.txt->WUCS_DB_PASSWD"});
  }

  m_WUCSDBPasswd = wucs.m_strMessage;

  const char* pszBSS = g_AccountConfigInfo.GetInfo("BSSAGENCY_DB_PASSWD");
  if (pszBSS == nullptr) {
    return CResult(CResultSource{false, "db password fail account.config.txt->BSSAGENCY_DB_PASSWD"});
  }

  CResult bss = crypt.Decrypt(std::string(pszBSS));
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

  luaL_openlibs(luaState.m_pState);

  lua_pushcclosure(luaState.m_pState, LuaGlueFunc_AddPermistionIP, 0);
  lua_setfield(luaState.m_pState, -10002, "AddPermistionIP");
  lua_pushcclosure(luaState.m_pState, LuaGlueFunc_AddConnectionIPRestriction, 0);
  lua_setfield(luaState.m_pState, -10002, "AddConnectionIPRestriction");
  lua_pushcclosure(luaState.m_pState, LuaGlueFunc_SetGoogleOTPURL, 0);
  lua_setfield(luaState.m_pState, -10002, "SetGoogleOTPURL");
  lua_pushcclosure(luaState.m_pState, LuaGlueFunc_AdminServer_ListenIPandPort, 0);
  lua_setfield(luaState.m_pState, -10002, "AdminServer_ListenIPandPort");
  lua_pushcclosure(luaState.m_pState, LuaGlueFunc_AdminServer_AddPermistionIP, 0);
  lua_setfield(luaState.m_pState, -10002, "AdminServer_AddPermistionIP");

  if (luaL_loadfile(luaState.m_pState, "AccountConfig.lua") != 0) {
    MessageBoxA(nullptr, lua_tolstring(luaState.m_pState, -1, nullptr), "CAccountConfig", 0);
    return false;
  }

  if (lua_pcall(luaState.m_pState, 0, 0, 0) != 0) {
    MessageBoxA(nullptr, lua_tolstring(luaState.m_pState, -1, nullptr), "CAccountConfig", 0);
    return false;
  }

  lua_getfield(luaState.m_pState, -10002, "main");
  if (lua_pcall(luaState.m_pState, 0, 2, 0) != 0) {
    MessageBoxA(nullptr, lua_tolstring(luaState.m_pState, -1, nullptr), "CAccountConfig", 0);
    return false;
  }

  if (!lua_isstring(luaState.m_pState, -1)) {
    MessageBoxA(nullptr, "second return value is not string...", "CAccountConfig", 0);
    return false;
  }

  if (!lua_toboolean(luaState.m_pState, -2)) {
    std::string strMessage = ConcatStrings(std::string("error found :", 13), std::string(lua_tolstring(luaState.m_pState, -1, nullptr)));
    MessageBoxA(nullptr, strMessage.c_str(), "CAccountConfig", 0);
    return false;
  }

  return true;
}

// OFFSET: 0x004065D2
// FUNCTION: fn_00205
void CAccountConfig::SetGoogleOTPURL(const std::string in_URL) {
  m_GoogleOTPURL = in_URL;
}

// OFFSET: 0x0040670A
// FUNCTION: fn_00212
int LuaGlueFunc_AddConnectionIPRestriction(lua_State* L) {
  if (!lua_isstring(L, -2)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  if (!lua_isstring(L, -1)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 2nd is must string"));
    return 2;
  }

  const char* pszAccount = lua_tolstring(L, -2, nullptr);
  const char* pszIP = lua_tolstring(L, -1, nullptr);
  if (!CConnectionIPRestriction::GetObj()->Insert(pszAccount, NIPAddr(pszIP))) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, "insert failed");
    return 2;
  }

  lua_pushboolean(L, 1);
  lua_pushstring(L, "good");
  return 2;
}

// OFFSET: 0x004067F5
// FUNCTION: fn_00213
int LuaGlueFunc_AddPermistionIP(lua_State* L) {
  if (!lua_isstring(L, -1)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  const char* pszIP = lua_tolstring(L, -1, nullptr);
  if (!CPermistionIP::GetObj()->Insert(NIPAddr(pszIP))) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, "insert failed");
    return 2;
  }

  lua_pushboolean(L, 1);
  lua_pushstring(L, "good");
  return 2;
}

// OFFSET: 0x004068A3
// FUNCTION: fn_00214
int LuaGlueFunc_AdminServer_AddPermistionIP(lua_State* L) {
  if (!lua_isstring(L, -1)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  const char* pszIP = lua_tolstring(L, -1, nullptr);
  CAdminServerConfig::GetObj()->AddAllow(NIPAddr(pszIP));
  lua_pushboolean(L, 1);
  lua_pushstring(L, "good");
  return 2;
}

// OFFSET: 0x0040693E
// FUNCTION: fn_00215
int LuaGlueFunc_AdminServer_ListenIPandPort(lua_State* L) {
  if (!lua_isstring(L, -2)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 1st is must string"));
    return 2;
  }

  if (!lua_isnumber(L, -1)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 2nd is must number"));
    return 2;
  }

  const char* pszIP = lua_tolstring(L, -2, nullptr);
  int nPort = lua_tointeger(L, -1);
  CAdminServerConfig::GetObj()->SetListen(NIPAddr(pszIP), nPort);
  lua_pushboolean(L, 1);
  lua_pushstring(L, "good");
  return 2;
}
// OFFSET: 0x00406A05
// FUNCTION: fn_00216
int LuaGlueFunc_SetGoogleOTPURL(lua_State* L) {
  if (!lua_isstring(L, -1)) {
    lua_pushboolean(L, 0);
    lua_pushstring(L, GetFormatString("argument 1st is must string"));
  } else {
    const char* pszURL = lua_tolstring(L, -1, nullptr);
    CAccountConfig::GetObj()->SetGoogleOTPURL(pszURL);
    lua_pushboolean(L, 1);
    lua_pushstring(L, "good");
  }
  return 2;
}

// OFFSET: 0x004107F6
// FUNCTION: fn_00592
std::string CAccountConfig::GetGoogleOTPURL() const {
  return m_GoogleOTPURL;
}
