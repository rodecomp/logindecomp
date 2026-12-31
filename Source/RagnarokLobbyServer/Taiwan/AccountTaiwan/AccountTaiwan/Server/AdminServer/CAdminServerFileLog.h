#pragma once

#include "RagnarokLobbyServer/common/NFileLog.h"

class CAdminServerFileLog : public NFileLog {
public:
  static CAdminServerFileLog* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  CAdminServerFileLog();
  virtual ~CAdminServerFileLog();
  void* ScalarDeletingDestructor(unsigned char flags);
};
