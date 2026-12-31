#include "NMyMiniDumpUnhandledExceptionHandler.h"

#include <dbghelp.h>
#include <intrin.h>
#include <io.h>
#include <new.h>
#include <process.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <exception>
#include <new>
#include <string>
#include <vector>

typedef BOOL(WINAPI* MINIDUMPWRITEDUMP)(
  HANDLE hProcess,
  DWORD dwPid,
  HANDLE hFile,
  MINIDUMP_TYPE DumpType,
  CONST PMINIDUMP_EXCEPTION_INFORMATION ExceptionParam,
  CONST PMINIDUMP_USER_STREAM_INFORMATION UserStreamParam,
  CONST PMINIDUMP_CALLBACK_INFORMATION CallbackParam
);

namespace {
struct DumpFileSortComp {
  bool operator()(const std::string in_LHS, const std::string in_RHS) const;
};
}

// GLOBAL: gl_00093
NMyMiniDumpUnhandledExceptionHandler* NMyMiniDumpUnhandledExceptionHandler::m_cpSelf = nullptr;
// GLOBAL: gl_00094
NMyMiniDumpUnhandledExceptionHandler::USER_FUNC NMyMiniDumpUnhandledExceptionHandler::m_pUserFunc = nullptr;
// GLOBAL: gl_00095
char NMyMiniDumpUnhandledExceptionHandler::m_MyPath[MAX_PATH];
// GLOBAL: gl_00096
char NMyMiniDumpUnhandledExceptionHandler::m_MyExeName[MAX_PATH];
// GLOBAL: gl_00098
char NMyMiniDumpUnhandledExceptionHandler::m_TimeStamp[20];

// OFFSET: 0x0041B3C1
// FUNCTION: fn_00982
inline NMyMiniDumpUnhandledExceptionHandler::CStackDumpFile::~CStackDumpFile() {
  if (m_hFile != INVALID_HANDLE_VALUE) {
    CloseHandle(m_hFile);
    m_hFile = INVALID_HANDLE_VALUE;
  }
}

// OFFSET: 0x0041D95B
// FUNCTION: fn_00996
DWORD NMyMiniDumpUnhandledExceptionHandler::CStackDumpFile::Write(const char* in_pFmt, ...) {
  char buffer[1024] = {0};
  va_list ap;
  va_start(ap, in_pFmt);
  _vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, in_pFmt, ap);
  DWORD written = 0;
  WriteFile(m_hFile, buffer, strlen(buffer), &written, nullptr);
  return written;
}

