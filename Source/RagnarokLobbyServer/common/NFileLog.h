#pragma once

#include <windows.h>

class NFileLog {
public:
  /* 0004 */ bool m_bOK;
  /* 0005 */ bool m_bOutput;
  /* 0008 */ CRITICAL_SECTION m_CS;
  /* 0020 */ char m_Path[1024];
  /* 0420 */ char m_FileName[1024];
  /* 0820 */ int m_FileIndex;
  /* 0824 */ int m_FileSize;

  NFileLog(const char* in_pFolder, const char* in_pName, bool in_bOutput);
  virtual ~NFileLog();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create(const char* in_pFolder, const char* in_pName);
  void DeleteLogFile(const char* in_pPath, const char* in_pName, unsigned int in_Days);
  int GetFileIndex();
  void GetFileName(char* out_pFileName, const size_t in_Size, int in_FileIndex);
  void WriteFmt(const char* in_pSourceFileName, int in_SourceLineNum, const char* in_pFmt, ...);
};

static_assert(sizeof(NFileLog) == 0x828, "");
