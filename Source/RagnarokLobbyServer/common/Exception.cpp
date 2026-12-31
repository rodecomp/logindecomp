#include "Exception.h"
#include "CriticalSection.h"

#include <imagehlp.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// OFFSET: 0x00418D9A
// FUNCTION: fn_00948
LONG WINAPI ExceptionFilter(EXCEPTION_POINTERS* pExceptionInfo) {
  // GLOBAL: gl_00068
  static CCriticalSection cs;
  EnterCriticalSection(&cs.m_CriticalSection);

  SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
  if (SymInitialize(GetCurrentProcess(), nullptr, TRUE)) {
    FILE* fp = fopen("stackdump.txt", "at");
    if (fp != nullptr) {
      char szTime[256];
      memset(szTime, 0, sizeof(szTime));

      fprintf(fp, "------------------------------------------------------------------------\n");
      fprintf(fp, "Date : %s\n", _strdate(szTime));
      fprintf(fp, "Time : %s\n", _strtime(szTime));
      fprintf(fp, "Process ID : %x\n", GetCurrentProcessId());
      fprintf(fp, "Thread ID : %x\n\n", GetCurrentThreadId());
      fprintf(fp, "Exception Type : 0x%08x\n\n", pExceptionInfo->ExceptionRecord->ExceptionCode);

      HANDLE hProcess = GetCurrentProcess();
      HANDLE hThread = GetCurrentThread();
      PCONTEXT pContext = pExceptionInfo->ContextRecord;

      STACKFRAME sf = {0};
      sf.AddrPC.Offset = pContext->Eip;
      sf.AddrPC.Mode = AddrModeFlat;
      sf.AddrStack.Offset = pContext->Esp;
      sf.AddrStack.Mode = AddrModeFlat;
      sf.AddrFrame.Offset = pContext->Ebp;
      sf.AddrFrame.Mode = AddrModeFlat;

      for (int nCount = 0; nCount < 512; ++nCount) {
        if (sf.AddrPC.Offset == 0) {
          break;
        }

        if (!StackWalk(
                IMAGE_FILE_MACHINE_I386,
                hProcess,
                hThread,
                &sf,
                pContext,
                nullptr,
                SymFunctionTableAccess,
                SymGetModuleBase,
                nullptr)) {
          break;
        }

        DWORD dwDisplacement = 0;
        BYTE symbolBuffer[256];
        memset(symbolBuffer, 0, sizeof(symbolBuffer));
        PIMAGEHLP_SYMBOL pSymbol = reinterpret_cast<PIMAGEHLP_SYMBOL>(symbolBuffer);
        pSymbol->SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
        pSymbol->MaxNameLength = 253;

        if (SymGetSymFromAddr(hProcess, sf.AddrPC.Offset, &dwDisplacement, pSymbol)) {
          fprintf(fp, "0x%08x - %s() + %xh\n", sf.AddrPC.Offset, pSymbol->Name, sf.AddrPC.Offset - pSymbol->Address);
        } else {
          fprintf(fp, "0x%08x - [Unknown Symbol:Error %d]\n", sf.AddrPC.Offset, GetLastError());
        }

        IMAGEHLP_MODULE moduleInfo = {sizeof(IMAGEHLP_MODULE)};
        if (SymGetModuleInfo(hProcess, sf.AddrPC.Offset, &moduleInfo)) {
          fprintf(fp, "\t\t\t\tImageName:%s\n", moduleInfo.ImageName);
          fprintf(fp, "\t\t\t\tLoadedImageName:%s\n", moduleInfo.LoadedImageName);
        }

        IMAGEHLP_LINE line = { sizeof(IMAGEHLP_LINE) };
        for (DWORD i = 0; i < 512; ++i) {
          if (SymGetLineFromAddr(hProcess, sf.AddrPC.Offset - i, &dwDisplacement, &line)) {
            fprintf(fp, "\t\t\t\tFileName:%s\n", line.FileName);
            fprintf(fp, "\t\t\t\tLineNumber:%d\n", line.LineNumber);
            break;
          }
        }
      }

      fclose(fp);
      SymCleanup(hProcess);
      LeaveCriticalSection(&cs.m_CriticalSection);
    }
  }

  return EXCEPTION_EXECUTE_HANDLER;
}