// INLINED
__forceinline void NMyMiniDumpUnhandledExceptionHandler::WriteStackDump(EXCEPTION_POINTERS* in_pExceptionInfo, const SYSTEMTIME& in_st) {
  SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
  if (!SymInitialize(GetCurrentProcess(), nullptr, TRUE)) {
    return;
  }

  CStackDumpFile file("StackDump.txt");
  if (!file.isOK()) {
    return;
  }

  SetFilePointer(file.m_hFile, 0, nullptr, FILE_END);
  file.Write("*------------------------------------------------------------*\r\n");
  file.Write(
    "\xB3\xAF\xC2\xA5:%d\xB3\xE2%d\xBF\xF9%d\xC0\xCF_%d\xBD\xC3%d\xBA\xD0%d\xC3\xCA\r\n",
    in_st.wYear,
    in_st.wMonth,
    in_st.wDay,
    in_st.wHour,
    in_st.wMinute,
    in_st.wSecond
  );
  file.Write("Process:%x\r\n", GetCurrentProcessId());
  file.Write("Thread:%x\r\n", GetCurrentThreadId());
  file.Write("\r\n");
  file.Write("Exception Type:0x%08x\r\n", in_pExceptionInfo->ExceptionRecord->ExceptionCode);

  HANDLE hProcess = GetCurrentProcess();
  HANDLE hThread = GetCurrentThread();
  PCONTEXT pContext = in_pExceptionInfo->ContextRecord;

  STACKFRAME stackFrame = {0};
  stackFrame.AddrPC.Offset = pContext->Eip;
  stackFrame.AddrPC.Mode = AddrModeFlat;
  stackFrame.AddrStack.Offset = pContext->Esp;
  stackFrame.AddrStack.Mode = AddrModeFlat;
  stackFrame.AddrFrame.Offset = pContext->Ebp;
  stackFrame.AddrFrame.Mode = AddrModeFlat;

  file.Write("\r\n");
  file.Write("eax: 0x%08x\tebx: 0x%08x\r\n", pContext->Eax, pContext->Ebx);
  file.Write("ecx: 0x%08x\tedx: 0x%08x\r\n", pContext->Ecx, pContext->Edx);
  file.Write("esi: 0x%08x\tedi: 0x%08x\r\n", pContext->Esi, pContext->Edi);
  file.Write("ebp: 0x%08x\tesp: 0x%08x\r\n", pContext->Ebp, pContext->Esp);
  file.Write("\r\n");

  for (int frameIdx = 0; frameIdx < 512; ++frameIdx) {
    if (stackFrame.AddrPC.Offset == 0) {
      break;
    }
    if (!StackWalk(IMAGE_FILE_MACHINE_I386, hProcess, hThread, &stackFrame, pContext, nullptr, SymFunctionTableAccess, SymGetModuleBase, nullptr)) {
      break;
    }

    DWORD displacement = 0;
    char symBuf[256] = {0};
    PIMAGEHLP_SYMBOL pSymbol = reinterpret_cast<PIMAGEHLP_SYMBOL>(symBuf);
    pSymbol->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
    pSymbol->MaxNameLength = 253;

    if (SymGetSymFromAddr(hProcess, stackFrame.AddrPC.Offset, &displacement, pSymbol)) {
      file.Write("0x%08x - %s() + %xh\r\n", stackFrame.AddrPC.Offset, pSymbol->Name, stackFrame.AddrPC.Offset - pSymbol->Address);
    } else {
      file.Write("0x%08x - [Unknown Symbol:Error %d]\r\n", stackFrame.AddrPC.Offset, GetLastError());
    }

    IMAGEHLP_MODULE moduleInfo = {sizeof(IMAGEHLP_MODULE)};
    if (SymGetModuleInfo(hProcess, stackFrame.AddrPC.Offset, &moduleInfo)) {
      file.Write("\t\t\t\tImageName:%s\r\n", moduleInfo.ImageName);
      file.Write("\t\t\t\tLoadedImageName:%s\r\n", moduleInfo.LoadedImageName);
    }

    IMAGEHLP_LINE lineInfo = {sizeof(IMAGEHLP_LINE)};
    for (int offset = 0; offset < 512; ++offset) {
      if (SymGetLineFromAddr(hProcess, stackFrame.AddrPC.Offset - offset, &displacement, &lineInfo)) {
        file.Write("\t\t\t\tFileName:%s\r\n", lineInfo.FileName);
        file.Write("\t\t\t\tLineNumber:%d\r\n", lineInfo.LineNumber);
        break;
      }
    }
  }

  const unsigned char* pStack = reinterpret_cast<const unsigned char*>(pContext->Esp);
  file.Write("\r\n");
  file.Write("stack %08x - %08x\r\n", pStack, pStack + 0x400);
  for (int row = 0; row < 16; ++row) {
    file.Write("%08X : ", pStack + row * 16);
    for (int col = 0; col < 16; ++col) {
      file.Write("%02X ", pStack[row * 16 + col]);
    }
    file.Write("\r\n");
  }

  SymCleanup(hProcess);
}

