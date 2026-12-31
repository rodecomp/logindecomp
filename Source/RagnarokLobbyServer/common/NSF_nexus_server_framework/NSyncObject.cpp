#include "NSyncObject.h"

// OFFSET: 0x00423380
// FUNCTION: fn_01258
NSyncObject::NSyncObject(CRITICAL_SECTION& in_CS) : m_CS(in_CS) {
  EnterCriticalSection(&m_CS);
}

// OFFSET: 0x004233A0
// FUNCTION: fn_01259
NSyncObject::~NSyncObject() {
  LeaveCriticalSection(&m_CS);
}
