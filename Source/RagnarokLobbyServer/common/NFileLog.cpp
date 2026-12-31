#include "NFileLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <io.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// OFFSET: 0x0041913F
// FUNCTION: fn_00949
NFileLog::NFileLog(const char* in_pFolder, const char* in_pName, bool in_bOutput) : m_bOutput(in_bOutput), m_FileIndex(0), m_FileSize(0) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  SecureZeroMemory(m_FileName, sizeof(m_FileName));
  if (this->Create(in_pFolder, in_pName)) {
    m_bOK = true;
  }
}

// OFFSET: 0x0041919D
// FUNCTION: fn_00950
NFileLog::~NFileLog() {
  DeleteCriticalSection(&m_CS);
}

// INLINED
__forceinline int NFileLog::GetFileIndex() {
  int lastIndex = -1;
  int index = 0;
  while (true) {
    char fileName[1024] = {0};
    this->GetFileName(fileName, sizeof(fileName), index);
    if (_access(fileName, 0) != 0) {
      break;
    }
    lastIndex = index;
    ++index;
  }

  if (lastIndex >= 0) {
    char fileName[1024] = {0};
    this->GetFileName(fileName, sizeof(fileName), lastIndex);
    FILE* fp = nullptr;
    if (fopen_s(&fp, fileName, "r") == 0 && fp != nullptr) {
      fseek(fp, 0, SEEK_END);
      m_FileSize = ftell(fp);
      fclose(fp);
      if (m_FileSize < 0x300000) {
        return lastIndex;
      }
    }
  }

  m_FileSize = 0;
  return index;
}

// OFFSET: 0x00419201
// FUNCTION: fn_00952
bool NFileLog::Create(const char* in_pFolder, const char* in_pName) {
  char currentDirectory[1024] = {0};
  GetCurrentDirectoryA(sizeof(currentDirectory), currentDirectory);
  _snprintf_s(m_Path, sizeof(m_Path), _TRUNCATE, "%s\\%s", currentDirectory, in_pFolder);
  CreateDirectoryA(m_Path, nullptr);

  SYSTEMTIME st;
  GetLocalTime(&st);
  _snprintf_s(m_FileName, sizeof(m_FileName), _TRUNCATE, "%s\\%s(%04d%02d%02d)", m_Path, in_pName, st.wYear, st.wMonth, st.wDay);
  this->DeleteLogFile(m_Path, in_pName, 90);

  m_FileIndex = this->GetFileIndex();
  return static_cast<unsigned int>(m_FileIndex) <= 9999;
}

// OFFSET: 0x0041940A
// FUNCTION: fn_00953
void NFileLog::DeleteLogFile(const char* in_pPath, const char* in_pName, unsigned int in_Days) {
  if (in_Days > 365) {
    return;
  }

  __time32_t time = _time32(nullptr) - in_Days * 24 * 60 * 60;
  tm date = *_localtime32(&time);

  char prefix[260] = {0};
  _snprintf_s(prefix, sizeof(prefix), _TRUNCATE, "%s(%04d%02d%2d)", in_pName, date.tm_year + 1900, date.tm_mon, date.tm_mday);

  char findPath[1024] = {0};
  _snprintf_s(findPath, sizeof(findPath), _TRUNCATE, "%s\\%s*.*", in_pPath, in_pName);

  WIN32_FIND_DATAA findData = {0};
  HANDLE hFind = FindFirstFileA(findPath, &findData);
  if (hFind == INVALID_HANDLE_VALUE) {
    return;
  }

  do {
    if (strncmp(findData.cFileName, prefix, strlen(prefix)) < 0) {
      char deletePath[260] = {0};
      _snprintf_s(deletePath, sizeof(deletePath), _TRUNCATE, "%s\\%s", in_pPath, findData.cFileName);
      _unlink(deletePath);
    }
  } while (FindNextFileA(hFind, &findData));
  FindClose(hFind);
}

// OFFSET: 0x0041959E
// FUNCTION: fn_00954
void NFileLog::GetFileName(char* out_pFileName, const size_t in_Size, int in_FileIndex) {
  if (in_FileIndex == 0) {
    _snprintf_s(out_pFileName, in_Size, _TRUNCATE, "%s.txt", m_FileName);
  } else {
    _snprintf_s(out_pFileName, in_Size, _TRUNCATE, "%s-%04d.txt", m_FileName, in_FileIndex);
  }
}

// OFFSET: 0x004195E2
// FUNCTION: fn_00955
void NFileLog::WriteFmt(const char* in_pSourceFileName, int in_SourceLineNum, const char* in_pFmt, ...) {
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
      fp, "%-33s [%02d-%02d-%02d %02d:%02d:%02d.%03d] %s\n", source, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, buffer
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
