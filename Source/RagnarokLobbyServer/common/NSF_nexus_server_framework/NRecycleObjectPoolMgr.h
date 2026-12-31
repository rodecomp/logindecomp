#pragma once

#include "NRecycleObjectPoolInter.h"

#include <hash_map>
#include <string>

class NRecycleObject;

class NRecycleObjectPoolMgr {
public:
  /* 0004 */ bool m_bOK;
  /* 0008 */ stdext::hash_map<std::string, NRecycleObjectPoolInter*> m_PoolMap;

  NRecycleObjectPoolMgr();
  virtual ~NRecycleObjectPoolMgr();
};

static_assert(sizeof(NRecycleObjectPoolMgr) == 0x2C, "");
