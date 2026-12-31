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

  NRecycleObject* Get(const std::string in_Name);
  void Put(const std::string in_Name, NRecycleObject* in_pObject);
};

static_assert(sizeof(NRecycleObjectPoolMgr) == 0x2C, "");
