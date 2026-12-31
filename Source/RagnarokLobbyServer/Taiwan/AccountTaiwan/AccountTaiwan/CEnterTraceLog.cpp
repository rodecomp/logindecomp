#include "CEnterTraceLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <new>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// GLOBAL: gl_00014
CEnterTraceLog* CEnterTraceLog::m_cpSelf = nullptr;

// OFFSET: 0x00408607
// FUNCTION: fn_00301
CEnterTraceLog::CEnterTraceLog() : NFileLog("logs", "EnterTrace", false) {
}

// OFFSET: 0x0040863F
// FUNCTION: fn_00302
CEnterTraceLog::~CEnterTraceLog() {
}

// OFFSET: 0x00408681
// FUNCTION: fn_00303
void* CEnterTraceLog::ScalarDeletingDestructor(unsigned char flags) {
  this->CEnterTraceLog::~CEnterTraceLog();
  if (flags & 1) {
    ::operator delete(this, sizeof(CEnterTraceLog));
  }
  return this;
}

// OFFSET: 0x004086A6
// FUNCTION: fn_00304
bool CEnterTraceLog::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CEnterTraceLog();
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x00408713
// FUNCTION: fn_00305
void CEnterTraceLog::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040872B
// FUNCTION: fn_00306
void CEnterTraceLog::WriteTraceFmt(const char* in_pSourceFileName, int in_SourceLineNum, unsigned int in_key1, unsigned int in_key2, const char* in_pFmt, ...) {
  if (this == nullptr || !m_bOutput) {
    return;
  }

  char buffer[2048] = {0};
  va_list ap;
  va_start(ap, in_pFmt);
  _vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, in_pFmt, ap);

  const char* sourceFileName = in_pSourceFileName;
  if (strrchr(in_pSourceFileName, '\\') != nullptr) {
    sourceFileName = strrchr(in_pSourceFileName, '\\') + 1;
  }

  char fileName[1024];
  this->GetFileName(fileName, sizeof(fileName), m_FileIndex);

  NSyncObject sync(m_CS);
  FILE* fp = nullptr;
  if (fopen_s(&fp, fileName, "a") == 0 && fp != nullptr) {
    char source[260] = {0};
    _snprintf_s(source, sizeof(source), _TRUNCATE, "%s(%d)", sourceFileName, in_SourceLineNum);

    SYSTEMTIME st;
    GetLocalTime(&st);
    m_FileSize += fprintf(
      fp, "%-45s [%02d-%02d-%02d %02d:%02d:%02d.%03d] [%08X][%08X] %s\n", source, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
      st.wMilliseconds, in_key1, in_key2, buffer
    );
    if (m_FileSize > 0x300000) {
      ++m_FileIndex;
      m_FileSize = 0;
    }
    fclose(fp);
    fp = nullptr;
  } else {
    CreateDirectoryA(m_Path, nullptr);
  }
}
