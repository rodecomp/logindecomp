#include <WinSock2.h>
#include "NNetworkMgr.h"
#include "NNetworkWorkThread.h"
#include "NStreamObjectMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NFileLog.h"

#include <new>

// GLOBAL: gl_00091
NFileLog* g_unknown_004B8C44 = nullptr;

// GLOBAL: gl_00041
NNetworkMgr* NNetworkMgr::m_cpSelf = nullptr;

// OFFSET: 0x00423846
// FUNCTION: fn_01274
NNetworkMgr::NNetworkMgr() : m_hCompletionPort(nullptr), m_threadCount(32) {
  m_bOK = false;
  if (this->Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x00423891
// FUNCTION: fn_01275
NNetworkMgr::~NNetworkMgr() {
  this->Destroy();
}

// OFFSET: 0x004238E3
// FUNCTION: fn_01276
void* NNetworkMgr::ScalarDeletingDestructor(unsigned char flags) {
  this->NNetworkMgr::~NNetworkMgr();
  if (flags & 1) {
    ::operator delete(this, sizeof(NNetworkMgr));
  }
  return this;
}

// OFFSET: 0x004239EE
// FUNCTION: fn_01278
bool NNetworkMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) NNetworkMgr();
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x00423AB2
// FUNCTION: fn_01280
void NNetworkMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00423905
// FUNCTION: fn_01277
bool NNetworkMgr::Create() {
  WSADATA wsaData = {0};
  if (WSAStartup(0x202, &wsaData) == SOCKET_ERROR) {
    g_unknown_004B8C44->WriteFmt("f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\nsf(nexus server framework)\\network(iocp)\\nnetworkmgr.cpp", 51, "%s error", "NNetworkMgr::Create");
    return false;
  }

  if (!NStreamObjectMgr::CreateInstance()) {
    return false;
  }

  m_hCompletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
  if (m_hCompletionPort == nullptr) {
    return false;
  }

  for (int i = 1; i <= m_threadCount; ++i) {
    NNetworkWorkThread* thread = new (std::nothrow) NNetworkWorkThread();
    if (thread == nullptr) {
      return false;
    }
    if (!thread->isOK()) {
      delete thread;
      return false;
    }
    m_threads.push_back(thread);
  }
  return true;
}

// OFFSET: 0x00423A58
// FUNCTION: fn_01279
void NNetworkMgr::Destroy() {
  if (m_hCompletionPort != nullptr) {
    CloseHandle(m_hCompletionPort);
    m_hCompletionPort = nullptr;
  }

  for (auto iter = m_threads.begin(); iter != m_threads.end(); ++iter) {
    (*iter)->End();
  }
  for (auto iter = m_threads.begin(); iter != m_threads.end(); ++iter) {
    delete *iter;
  }

  NStreamObjectMgr::DestroyInstance();
  WSACleanup();
}

// OFFSET: 0x00423ACA
// FUNCTION: fn_01281
bool NNetworkMgr::Start() {
  for (auto iter = m_threads.begin(); iter != m_threads.end(); ++iter) {
    if (!(*iter)->Start()) {
      return false;
    }
  }
  return true;
}

// OFFSET: 0x00423AEF
// FUNCTION: fn_01282
void NNetworkMgr::Stop() {
  for (auto iter = m_threads.begin(); iter != m_threads.end(); ++iter) {
    NMessageMgr::m_cpSelf->Post((*iter)->GetMyID(), 0x10000, 0, 0);
  }
  for (auto iter = m_threads.begin(); iter != m_threads.end(); ++iter) {
    PostQueuedCompletionStatus(m_hCompletionPort, 0, 0, nullptr);
  }
}
