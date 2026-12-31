#include "NODBCSessionMgr.h"

// GLOBAL: gl_00149
NODBCSessionMgr* NODBCSessionMgr::m_cpSelf;

// OFFSET: 0x0041E668
// FUNCTION: fn_01035
void NODBCSessionMgr::DestroyInstance() {
  if (m_cpSelf) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0041E972
// FUNCTION: fn_01039
void NODBCSessionMgr::Receive(unsigned int in_Msg, unsigned int in_wParam, unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}
