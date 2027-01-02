#pragma once

#include <map>
#include <tuple>
#include <utility>

class CCharacterServerPacketLengthMgr {
public:
  static CCharacterServerPacketLengthMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ std::map<int, std::pair<int, int>> m_PacketLengthMap;

  CCharacterServerPacketLengthMgr();
  virtual ~CCharacterServerPacketLengthMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  std::tuple<int, unsigned int, unsigned int> GetPacketLength(const int in_Header);
};

static_assert(sizeof(CCharacterServerPacketLengthMgr) == 0x10, "");
