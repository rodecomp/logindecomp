#pragma once

#include <windows.h>

class NLinearPacketQueue {
public:
  /* 0004 */ unsigned int m_size;
  /* 0008 */ char* m_buffer;
  /* 000C */ CRITICAL_SECTION m_CS;
  /* 0024 */ unsigned int m_front;
  /* 0028 */ unsigned int m_rear;
  /* 002C */ unsigned int m_end;

  NLinearPacketQueue(const int in_size);
  virtual ~NLinearPacketQueue();

  char* GetData(const unsigned int in_size);
  int GetDataSize();
  unsigned int GetUsedSize() const;
  void Init();
  bool Put(const char* in_data, const int in_size);
  bool Remove(const unsigned int in_size);
};

static_assert(sizeof(NLinearPacketQueue) == 0x30, "");