// INLINED
__forceinline void NMyMiniDumpUnhandledExceptionHandler::CreateMiniDump(EXCEPTION_POINTERS* in_pExceptionInfo) {
  SYSTEMTIME st;
  GetLocalTime(&st);

  HMODULE hDll = LoadLibraryA("dbghelp.dll");
  if (hDll == nullptr) {
    return;
  }

  if (in_pExceptionInfo->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW) {
    DumpThreadParam param;
    param.m_dwThreadId = GetCurrentThreadId();
    param.m_pExceptionInfo = in_pExceptionInfo;
    param.m_hDll = hDll;
    HANDLE hThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0x400000, MiniDumpWriteDumpThread, &param, 0, nullptr));
    WaitForSingleObject(hThread, INFINITE);
    CloseHandle(hThread);
    return;
  }

  char dumpPath[MAX_PATH] = "unknown.dmp";
  _snprintf_s(m_TimeStamp, sizeof(m_TimeStamp), _TRUNCATE, "%04d%02d%02d%02d%02d%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
  _snprintf_s(dumpPath, sizeof(dumpPath), _TRUNCATE, "%s\\%s.%s.dmp", m_MyPath, m_MyExeName, m_TimeStamp);

  HANDLE hFile = CreateFileA(dumpPath, GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (hFile == INVALID_HANDLE_VALUE) {
    return;
  }

  MINIDUMP_EXCEPTION_INFORMATION exInfo;
  exInfo.ThreadId = GetCurrentThreadId();
  exInfo.ExceptionPointers = in_pExceptionInfo;
  exInfo.ClientPointers = FALSE;

  MINIDUMP_CALLBACK_INFORMATION mci;
  mci.CallbackRoutine = nullptr;
  mci.CallbackParam = nullptr;

  MINIDUMPWRITEDUMP pDump = reinterpret_cast<MINIDUMPWRITEDUMP>(GetProcAddress(hDll, "MiniDumpWriteDump"));
  if (pDump == nullptr) {
    return;
  }

  HANDLE hProcess = GetCurrentProcess();
  DWORD dwProcessId = GetCurrentProcessId();
  if (!pDump(hProcess, dwProcessId, hFile, MiniDumpNormal, &exInfo, nullptr, &mci)) {
    return;
  }

  CloseHandle(hFile);
  FreeLibrary(hDll);
  WriteStackDump(in_pExceptionInfo, st);
  if (m_pUserFunc != nullptr) {
    m_pUserFunc();
  }
}

// OFFSET: 0x0041B336
// FUNCTION: fn_00981
NMyMiniDumpUnhandledExceptionHandler::NMyMiniDumpUnhandledExceptionHandler(USER_FUNC in_pUserFunc) : m_bOK(false) {
  m_pUserFunc = in_pUserFunc;
  GetModuleFileNameA(nullptr, m_MyPath, sizeof(m_MyPath));
  if (strrchr(m_MyPath, '\\') != nullptr) {
    strncpy_s(m_MyExeName, sizeof(m_MyExeName), strrchr(m_MyPath, '\\') + 1, _TRUNCATE);
    *strrchr(m_MyPath, '\\') = '\0';
    *strrchr(m_MyExeName, '.') = '\0';
    SetProcessExceptionHandlers();
    SetThreadExceptionHandlers();
    m_bOK = true;
  }
}

// OFFSET: 0x0041B404
// FUNCTION: fn_00983
bool DumpFileSortComp::operator()(const std::string in_LHS, const std::string in_RHS) const {
  return in_LHS.compare(in_RHS) > 0;
}

// OFFSET: 0x0041B46D
// FUNCTION: fn_00985
bool NMyMiniDumpUnhandledExceptionHandler::CreateInstance(USER_FUNC in_pUserFunc) {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) NMyMiniDumpUnhandledExceptionHandler(in_pUserFunc);
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  RemoveOldDumpFiles();
  return true;
}

