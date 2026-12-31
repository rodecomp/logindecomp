#include "NLinearPacketQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <stdlib.h>

// OFFSET: 0x00425895
// FUNCTION: fn_01349
NLinearPacketQueue::NLinearPacketQueue(const int in_size) : m_size(in_size), m_buffer(nullptr), m_front(1), m_rear(1), m_end(in_size) {
  InitializeCriticalSection(&m_CS);
  m_buffer = static_cast<char*>(malloc(m_size));
}

// OFFSET: 0x004258D4
// FUNCTION: fn_01350
NLinearPacketQueue::~NLinearPacketQueue() {
  DeleteCriticalSection(&m_CS);
  if (m_buffer != nullptr) {
    free(m_buffer);
    m_buffer = nullptr;
  }
}

// OFFSET: 0x0042594C
// FUNCTION: fn_01352
char* NLinearPacketQueue::GetData(const unsigned int in_size) {
  NSyncObject sync(m_CS);
  if (this->GetUsedSize() < in_size) {
    return nullptr;
  }
  return m_buffer + m_front - 1;
}

// OFFSET: 0x00425994
// FUNCTION: fn_01353
int NLinearPacketQueue::GetDataSize() {
  NSyncObject sync(m_CS);
  return this->GetUsedSize();
}

// OFFSET: 0x004259CF
// FUNCTION: fn_01354
unsigned int NLinearPacketQueue::GetUsedSize() const {
  if (m_front < m_rear) {
    return m_rear - m_front;
  }
  if (m_front > m_rear) {
    return m_end - m_front + 1;
  }
  return 0;
}

// OFFSET: 0x004259E8
// FUNCTION: fn_01355
void NLinearPacketQueue::Init() {
  NSyncObject sync(m_CS);
  m_front = 1;
  m_rear = 1;
  m_end = m_size;
}

// OFFSET: 0x00425A27
// FUNCTION: fn_01356
bool NLinearPacketQueue::Put(const char* in_data, const int in_size) {
  NSyncObject sync(m_CS);
  bool success = false;
  if (m_front == m_rear) {
    if (m_size - 1 >= in_size) {
      memcpy_s(m_buffer, m_size - 1, in_data, in_size);
      m_end = m_size;
      m_front = 1;
      m_rear = in_size + 1;
      success = true;
    }
  } else if ((m_rear < m_end ? m_rear + 1 : 1) != m_front) {
    if (m_front < m_rear) {
      if (m_end - m_rear >= in_size) {
        memcpy_s(m_buffer + (m_rear - 1), m_end - m_rear, in_data, in_size);
        m_rear += in_size;
        success = true;
      } else {
        int available = m_front - 2;
        if (available >= in_size) {
          memcpy_s(m_buffer, available, in_data, in_size);
          m_end = m_rear - 1;
          m_rear = in_size + 1;
          success = true;
        }
      }
    } else if (m_front > m_rear) {
      int available = m_front - m_rear - 1;
      if (available >= in_size) {
        memcpy_s(m_buffer + (m_rear - 1), available, in_data, in_size);
        m_rear += in_size;
        success = true;
      }
    }
  }
  return success;
}

// OFFSET: 0x00425B0D
// FUNCTION: fn_01357
bool NLinearPacketQueue::Remove(const unsigned int in_size) {
  NSyncObject sync(m_CS);
  if (this->GetUsedSize() < in_size) {
    return false;
  }

  m_front += in_size;
  if (m_front > m_end) {
    m_front = 1;
  }
  return true;
}
