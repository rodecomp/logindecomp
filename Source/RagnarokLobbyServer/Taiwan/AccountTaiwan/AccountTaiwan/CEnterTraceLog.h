#pragma once

#include "RagnarokLobbyServer/common/NFileLog.h"

class CEnterTraceLog : public NFileLog {
public:
  static CEnterTraceLog* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  CEnterTraceLog();
  virtual ~CEnterTraceLog();
  void* ScalarDeletingDestructor(unsigned char flags);

  void WriteTraceFmt(const char* in_pSourceFileName, int in_SourceLineNum, unsigned int in_key1, unsigned int in_key2, const char* in_pFmt, ...);
};
