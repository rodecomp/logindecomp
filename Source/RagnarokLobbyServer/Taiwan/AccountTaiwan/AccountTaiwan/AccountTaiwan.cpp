#include <winsock2.h>
#include <windows.h>
#include <timeapi.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include "CAccountConfig.h"
#include "CAccountDB.h"
#include "CAccountServerMgr.h"
#include "CEnterTraceLog.h"
#include "Server/AdminServer/CAdminServerConfig.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/Exception.h"
#include "RagnarokLobbyServer/common/NMyMiniDumpUnhandledExceptionHandler.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/ServerIdentity.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionMgr.h"

// OFFSET: 0x00404ECF
// FUNCTION: fn_00177
DWORD GetDWORDIP(const char* ip) {
  int a;
  int b;
  int c;
  int d;
  sscanf(ip, "%d.%d.%d.%d", &a, &b, &c, &d);
  return MAKELONG(MAKEWORD(d, c), MAKEWORD(b, a));
}

// OFFSET: 0x00404FB4
// FUNCTION: fn_00179
std::string GetShortFileName(const char* filePath) {
  char buf[MAX_PATH];
  memset(buf, 0, sizeof(buf));
  _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%s", filePath);

  char* p = buf;
  int count = 0;
  while (strchr(p, '\\') != NULL) {
    ++count;
    p = strchr(p, '\\') + 1;
  }

  if (count >= 4) {
    p = buf;
    for (int i = 1; i <= count - 3; ++i) {
      p = strchr(p, '\\') + 1;
    }
    _snprintf_s(buf, sizeof(buf), "%s", p);
  }

  return buf;
}

// OFFSET: 0x0040520A
// FUNCTION: fn_00182
bool IsPrivateIPAddr(DWORD dwIP) {
  WORD lo = LOWORD(dwIP);
  WORD hi = HIWORD(dwIP);
  DWORD ip = (LOBYTE(lo) << 8) | HIBYTE(lo);
  ip = (ip << 8) | LOBYTE(hi);
  ip = (ip << 8) | HIBYTE(hi);

  DWORD minIP = GetDWORDIP("10.0.0.0");
  DWORD maxIP = GetDWORDIP("10.255.255.255");
  if (ip >= minIP && ip <= maxIP) {
    return true;
  }

  minIP = GetDWORDIP("172.16.0.0");
  maxIP = GetDWORDIP("172.16.255.255");
  if (ip >= minIP && ip <= maxIP) {
    return true;
  }

  minIP = GetDWORDIP("192.168.0.0");
  maxIP = GetDWORDIP("192.168.255.255");
  if (ip >= minIP && ip <= maxIP) {
    return true;
  }

  return false;
}

// OFFSET: 0x00405312
// FUNCTION: fn_00184
void WriteServerIdentityLine(const char* line) {
  CCriticalErrorLog::GetObj()->WriteFmt(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
      "accounttaiwan\\accounttaiwan\\accounttaiwan.cpp", 706, line);
}

// OFFSET: 0x00404DD7
// FUNCTION: fn_00174
void LogServerIdentity() {
  const char* source =
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
      "accounttaiwan\\accounttaiwan\\accounttaiwan.cpp";
  CCriticalErrorLog::GetObj()->WriteFmt(source, 711, " ");
  CCriticalErrorLog::GetObj()->WriteFmt(source, 712, "start---------- server identity -----------------------------");
  CCriticalErrorLog::GetObj()->WriteFmt(source, 713, "BULID DATE [%s %s]", "Nov 29 2019", "10:18:11");
  OutputServerIdentity(WriteServerIdentityLine);
  WriteServerIdentityLine(
      "__TAIWAN_AC_DBPASSWORD_NSTRINGCRYT//[2013/10/11,blreo] "
      "\xB4\xEB\xB8\xB8\xBE\xEE\xC4\xAB\xBF\xEE\xC6\xAE \xB5\xF0\xBA\xF1\xC6\xD0\xBD\xBA\xBF\xF6\xB5\xE5 "
      "\xBE\xCF\xC8\xA3\xC8\xAD\xBE\xCB\xB0\xED\xB8\xAE\xC1\xF2\xC0\xBB "
      "NStringCrypt\xB7\xCE \xBA\xAF\xB0\xE6\xC7\xD5\xB4\xCF\xB4\xD9.");
  CCriticalErrorLog::GetObj()->WriteFmt(source, 719, "end----------------------------------------------------------\n");
}

// OFFSET: 0x00404E5B
// FUNCTION: fn_00175
void DestroyInstances() {
  CAccountDB::DestroyInstance();
  NODBCSessionMgr::m_cpSelf->Stop();
  NODBCSessionMgr::DestroyInstance();
  CAccountServerMgr::DestroyInstance();
  NMessageMgr::DestroyInstance();
  NOutputTextMgr::DestroyInstance();
  NMyMiniDumpUnhandledExceptionHandler::DestroyInstance();
  CAccountConfig::DestroyInstance();
  CAdminServerConfig::DestroyInstance();
  CEnterTraceLog::DestroyInstance();
  CCriticalErrorLog::DestroyInstance();
}

// OFFSET: 0x00404E98
// FUNCTION: fn_00176
void CleanupNetwork() {
  if (WSACleanup() != 0) {
    CEnterTraceLog::m_cpSelf->WriteFmt(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
        "accounttaiwan\\accounttaiwan\\accounttaiwan.cpp",
        410, "WSACleanup() failed! wsagle - %d", WSAGetLastError());
  }
  timeEndPeriod(1);
}

// OFFSET: 0x00404F1E
// FUNCTION: fn_00178
DWORD GetLocalIP() {
  char name[256];
  gethostname(name, 255);
  hostent* host = gethostbyname(name);
  for (int i = 0; host->h_addr_list[i]; ++i) {
    if (!IsPrivateIPAddr(*reinterpret_cast<DWORD*>(host->h_addr_list[i]))) {
      return *reinterpret_cast<DWORD*>(host->h_addr_list[i]);
    }
  }

  CEnterTraceLog::m_cpSelf->WriteFmt(
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\taiwan\\"
      "accounttaiwan\\accounttaiwan\\accounttaiwan.cpp",
      432, "GetLocalIP() - There's no public ip!!");
  return *reinterpret_cast<DWORD*>(host->h_addr_list[0]);
}

// OFFSET: 0x004051BC
// FUNCTION: fn_00181
void InitNetwork() {
  timeBeginPeriod(1);
  SetUnhandledExceptionFilter(ExceptionFilter);
  WSADATA data;
  if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
    WSAGetLastError();
  }
}

// OFFSET: 0x004052A2
// FUNCTION: fn_00183
void WriteODBCLog(const char* source, int line, const char* format, ...) {
  char message[2048] = {};
  va_list args;
  va_start(args, format);
  _vsnprintf_s(message, sizeof(message), _TRUNCATE, format, args);
  va_end(args);
  CCriticalErrorLog::GetObj()->WriteFmt(source, line, "%s", message);
}
