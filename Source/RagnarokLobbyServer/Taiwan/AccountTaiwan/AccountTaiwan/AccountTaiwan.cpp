#include <winsock2.h>
#include <windows.h>
#include <timeapi.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include "AccountTaiwan.h"
#include "CAccountConfig.h"
#include "CAccountDB.h"
#include "CAccountServerMgr.h"
#include "CButton.h"
#include "CEnterTraceLog.h"
#include "CPermistionIP.h"
#include "Server/AdminServer/CAdminServer.h"
#include "Server/AdminServer/CAdminServerConfig.h"
#include "Server/CharacterServer/CCharacterServer.h"
#include "Server/UserServer/CUserServer.h"
#include "RagnarokLobbyServer/common/CCriticalErrorLog.h"
#include "RagnarokLobbyServer/common/Exception.h"
#include "RagnarokLobbyServer/common/NMyMiniDumpUnhandledExceptionHandler.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/ServerIdentity.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/ODBC_open_database_connectivity/NODBCSessionMgr.h"

enum {
  BUTTON_ENTER_TRACE_LOG = 22,
  BUTTON_PERMISSION_IP = 23,
};

// GLOBAL: gl_00004
HWND g_hWnd;

// GLOBAL: gl_00003
HINSTANCE g_hInst;

// GLOBAL: gl_00201
char g_szModuleFileName[MAX_PATH];

// GLOBAL: gl_00207
CButton g_EnterTraceLogButton(BUTTON_ENTER_TRACE_LOG, "EnterTrace Log");

// GLOBAL: gl_00208
CButton g_PermissionIPButton(BUTTON_PERMISSION_IP, "PermissionIP");

// GLOBAL: gl_00202
CInfoScript g_AccountConfigInfo;

// GLOBAL: gl_00209
PAINTSTRUCT g_PaintStruct;

// GLOBAL: gl_00211
int g_nLastOutputLineCnt = -1;

std::string GetShortFileName(const char* filePath);
BOOL InitInstance(HINSTANCE in_hInstance, int in_nCmdShow);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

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

