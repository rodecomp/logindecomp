#include "NODBCSessionMgr.h"
#include "NODBCSessionThread.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include <algorithm>
#include <new>
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

// GLOBAL: gl_00149
NODBCSessionMgr* NODBCSessionMgr::m_cpSelf;

// OFFSET: 0x0041E03F
// FUNCTION: fn_01018
NODBCSessionMgr::NODBCSessionMgr(LogFunction in_Log)
  : m_cpThread(nullptr), m_Log(in_Log) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create(10)) {
    m_bOK = true;
  }
}

// OFFSET: 0x0041E512
// FUNCTION: fn_01032
bool NODBCSessionMgr::Create(unsigned int in_Count) {
  m_cpThread = new (std::nothrow) NODBCSessionThread(m_Log);
  if (!m_cpThread) {
    return false;
  }
  if (!m_cpThread->m_bOK) {
    delete m_cpThread;
    m_cpThread = nullptr;
    return false;
  }
  return true;
}

// OFFSET: 0x0041E57D
// FUNCTION: fn_01033
bool NODBCSessionMgr::CreateInstance(LogFunction in_Log) {
  if (m_cpSelf) {
    return false;
  }
  m_cpSelf = new (std::nothrow) NODBCSessionMgr(in_Log);
  if (!m_cpSelf) {
    return false;
  }
  if (!m_cpSelf->m_bOK) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }
  return true;
}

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

// OFFSET: 0x0041ED0B
// FUNCTION: fn_01041
bool NODBCSessionMgr::Start() {
  NSyncObject sync(m_CS);
  if (!m_cpThread->Start()) {
    return false;
  }
  return true;
}

// OFFSET: 0x0041ED4D
// FUNCTION: fn_01042
void NODBCSessionMgr::Stop() {
  if (this) {
    NSyncObject sync(m_CS);
    m_cpThread->Stop();
  }
}

// OFFSET: 0x0041E15D
// FUNCTION: fn_01020
NODBCSessionMgr::lcSession::lcSession(const std::string in_Name, const std::string in_ConnectionStr, unsigned int in_Count)
  : m_strName(in_Name), m_strConnectionStr(in_ConnectionStr), m_Count(in_Count) {
}

// OFFSET: 0x0041E447
// FUNCTION: fn_01028
NODBCSessionMgr::lcSession::~lcSession() {
}

// OFFSET: 0x0041E3A5
// FUNCTION: fn_01027
NODBCSessionMgr::~NODBCSessionMgr() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0041E5ED
// FUNCTION: fn_01034
void NODBCSessionMgr::Destroy() {
  if (m_cpThread) {
    m_cpThread->Stop();
  }

  for (auto entry = m_SessionMap.begin(); entry != m_SessionMap.end(); ++entry) {
    for (auto object = entry->second.m_Objects.begin(); object != entry->second.m_Objects.end(); ++object) {
      (*object)->Disconnect();
    }
  }

  for (auto entry = m_SessionMap.begin(); entry != m_SessionMap.end(); ++entry) {
    for (auto object = entry->second.m_Objects.begin(); object != entry->second.m_Objects.end(); ++object) {
      delete *object;
    }
  }

  if (m_cpThread) {
    delete m_cpThread;
    m_cpThread = nullptr;
  }
}

// OFFSET: 0x0041E680
// FUNCTION: fn_01036
void NODBCSessionMgr::ProcessMessage() {
  auto message = m_MessageQueue.Get();
  if (std::get<0>(message) != true || std::get<1>(message) != 0x30000) {
    return;
  }

  auto object = reinterpret_cast<NODBCSessionObject*>(std::get<2>(message));
  if (!object) {
    return;
  }
  auto iter = m_SessionMap.find(object->GetName());
  if (iter == m_SessionMap.end()) {
    return;
  }

  auto& session = iter->second;
  auto pending = std::find(session.m_Connecting.begin(), session.m_Connecting.end(), object);
  if (pending != session.m_Connecting.end()) {
    if (object->isConnect()) {
      session.m_Available.push_back(object);
      session.m_Connecting.erase(pending);
    } else {
      NMessageMgr::m_cpSelf->Post(m_cpThread->GetMyID(), 0x40001, reinterpret_cast<unsigned int>(object), 0);
    }
  }
}

