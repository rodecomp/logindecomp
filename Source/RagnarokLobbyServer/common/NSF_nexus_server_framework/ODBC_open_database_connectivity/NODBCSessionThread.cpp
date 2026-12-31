#include "NODBCSessionThread.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NUtil.h"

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

// OFFSET: 0x0042F3AE
// FUNCTION: fn_01381
NODBCSessionThread::NODBCSessionThread(NODBCSessionMgr::LogFunction in_Log)
  : NThread("ODBCSessionThread"), m_Log(in_Log) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  m_bOK = true;
}

// OFFSET: 0x0042F445
// FUNCTION: fn_01382
NODBCSessionThread::~NODBCSessionThread() {
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x0042F539
// FUNCTION: fn_01390
unsigned int NODBCSessionThread::ThreadFunction() {
  for (;;) {
    if (WaitForSingleObject(m_MessageQueue.GetSemaphoreHandle(), INFINITE) == WAIT_OBJECT_0) {
      auto message = m_MessageQueue.Get();
      if (std::get<0>(message) == true) {
        switch (std::get<1>(message)) {
        case 0x40000:
          return 0;
        case 0x40001:
          NODBCSessionObject* object = reinterpret_cast<NODBCSessionObject*>(std::get<2>(message));
          if (object) {
            auto result = object->Connect();
            if (!std::get<0>(result) && m_Log) {
              m_Log("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionthread.cpp", 73, GetResultString(result));
            }
            NMessageMgr::m_cpSelf->Post(NODBCSessionMgr::m_cpSelf->GetMyID(), 0x30000, reinterpret_cast<unsigned int>(object), 0);
          }
          break;
        }
      }
    }
    Sleep(10);
  }
}
