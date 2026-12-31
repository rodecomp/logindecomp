#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>

class NMyMiniDumpUnhandledExceptionHandler {
public:
  typedef void (*USER_FUNC)();

  class CStackDumpFile {
  public:
    /* 0000 */ HANDLE m_hFile;

    // INLINED
    __forceinline CStackDumpFile(const char* in_pFileName) {
      m_hFile = CreateFileA(in_pFileName, GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    ~CStackDumpFile();

    // INLINED
    bool isOK() const {
      return m_hFile != INVALID_HANDLE_VALUE;
    }

    DWORD Write(const char* in_pFmt, ...);
  };

  struct DumpThreadParam {
    /* 0000 */ DWORD m_dwThreadId;
    /* 0004 */ EXCEPTION_POINTERS* m_pExceptionInfo;
    /* 0008 */ HMODULE m_hDll;
  };

  static NMyMiniDumpUnhandledExceptionHandler* m_cpSelf;
  static USER_FUNC m_pUserFunc;
  static char m_MyPath[MAX_PATH];
  static char m_MyExeName[MAX_PATH];
  static char m_TimeStamp[20];

  static bool CreateInstance(USER_FUNC in_pUserFunc);
  static void DestroyInstance();
  static void RemoveOldDumpFiles();
  static unsigned int __stdcall MiniDumpWriteDumpThread(void* in_pParam);
  static void GetExceptionPointers(DWORD in_dwExceptionCode, EXCEPTION_POINTERS** out_ppExceptionPointers);
  static void PureCallHandler();
  static void TerminateHandler();
  static void UnexpectedHandler();
  static int NewHandler(size_t in_Size);
  static void InvalidParameterHandler(const wchar_t* in_pExpression, const wchar_t* in_pFunction, const wchar_t* in_pFile, unsigned int in_Line, uintptr_t in_pReserved);
  static void SigabrtHandler(int in_Sig);
  static void SigfpeHandler(int in_Sig);
  static void SigillHandler(int in_Sig);
  static void SigintHandler(int in_Sig);
  static void SigsegvHandler(int in_Sig);
  static void SigtermHandler(int in_Sig);
  static LONG WINAPI MyUnhandledExceptionFilter(EXCEPTION_POINTERS* in_pExceptionInfo);
  static void SetProcessExceptionHandlers();
  static void SetThreadExceptionHandlers();

  /* 0004 */ bool m_bOK;

  // INLINED
  virtual ~NMyMiniDumpUnhandledExceptionHandler() {
  }

  NMyMiniDumpUnhandledExceptionHandler(USER_FUNC in_pUserFunc);

  // INLINED
  bool isOK() const {
    return m_bOK;
  }

private:
  static void WriteStackDump(EXCEPTION_POINTERS* in_pExceptionInfo, const SYSTEMTIME& in_st);
  static void CreateMiniDump(EXCEPTION_POINTERS* in_pExceptionInfo);
};

static_assert(sizeof(NMyMiniDumpUnhandledExceptionHandler) == 0x8, "");
