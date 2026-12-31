#include "NAsyncWorkMgr.h"
#include "NAsyncWork.h"
#include "NAsyncWorkRequestQueue.h"
#include "NAsyncWorkResponseQueue.h"
#include "NAsyncWorkThread.h"

#include <new>

// OFFSET: 0x00423B40
// FUNCTION: fn_01283
NAsyncWorkMgr::NAsyncWorkMgr(const unsigned int in_ThreadNum)
  : m_cpRequestQueue(nullptr), m_cpResponseQueue(nullptr), m_ThreadNum(in_ThreadNum) {
  m_bOK = false;
  if (Create(in_ThreadNum)) {
    m_bOK = true;
  }
}

// OFFSET: 0x00423BD1
// FUNCTION: fn_01285
NAsyncWorkMgr::~NAsyncWorkMgr() {
  Destroy();
}

// OFFSET: 0x00423C45
// FUNCTION: fn_01287
bool NAsyncWorkMgr::Create(const unsigned int in_ThreadNum) {
  m_cpRequestQueue = new (std::nothrow) NAsyncWorkRequestQueue();
  if (m_cpRequestQueue == nullptr) {
    return false;
  }
  if (!m_cpRequestQueue->isOK()) {
    delete m_cpRequestQueue;
    m_cpRequestQueue = nullptr;
    return false;
  }

  m_cpResponseQueue = new (std::nothrow) NAsyncWorkResponseQueue();
  if (m_cpResponseQueue == nullptr) {
    return false;
  }
  if (!m_cpResponseQueue->isOK()) {
    delete m_cpResponseQueue;
    m_cpResponseQueue = nullptr;
    return false;
  }

  for (unsigned int i = 1; i <= in_ThreadNum; ++i) {
    NAsyncWorkThread* cpThread = new (std::nothrow) NAsyncWorkThread(m_cpRequestQueue, m_cpResponseQueue);
    if (cpThread == nullptr) {
      return false;
    }
    if (!cpThread->isOK()) {
      delete cpThread;
      return false;
    }
    m_ThreadContainer.push_back(cpThread);
  }
  return true;
}

// OFFSET: 0x00423D4E
// FUNCTION: fn_01288
void NAsyncWorkMgr::Destroy() {
  for (std::vector<NAsyncWorkThread*>::iterator iter = m_ThreadContainer.begin(); iter != m_ThreadContainer.end(); ++iter) {
    (*iter)->Stop();
  }
  for (std::vector<NAsyncWorkThread*>::iterator iter = m_ThreadContainer.begin(); iter != m_ThreadContainer.end(); ++iter) {
    delete *iter;
  }
  if (m_cpRequestQueue != nullptr) {
    delete m_cpRequestQueue;
    m_cpRequestQueue = nullptr;
  }
  if (m_cpResponseQueue != nullptr) {
    delete m_cpResponseQueue;
    m_cpResponseQueue = nullptr;
  }
}

// OFFSET: 0x00423DAD
// FUNCTION: fn_01289
void NAsyncWorkMgr::Process(const unsigned int in_MaxCnt) {
  for (unsigned int i = 1; i <= in_MaxCnt; ++i) {
    std::pair<bool, NAsyncWorkPtr> ret = m_cpResponseQueue->Get();
    if (!ret.first) {
      return;
    }
    if (ret.second.Get() == nullptr) {
      return;
    }
    ret.second.Get()->OnResponse();
  }
}

// OFFSET: 0x00423E0D
// FUNCTION: fn_01290
void NAsyncWorkMgr::Push(NAsyncWorkPtr& in_WorkPtr) {
  m_cpRequestQueue->Put(in_WorkPtr);
}

// OFFSET: 0x00423E19
// FUNCTION: fn_01291
bool NAsyncWorkMgr::Start() {
  for (std::vector<NAsyncWorkThread*>::iterator iter = m_ThreadContainer.begin(); iter != m_ThreadContainer.end(); ++iter) {
    if (!(*iter)->Start()) {
      return false;
    }
  }
  return true;
}

// OFFSET: 0x00423E3E
// FUNCTION: fn_01292
void NAsyncWorkMgr::Stop() {
  for (std::vector<NAsyncWorkThread*>::iterator iter = m_ThreadContainer.begin(); iter != m_ThreadContainer.end(); ++iter) {
    (*iter)->Stop();
  }
}
