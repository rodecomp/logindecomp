#include "InfoScript.h"
#include "CCriticalErrorLog.h"

#include <stdio.h>
#include <string.h>

// OFFSET: 0x004186CF
// FUNCTION: fn_00927
CInfoScript::CInfoScript() {
}

// OFFSET: 0x00418860
// FUNCTION: fn_00933
CInfoScript::~CInfoScript() {
}

// OFFSET: 0x004188E1
// FUNCTION: fn_00935
const char* CInfoScript::GetInfo(const char* lpszColumn) {
  EnterCriticalSection(&m_cs.m_CriticalSection);
  const char* pszResult = nullptr;
  char szColumn[256];
  memset(szColumn, 0, sizeof(szColumn));
  strncpy(szColumn, lpszColumn, 255);
  _strupr(szColumn);

  std::map<std::string, std::string>::iterator iter = m_mapInfo.find(szColumn);
  if (m_mapInfo.end() != iter) {
    pszResult = iter->second.c_str();
  }

  LeaveCriticalSection(&m_cs.m_CriticalSection);
  return pszResult;
}

