#pragma once

#include <map>
#include <utility>

class CCharacterServerPacketLengthMgr {
public:
  static CCharacterServerPacketLengthMgr* m_cpSelf;

  static bool CreateInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::map<int, std::pair<int, int>> m_PacketLengthMap;

  CCharacterServerPacketLengthMgr();
  virtual ~CCharacterServerPacketLengthMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CCharacterServerPacketLengthMgr) == 0x10, "");
