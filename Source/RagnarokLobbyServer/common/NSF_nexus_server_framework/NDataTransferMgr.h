#pragma once

#include <windows.h>
#include <map>
#include <string>
#include <vector>

class NDataTransferMgr {
public:
  static NDataTransferMgr* m_cpSelf;

  // INLINED
  static NDataTransferMgr* GetObj() {
    return m_cpSelf;
  }

  class lcData {
  public:
    /* 0004 */ std::vector<unsigned char> m_Data;
    /* 0010 */ unsigned int m_Time;

    lcData(const std::vector<unsigned char>& in_Data, const unsigned int in_Time);
    lcData();
    // OFFSET: 0x0043CB7F
    // FUNCTION: fn_01846
    virtual ~lcData() {
    }

    lcData& operator=(const lcData& in_rhs);
  };

  /* 0000 */ char hiddenMembers_0000[0x08];
  /* 0008 */ CRITICAL_SECTION m_CS;
  /* 0020 */ std::map<unsigned int, lcData> m_DataContainer;

  unsigned int Put(const std::vector<unsigned char>& in_Data);
  unsigned int Put(const std::string in_Data);
};

static_assert(sizeof(NDataTransferMgr::lcData) == 0x14, "");
static_assert(sizeof(NDataTransferMgr) == 0x28, "");
