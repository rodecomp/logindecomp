#include "CAdminServerAcceptThread.h"
#include "CAdminServer.h"
#include "CAdminServerFileLog.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamOperationPacketLength.h"

#include <cstdlib>
#include <cstring>

namespace {

class CAdminServerStreamOperationPacketLength : public NStreamOperationPacketLength {
public:
  // OFFSET: 0x00410DAF
  // FUNCTION: fn_00599
  virtual int GetPacketLength(const char* in_pBuf, const unsigned int in_Bytes) {
    if (in_Bytes < 8) {
      return 0;
    }

    char Header[5] = {};
    memcpy_s(Header, sizeof(Header), in_pBuf, 4);
    char Length[5] = {};
    memcpy_s(Length, sizeof(Length), in_pBuf + 4, 4);

    atol(Header);
    unsigned int nLength = atol(Length);
    if (nLength < 8 || nLength > 256) {
      return -1;
    }

    return (nLength <= in_Bytes) ? nLength : 0;
  }

  // INLINED
  virtual ~CAdminServerStreamOperationPacketLength() {
  }
};

// GLOBAL: gl_00114
CAdminServerStreamOperationPacketLength g_AdminServerStreamOperationPacketLength;

}

// GLOBAL: gl_00113
CAdminServer* CAdminServer::m_cpSelf = nullptr;

// OFFSET: 0x0041142A
// FUNCTION: fn_00615
CAdminServer::~CAdminServer() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x004116C3
// FUNCTION: fn_00620
void CAdminServer::Destroy() {
  if (m_cpAcceptThread != nullptr) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
  }

  if (m_cpSessionPool != nullptr) {
    delete m_cpSessionPool;
    m_cpSessionPool = nullptr;
  }

  CAdminServerFileLog::DestroyInstance();
}

// OFFSET: 0x0041178F
// FUNCTION: fn_00624
CAdminSessionObject* CAdminServer::GetSessionObject(const unsigned int in_IdentityKey) {
  auto iter = m_SessionContainer.find(in_IdentityKey);
  if (iter == m_SessionContainer.end()) {
    return nullptr;
  }

  return iter->second;
}

// OFFSET: 0x00411AAC
// FUNCTION: fn_00628
void CAdminServer::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00411AB8
// FUNCTION: fn_00629
bool CAdminServer::Start() {
  if (!m_cpAcceptThread->Start()) {
    return false;
  }
  return true;
}

// OFFSET: 0x00411AC6
// FUNCTION: fn_00630
void CAdminServer::Stop() {
  m_cpAcceptThread->End();
}
