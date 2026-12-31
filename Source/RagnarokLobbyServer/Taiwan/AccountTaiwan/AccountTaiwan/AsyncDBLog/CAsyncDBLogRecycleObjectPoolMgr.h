#pragma once

#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolMgr.h"

class CAsyncDBLogRecycleObjectPoolMgr : public NRecycleObjectPoolMgr {
public:
  /* 002C */ bool m_bOK;

  CAsyncDBLogRecycleObjectPoolMgr();
  virtual ~CAsyncDBLogRecycleObjectPoolMgr();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  bool Create();
};

static_assert(sizeof(CAsyncDBLogRecycleObjectPoolMgr) == 0x30, "");
