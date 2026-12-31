#pragma once

class NStreamOperationPacketLength {
public:
  // OFFSET: 0x00410E92
  // FUNCTION: fn_00601
  virtual int GetPacketLength(const char* in_pBuf, const unsigned int in_Bytes) {
    return -1;
  }
  // INLINED
  virtual ~NStreamOperationPacketLength() {
  }
};

static_assert(sizeof(NStreamOperationPacketLength) == 0x4, "");
