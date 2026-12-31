#include "NODBCSessionThread.h"

// OFFSET: 0x0042F50B
// FUNCTION: fn_01386
void NODBCSessionThread::PostThreadQuitMessage() {
  m_MessageQueue.Put(0x40000, 0, 0);
}

// OFFSET: 0x0042F529
// FUNCTION: fn_01388
bool NODBCSessionThread::Start() {
  return Begin();
}

// OFFSET: 0x0042F531
// FUNCTION: fn_01389
void NODBCSessionThread::Stop() {
  End();
}