// OFFSET: 0x004050B4
// FUNCTION: fn_00180
BOOL InitInstance(HINSTANCE in_hInstance, int in_nCmdShow) {
  g_hInst = in_hInstance;

  WNDCLASSEXA wc;
  wc.cbSize = sizeof(WNDCLASSEXA);
  wc.style = CS_CLASSDC | CS_DBLCLKS;
  wc.lpfnWndProc = WndProc;
  wc.cbClsExtra = 0;
  wc.cbWndExtra = 0;
  wc.hInstance = GetModuleHandleA(nullptr);
  wc.hIcon = nullptr;
  wc.hCursor = nullptr;
  wc.hbrBackground = nullptr;
  wc.lpszMenuName = nullptr;
  wc.lpszClassName = "Ragnarok";
  wc.hIconSm = nullptr;
  RegisterClassExA(&wc);

  std::string title("AC-TAIWAN", 9);
  title.append(" (Nov 29 2019 10:18:11)", 23);

  g_hWnd = CreateWindowExA(0, "Ragnarok", title.c_str(), WS_OVERLAPPEDWINDOW, 100, 100, 700, 420,
                           GetDesktopWindow(), nullptr, wc.hInstance, nullptr);
  BOOL result = FALSE;
  if (g_hWnd == nullptr) {
    MessageBoxA(nullptr, "failed window", "error", 0);
  } else {
    ShowWindow(g_hWnd, in_nCmdShow);
    UpdateWindow(g_hWnd);
    result = TRUE;
  }
  return result;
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

// OFFSET: 0x00405332
// FUNCTION: fn_00185
std::pair<bool, std::string> CreateInstances() {
  InitNetwork();
  if (!NMyMiniDumpUnhandledExceptionHandler::CreateInstance(nullptr)) {
    return std::make_pair(false, "NMyMiniDumpUnhandledExceptionHandler::CreateInstance()");
  }

  if (!NOutputTextMgr::CreateInstance()) {
    return std::make_pair(false, "NOutputTextMgr::CreateInstance()");
  }

  if (!NMessageMgr::CreateInstance()) {
    return std::make_pair(false, "NMessageMgr::CreateInstance()");
  }

  if (!CAccountServerMgr::CreateInstance()) {
    return std::make_pair(false, "CAccountServerMgr::CreateInstance()");
  }

  if (!CCriticalErrorLog::CreateInstance()) {
    return std::make_pair(false, "CCriticalErrorLog::CreateInstance()");
  }

  CCriticalErrorLog::GetObj()->m_bOutput = true;
  if (!CEnterTraceLog::CreateInstance()) {
    return std::make_pair(false, "CEnterTraceLog::CreateInstance()");
  }

  LogServerIdentity();
  if (!CAdminServerConfig::CreateInstance()) {
    return std::make_pair(false, "CAdminServerConfig::CreateInstance()");
  }

  if (!CAccountConfig::CreateInstance()) {
    return std::make_pair(false, "CAccountConfig::CreateInstance()");
  }

  g_AccountConfigInfo.Open("account.config.txt");
  CResult ret = CAccountConfig::m_cpSelf->LoadDBPasswords();
  if (!ret.m_bOK) {
    return std::make_pair(false, std::string("fail AccountConfig", 18) + ret.m_strMessage);
  }

  if (!NODBCSessionMgr::CreateInstance(WriteODBCLog)) {
    return std::make_pair(false, "NODBCSessionMgr::CreateInstance()");
  }

  if (!NODBCSessionMgr::m_cpSelf->Start()) {
    return std::make_pair(false, "InstanceNODBCSessionMgr()->Start()");
  }

  if (!CAccountDB::CreateInstance()) {
    return std::make_pair(false, "CAccountDB::CreateInstance()");
  }

  memset(g_szModuleFileName, 0, sizeof(g_szModuleFileName));
  GetModuleFileNameA(nullptr, g_szModuleFileName, sizeof(g_szModuleFileName) - 1);
  return std::make_pair(true, "good");
}

// OFFSET: 0x0040559C
// FUNCTION: fn_00186
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
  case WM_CREATE: {
    const CREATESTRUCTA* pCreate = reinterpret_cast<const CREATESTRUCTA*>(lParam);
    int cxChar = LOWORD(GetDialogBaseUnits());
    int cyChar = HIWORD(GetDialogBaseUnits());
    g_EnterTraceLogButton.OnCreate(hWnd, pCreate->hInstance, cxChar + 450, cyChar + 40, 120, 21, g_EnterTraceLogButton.m_strName.c_str());
    g_PermissionIPButton.OnCreate(hWnd, pCreate->hInstance, cxChar + 450, cyChar + 62, 120, 21, g_PermissionIPButton.m_strName.c_str());
    break;
  }
  case WM_DESTROY:
    Sleep(0);
    break;
  case WM_PAINT: {
    BeginPaint(hWnd, &g_PaintStruct);
    RECT rect;
    GetClientRect(hWnd, &rect);
    FillRect(g_PaintStruct.hdc, &rect, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

    char text[MAX_PATH];
    memset(text, 0, sizeof(text));
    if (CAccountConfig::m_cpSelf != nullptr) {
      _snprintf_s(text, sizeof(text), _TRUNCATE, "%s  SID(%d)", GetShortFileName(CAccountConfig::m_cpSelf->m_szModuleFileName).c_str(),
                  CAccountConfig::m_cpSelf->GetSID());
      TextOutA(g_PaintStruct.hdc, 5, 5, text, strlen(text));
    }

    bool bPermissionIP = false;
    if (CPermistionIP::m_cpSelf != nullptr) {
      bPermissionIP = CPermistionIP::m_cpSelf->m_bEnable;
    }
    _snprintf_s(text, sizeof(text), _TRUNCATE, "%s", bPermissionIP ? "yes" : "no");
    TextOutA(g_PaintStruct.hdc, g_PermissionIPButton.m_nX + g_PermissionIPButton.m_nWidth + 5, g_PermissionIPButton.m_nY, text, strlen(text));

    bool bEnterTraceLog = CEnterTraceLog::m_cpSelf != nullptr ? CEnterTraceLog::m_cpSelf->m_bOutput : false;
    _snprintf_s(text, sizeof(text), _TRUNCATE, "%s", bEnterTraceLog ? "yes" : "no");
    TextOutA(g_PaintStruct.hdc, g_EnterTraceLogButton.m_nX + g_EnterTraceLogButton.m_nWidth + 5, g_EnterTraceLogButton.m_nY, text, strlen(text));

    if (NOutputTextMgr::m_cpSelf != nullptr) {
      g_nLastOutputLineCnt = NOutputTextMgr::m_cpSelf->GetMaxLineCnt();
      int nLine = 0;
      for (int nY = 300; nY > 60; nY -= 16, ++nLine) {
        std::string note = NOutputTextMgr::m_cpSelf->GetNote(g_nLastOutputLineCnt - nLine);
        if (note.empty()) {
          break;
        }
        TextOutA(g_PaintStruct.hdc, 10, nY, note.c_str(), note.length());
      }
    }

    int nAdminCnt = 0;
    if (CAdminServer::m_cpSelf != nullptr) {
      nAdminCnt = CAdminServer::m_cpSelf->m_SessionCount;
    }
    int nCharacterCnt = 0;
    if (CCharacterServer::m_cpSelf != nullptr) {
      nCharacterCnt = CCharacterServer::m_cpSelf->m_SessionCount;
    }
    int nUserCnt = 0;
    if (CUserServer::m_cpSelf != nullptr) {
      nUserCnt = CUserServer::m_cpSelf->m_SessionCount;
    }
    _snprintf_s(text, sizeof(text), _TRUNCATE, "User: %d HSVR: %d Admin: %d", nUserCnt, nCharacterCnt, nAdminCnt);
    TextOutA(g_PaintStruct.hdc, 10, 332, text, strlen(text));
    EndPaint(hWnd, &g_PaintStruct);
    break;
  }
  case WM_CLOSE:
    NMessageMgr::m_cpSelf->Post(CAccountServerMgr::m_cpSelf->GetMyID(), CAccountServerMgr::MSG_THREAD_QUIT, 0, 0);
    return 0;
  case WM_COMMAND:
    switch (LOWORD(wParam)) {
    case BUTTON_ENTER_TRACE_LOG: {
      bool bEnterTraceLog = CEnterTraceLog::m_cpSelf != nullptr ? CEnterTraceLog::m_cpSelf->m_bOutput : false;
      CEnterTraceLog::m_cpSelf->m_bOutput = !bEnterTraceLog;
      InvalidateRect(hWnd, nullptr, FALSE);
      break;
    }
    case BUTTON_PERMISSION_IP: {
      bool bPermissionIP = false;
      if (CPermistionIP::m_cpSelf != nullptr) {
        bPermissionIP = CPermistionIP::m_cpSelf->m_bEnable;
      }
      if (CPermistionIP* pPermissionIP = CPermistionIP::m_cpSelf) {
        pPermissionIP->m_bEnable = !bPermissionIP;
      }
      InvalidateRect(hWnd, nullptr, FALSE);
      break;
    }
    }
    break;
  case WM_TIMER:
    if (g_nLastOutputLineCnt != NOutputTextMgr::m_cpSelf->GetMaxLineCnt()) {
      InvalidateRect(hWnd, nullptr, FALSE);
    }
    break;
  case WM_RBUTTONDOWN:
    InvalidateRect(hWnd, nullptr, TRUE);
    break;
  }
  return DefWindowProcA(hWnd, message, wParam, lParam);
}

// OFFSET: 0x00405A1D
// FUNCTION: fn_00187
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
  if (!InitInstance(hInstance, nCmdShow)) {
    MessageBoxA(nullptr, "failed init window", nullptr, 0);
    return 0;
  }

  std::pair<bool, std::string> ret = CreateInstances();
  if (!ret.first) {
    MessageBoxA(nullptr, ret.second.c_str(), "Startup", 0);
    return 0;
  }

  SetTimer(g_hWnd, 0, 1000, nullptr);
  CAccountServerMgr::m_cpSelf->Start();

  MSG msg = {};
  while (CAccountServerMgr::m_cpSelf->isRunning() || g_nLastOutputLineCnt != NOutputTextMgr::m_cpSelf->GetMaxLineCnt()) {
    if (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageA(&msg);
    } else {
      Sleep(100);
    }
  }

  CAccountServerMgr::m_cpSelf->End();
  DestroyInstances();
  return 0;
}
