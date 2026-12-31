#pragma once

#include <windows.h>
#include <map>
#include <string>
#include <vector>

class NOutputTextMgr {
public:
  static NOutputTextMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ unsigned int m_LineCnt;
  /* 000C */ CRITICAL_SECTION m_CS;
  /* 0024 */ std::map<unsigned int, std::vector<char>> m_Note;

  NOutputTextMgr();
  virtual ~NOutputTextMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  unsigned int GetMaxLineCnt();
  std::string GetNote(unsigned int in_Line);
  void Insert(std::string in_Text);
  static void InsertFmt(NOutputTextMgr* in_Mgr, const char* in_Fmt, ...);
};

static_assert(sizeof(NOutputTextMgr) == 0x2C, "");

// INLINED
static inline NOutputTextMgr* GetOutputTextMgr() {
  return NOutputTextMgr::m_cpSelf;
}