// OFFSET: 0x0041E753
// FUNCTION: fn_01037
NODBCSessionObject* NODBCSessionMgr::GetSession(const std::string in_Name) {
  NSyncObject sync(m_CS);
  auto iter = m_SessionMap.find(in_Name);
  if (iter == m_SessionMap.end()) {
    return nullptr;
  }

  auto& session = iter->second;
  if (!session.m_Available.empty()) {
    auto object = session.m_Available.front();
    session.m_Available.pop_front();
    return object;
  }

  ProcessMessage();
  if (session.m_Connecting.empty()) {
    auto object = new (std::nothrow) NODBCSessionObject(session.m_strName, session.m_strConnectionStr);
    if (!object) {
      return nullptr;
    }
    if (!object->isOK()) {
      delete object;
      return nullptr;
    }
    session.m_Objects.push_back(object);
    session.m_Connecting.push_back(object);
    NMessageMgr::m_cpSelf->Post(m_cpThread->GetMyID(), 0x40001, reinterpret_cast<unsigned int>(object), 0);
  }
  return nullptr;
}

// OFFSET: 0x0041E8AF
// FUNCTION: fn_01038
void NODBCSessionMgr::PutSession(NODBCSessionObject* in_Object) {
  NSyncObject sync(m_CS);
  if (!in_Object) {
    return;
  }
  auto iter = m_SessionMap.find(in_Object->GetName());
  if (iter == m_SessionMap.end()) {
    return;
  }

  auto& session = iter->second;
  if (std::find(session.m_Objects.begin(), session.m_Objects.end(), in_Object) == session.m_Objects.end()) {
    return;
  }
  if (in_Object->isConnect()) {
    session.m_Available.push_back(in_Object);
  } else {
    session.m_Connecting.push_back(in_Object);
    NMessageMgr::m_cpSelf->Post(m_cpThread->GetMyID(), 0x40001, reinterpret_cast<unsigned int>(in_Object), 0);
  }
}

// OFFSET: 0x0041E97E
// FUNCTION: fn_01040
std::tuple<bool, std::string, std::string, int> NODBCSessionMgr::AddSession(
    const std::string in_Name, const std::string in_ConnectionStr, unsigned int in_Count) {
  NSyncObject sync(m_CS);
  auto inserted = m_SessionMap.insert(std::make_pair(in_Name, lcSession(in_Name, in_ConnectionStr, in_Count)));
  if (!inserted.second) {
    return std::tuple<bool, std::string, std::string, int>(false, "m_SessionMap.insert()",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionmgr.cpp", 238);
  }

  auto& session = inserted.first->second;
  for (unsigned int i = 1; i <= session.m_Count; ++i) {
    auto object = new (std::nothrow) NODBCSessionObject(session.m_strName, session.m_strConnectionStr);
    if (!object) {
      return std::tuple<bool, std::string, std::string, int>(false, "new( nothrow ) NODBCSessionObject()",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionmgr.cpp", 245);
    }
    if (!object->isOK()) {
      delete object;
      return std::tuple<bool, std::string, std::string, int>(false, "cpSessionObject->isOK()",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionmgr.cpp", 246);
    }
    session.m_Objects.push_back(object);
  }

  for (auto iter = session.m_Objects.begin(); iter != session.m_Objects.end(); ++iter) {
    auto object = *iter;
    auto result = object->Connect();
    if (!std::get<0>(result)) {
      return result;
    }
    session.m_Available.push_back(object);
  }
  return std::tuple<bool, std::string, std::string, int>(true, "good",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionmgr.cpp", 260);
}
