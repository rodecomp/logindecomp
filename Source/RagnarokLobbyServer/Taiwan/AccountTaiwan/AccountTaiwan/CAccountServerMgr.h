#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageQueue.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NThread.h"

#include <string>
#include <tuple>
#include <utility>

extern const char* g_LoginDSN;
extern const char* g_UserCountLogDSN;
extern const char* g_ConnectLogDSN;
extern const char* g_GlobalDSN;
extern const char* g_BSSAgencyDSN;


class CAccountServerMgr : public NThread, public NInter, public NObject {
public:
  enum {
    MSG_THREAD_QUIT = 0x60001,
  };

  static CAccountServerMgr* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();
  static std::tuple<bool, std::string, std::string, int> Startup();
  static std::tuple<bool, std::string, std::string, int> Startup1st();
  static std::pair<bool, std::string> Startup2nd();
  static std::pair<bool, std::string> Startup3rd();
  static void CleanupAll();
  static void Cleanup();

  /* 0038 */ NMessageQueue m_MessageQueue;
  /* 0070 */ bool m_bOK;

  CAccountServerMgr();
  virtual ~CAccountServerMgr();
  virtual unsigned int ThreadFunction();
  virtual void PostThreadQuitMessage();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Start();
};

static_assert(sizeof(CAccountServerMgr) == 0x74, "");
