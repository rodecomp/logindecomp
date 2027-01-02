#pragma once

class NLinearPacketQueue;

class NPacketHandler {
public:
  /* 0004 */ NLinearPacketQueue* m_recvQueue;

  NPacketHandler();
  virtual unsigned int GetObjectID() = 0;
  // OFFSET: 0x00425B96
  // FUNCTION: fn_01361
  virtual int Process() {
    return 0;
  }
  // OFFSET: 0x00413608
  // FUNCTION: fn_00722
  virtual int Slot02(int, int) {
    return 0;
  }
  // OFFSET: 0x004133D6
  // FUNCTION: fn_00715
  virtual void Slot03(int) {
  }
  // FOLDED: fn_00715
  virtual void Slot04(int) {
  }
  // OFFSET: 0x0041343A
  // FUNCTION: fn_00719
  virtual void OnDisconnect(const char* in_pSourceFileName, int in_SourceLineNum) {
  }
  // FOLDED: fn_00715
  virtual void Slot06(int) {
  }
  // FOLDED: fn_00715
  virtual void Slot07(int) {
  }
  // OFFSET: 0x00425B99
  // FUNCTION: fn_01362
  virtual void SetRecvQueue(NLinearPacketQueue* in_recvQueue) {
    m_recvQueue = in_recvQueue;
  }
  virtual ~NPacketHandler();
};
