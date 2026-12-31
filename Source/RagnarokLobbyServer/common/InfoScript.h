#pragma once

#include "CriticalSection.h"

#include <map>
#include <string>

class CInfoScript {
public:
  /* 0004 */ CCriticalSection m_cs;
  /* 001C */ std::map<std::string, std::string> m_mapInfo;

  virtual ~CInfoScript();
  virtual void Open(const char* pszFile);

  CInfoScript();
  const char* GetInfo(const char* lpszColumn);
};

static_assert(sizeof(CInfoScript) == 0x24, "");
