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

// OFFSET: 0x00418998
// FUNCTION: fn_00936
void CInfoScript::Open(const char* pszFile) {
  m_mapInfo.clear();

  FILE* fp = fopen(pszFile, "r");
  if (fp == nullptr) {
    CCriticalErrorLog::GetObj()->Log(
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\infoscript.cpp",
        35, "%s open failed!", pszFile);
    return;
  }

  char buf[256];
  char szColumn[256];
  char szData[256];
  memset(buf, 0, sizeof(buf));
  memset(szColumn, 0, sizeof(szColumn));
  memset(szData, 0, sizeof(szData));

  while (!feof(fp)) {
    memset(buf, 0, sizeof(buf));
    fgets(buf, sizeof(buf), fp);
    if (strlen(buf) >= 3 && strstr(buf, "//") == nullptr) {
      sscanf(buf, "%s %s", szColumn, szData);
      _strupr(szColumn);
      printf("%s %s\n", szColumn, szData);
      m_mapInfo[szColumn] = szData;
    }
  }

  fclose(fp);
  _flushall();
}
