#include "NUtil.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"
#include <windows.h>
#include <map>
#include <stdarg.h>
#include <stdio.h>

namespace {
struct Buffer {
  /* 0000 */ char m_Buffer[2048];
};

class ThreadSafeBuffer {
private:
  /* 0004 */ CRITICAL_SECTION m_CS;
  /* 001C */ std::map<int, Buffer> m_BufferMap;

public:
  ThreadSafeBuffer();
  virtual ~ThreadSafeBuffer();

  char* GetBuffer();
};

// OFFSET: 0x004205C8
// FUNCTION: fn_01108
ThreadSafeBuffer::ThreadSafeBuffer() {
  InitializeCriticalSection(&m_CS);
}

// OFFSET: 0x004206F6
// FUNCTION: fn_01112
ThreadSafeBuffer::~ThreadSafeBuffer() {
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x004207CF
// FUNCTION: fn_01115
char* ThreadSafeBuffer::GetBuffer() {
  NSyncObject sync(m_CS);
  int hThread = reinterpret_cast<int>(GetCurrentThread());
  if (m_BufferMap.find(hThread) == m_BufferMap.end()) {
    Buffer buffer = {};
    m_BufferMap[hThread] = buffer;
  }
  return m_BufferMap[hThread].m_Buffer;
}
}

// OFFSET: 0x0042087B
// FUNCTION: fn_01116
const char* GetFormatString(const char* in_pFmt, ...) {
  // GLOBAL: gl_00118
  static ThreadSafeBuffer formatBuffer;
  va_list ap;
  va_start(ap, in_pFmt);
  _vsnprintf(formatBuffer.GetBuffer(), 2048, in_pFmt, ap);
  va_end(ap);
  return formatBuffer.GetBuffer();
}

// OFFSET: 0x0042090C
// FUNCTION: fn_01117
const char* GetResultString(const std::tuple<bool, std::string, std::string, int>& in_Ret) {
  // GLOBAL: gl_00119
  static ThreadSafeBuffer resultBuffer;
  _snprintf_s(resultBuffer.GetBuffer(), 2048, _TRUNCATE, "%s\n%s(%d)", std::get<1>(in_Ret).c_str(), std::get<2>(in_Ret).c_str(), std::get<3>(in_Ret));
  return resultBuffer.GetBuffer();
}
