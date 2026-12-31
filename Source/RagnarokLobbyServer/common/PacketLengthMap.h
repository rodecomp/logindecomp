#pragma once

#include <map>
#include <utility>

class PacketLengthMap {
public:
  struct PacketLength {
    /* 0000 */ int length;
    /* 0004 */ int minimumLength;
    /* 0008 */ int flags;
  };

  /* 0000 */ std::map<int, PacketLength> m_packetLengths;

  PacketLengthMap();
  ~PacketLengthMap();
  void RegisterPacket(int header, int length, int minimumLength, int flags);
  void RegisterServerPackets();
  void RegisterClientPackets();
  void RegisterInitialClientPackets();
  std::pair<int, int> GetPacketLength(int header);
};

extern PacketLengthMap g_packetLengthMap;

static_assert(sizeof(PacketLengthMap::PacketLength) == 0xC, "");
static_assert(sizeof(PacketLengthMap) == 0x8, "");
