#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NObject.h"

#include <string>

class CServer : public NInter, public NObject {
public:
  /* 000C */ const std::string m_Name;

  CServer(const std::string in_Name);
  virtual ~CServer();
  virtual bool Start() = 0;
  virtual void Stop() = 0;
  virtual void Process() = 0;
  // OFFSET: 0x00415E3A
  // FUNCTION: fn_00837
  std::string GetName() const {
    return m_Name;
  }
};

static_assert(sizeof(CServer) == 0x24, "");
