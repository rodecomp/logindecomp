#pragma once

#include <string>

class NAsyncWork;
class NRecycleObjectPoolMgr;

class NAsyncWorkPtr {
public:
  /* 0004 */ NRecycleObjectPoolMgr* m_pPoolMgr;
  /* 0008 */ NAsyncWork* m_pAsyncWork;

  NAsyncWorkPtr(const NAsyncWorkPtr& in_rhs);
  NAsyncWorkPtr(NRecycleObjectPoolMgr* in_pPoolMgr, const std::string in_Name);
  virtual ~NAsyncWorkPtr();

  // INLINED
  NAsyncWork* Get() const {
    return m_pAsyncWork;
  }
};

static_assert(sizeof(NAsyncWorkPtr) == 0xC, "");
