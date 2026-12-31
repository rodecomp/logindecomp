#pragma once

#include <map>
#include <utility>

class CUserServerPacketLengthMgr {
public:
  static CUserServerPacketLengthMgr* m_cpSelf;

  static bool CreateInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::map<int, std::pair<int, int>> m_PacketLengthMap;

  CUserServerPacketLengthMgr();
  virtual ~CUserServerPacketLengthMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CUserServerPacketLengthMgr) == 0x10, "");
