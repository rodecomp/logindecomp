#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolMgr.h"

class CAsyncWorkRecycleObjectPoolMgr : public NRecycleObjectPoolMgr {
public:
  /* 002C */ bool m_bOK;

  CAsyncWorkRecycleObjectPoolMgr();
  virtual ~CAsyncWorkRecycleObjectPoolMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create();
};

static_assert(sizeof(CAsyncWorkRecycleObjectPoolMgr) == 0x30, "");