// OFFSET: 0x0041B4DF
// FUNCTION: fn_00986
unsigned int __stdcall NMyMiniDumpUnhandledExceptionHandler::MiniDumpWriteDumpThread(void* in_pParam) {
  DumpThreadParam* pParam = static_cast<DumpThreadParam*>(in_pParam);
  SYSTEMTIME st;
  GetLocalTime(&st);

  if (pParam->m_hDll != nullptr) {
    MINIDUMPWRITEDUMP pDump = reinterpret_cast<MINIDUMPWRITEDUMP>(GetProcAddress(pParam->m_hDll, "MiniDumpWriteDump"));
    if (pDump == nullptr) {
      char dumpPath[MAX_PATH] = "unknown.dmp";
      _snprintf_s(m_TimeStamp, sizeof(m_TimeStamp), _TRUNCATE, "%04d%02d%02d%02d%02d%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
      _snprintf_s(dumpPath, sizeof(dumpPath), _TRUNCATE, "%s\\%s.%s.dmp", m_MyPath, m_MyExeName, m_TimeStamp);

      HANDLE hFile = CreateFileA(dumpPath, GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (hFile != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION exInfo;
        exInfo.ThreadId = GetCurrentThreadId();
        exInfo.ExceptionPointers = pParam->m_pExceptionInfo;
        exInfo.ClientPointers = FALSE;

        MINIDUMP_CALLBACK_INFORMATION mci;
        mci.CallbackRoutine = nullptr;
        mci.CallbackParam = nullptr;

        HANDLE hProcess = GetCurrentProcess();
        DWORD dwProcessId = GetCurrentProcessId();
        if (!pDump(hProcess, dwProcessId, hFile, MiniDumpNormal, &exInfo, nullptr, &mci)) {
          return 0;
        }
        CloseHandle(hFile);
      }
    }
  }

  WriteStackDump(pParam->m_pExceptionInfo, st);
  if (m_pUserFunc != nullptr) {
    m_pUserFunc();
  }

  return 1;
}

// OFFSET: 0x0041BAF5
// FUNCTION: fn_00987
void NMyMiniDumpUnhandledExceptionHandler::RemoveOldDumpFiles() {
  char findPath[MAX_PATH] = "unknown.dmp";
  _snprintf_s(findPath, sizeof(findPath), _TRUNCATE, "%s\\%s.*.dmp", m_MyPath, m_MyExeName);

  std::vector<std::string> dumpFileList;
  WIN32_FIND_DATAA findData = {0};
  HANDLE hFind = FindFirstFileA(findPath, &findData);
  if (hFind != INVALID_HANDLE_VALUE) {
    do {
      dumpFileList.push_back(findData.cFileName);
    } while (FindNextFileA(hFind, &findData));
    FindClose(hFind);
  }

  std::sort(dumpFileList.begin(), dumpFileList.end(), DumpFileSortComp());

  for (int cnt = 1; cnt <= dumpFileList.size(); ++cnt) {
    if (cnt > 2) {
      char deletePath[MAX_PATH] = {0};
      _snprintf_s(deletePath, sizeof(deletePath), _TRUNCATE, "%s\\%s", m_MyPath, dumpFileList[cnt - 1].c_str());
      _unlink(deletePath);
    }
  }
}

// OFFSET: 0x0041BCB2
// FUNCTION: fn_00988
void NMyMiniDumpUnhandledExceptionHandler::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0041BCCA
// FUNCTION: fn_00989
void NMyMiniDumpUnhandledExceptionHandler::GetExceptionPointers(DWORD in_dwExceptionCode, EXCEPTION_POINTERS** out_ppExceptionPointers) {
  EXCEPTION_RECORD ExceptionRecord;
  CONTEXT ContextRecord;
  memset(&ExceptionRecord, 0, sizeof(EXCEPTION_RECORD));
  memset(&ContextRecord, 0, sizeof(CONTEXT));

  RtlCaptureContext(&ContextRecord);
  ContextRecord.ContextFlags = CONTEXT_CONTROL;
  ContextRecord.Eip = reinterpret_cast<DWORD>(_ReturnAddress());
  ContextRecord.Esp = reinterpret_cast<DWORD>(_AddressOfReturnAddress());
  ContextRecord.Ebp = *(reinterpret_cast<DWORD*>(_AddressOfReturnAddress()) - 1);

  SecureZeroMemory(&ExceptionRecord, sizeof(EXCEPTION_RECORD));
  ExceptionRecord.ExceptionCode = in_dwExceptionCode;
  ExceptionRecord.ExceptionAddress = _ReturnAddress();

  PEXCEPTION_RECORD pExceptionRecord = new EXCEPTION_RECORD;
  memcpy_s(pExceptionRecord, sizeof(EXCEPTION_RECORD), &ExceptionRecord, sizeof(EXCEPTION_RECORD));
  PCONTEXT pContextRecord = new CONTEXT;
  memcpy_s(pContextRecord, sizeof(CONTEXT), &ContextRecord, sizeof(CONTEXT));

  *out_ppExceptionPointers = new EXCEPTION_POINTERS;
  (*out_ppExceptionPointers)->ExceptionRecord = pExceptionRecord;
  (*out_ppExceptionPointers)->ContextRecord = pContextRecord;
}

// OFFSET: 0x0041CB55
// FUNCTION: fn_00992
LONG WINAPI NMyMiniDumpUnhandledExceptionHandler::MyUnhandledExceptionFilter(EXCEPTION_POINTERS* in_pExceptionInfo) {
  CreateMiniDump(in_pExceptionInfo);
  return EXCEPTION_EXECUTE_HANDLER;
}

// OFFSET: 0x0041D2A8
// FUNCTION: fn_00995
void NMyMiniDumpUnhandledExceptionHandler::SigfpeHandler(int in_Sig) {
  CreateMiniDump(static_cast<EXCEPTION_POINTERS*>(_pxcptinfoptrs));
}

// FOLDED: fn_00995
void NMyMiniDumpUnhandledExceptionHandler::SigsegvHandler(int in_Sig) {
  CreateMiniDump(static_cast<EXCEPTION_POINTERS*>(_pxcptinfoptrs));
}

// OFFSET: 0x0041BE01
// FUNCTION: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::PureCallHandler() {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// OFFSET: 0x0041C4AA
// FUNCTION: fn_00991
int NMyMiniDumpUnhandledExceptionHandler::NewHandler(size_t in_Size) {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
  return 0;
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::TerminateHandler() {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::UnexpectedHandler() {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::InvalidParameterHandler(
  const wchar_t* in_pExpression,
  const wchar_t* in_pFunction,
  const wchar_t* in_pFile,
  unsigned int in_Line,
  uintptr_t in_pReserved
) {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::SigabrtHandler(int in_Sig) {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::SigillHandler(int in_Sig) {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::SigintHandler(int in_Sig) {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// FOLDED: fn_00990
void NMyMiniDumpUnhandledExceptionHandler::SigtermHandler(int in_Sig) {
  EXCEPTION_POINTERS* pExceptionPtrs = nullptr;
  GetExceptionPointers(0, &pExceptionPtrs);
  CreateMiniDump(pExceptionPtrs);
}

// OFFSET: 0x0041D20A
// FUNCTION: fn_00993
void NMyMiniDumpUnhandledExceptionHandler::SetProcessExceptionHandlers() {
  SetUnhandledExceptionFilter(MyUnhandledExceptionFilter);
  _set_purecall_handler(PureCallHandler);
  _set_new_handler(NewHandler);
  _set_invalid_parameter_handler(InvalidParameterHandler);
  _set_abort_behavior(_CALL_REPORTFAULT, _CALL_REPORTFAULT);
  signal(SIGABRT, SigabrtHandler);
  signal(SIGINT, SigintHandler);
  signal(SIGTERM, SigtermHandler);
}

// OFFSET: 0x0041D268
// FUNCTION: fn_00994
void NMyMiniDumpUnhandledExceptionHandler::SetThreadExceptionHandlers() {
  set_terminate(TerminateHandler);
  set_unexpected(UnexpectedHandler);
  signal(SIGFPE, SigfpeHandler);
  signal(SIGILL, SigillHandler);
  signal(SIGSEGV, SigsegvHandler);
}
