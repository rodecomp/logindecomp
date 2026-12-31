#pragma once

#include "NRecycleObject.h"

class NAsyncWork : public NRecycleObject {
public:
  /* 0020 */ unsigned __int64 m_Identity;

  // OFFSET: 0x0040DF12
  // FUNCTION: fn_00506
  NAsyncWork(const std::string in_Name) : NRecycleObject(in_Name), m_Identity(0) {
  }
  // OFFSET: 0x0040E020
  // FUNCTION: fn_00509
  virtual ~NAsyncWork() {
  }
  // OFFSET: 0x0040E396
  // FUNCTION: fn_00517
  virtual bool Execute() {
    return false;
  }
  // INLINED
  virtual void OnResponse() {
  }
};

static_assert(sizeof(NAsyncWork) == 0x28, "");
