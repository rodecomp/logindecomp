#pragma once

class NRecycleObject;

class NRecycleObjectPoolInter {
public:
  virtual NRecycleObject* Get() = 0;
  virtual void Put(NRecycleObject* in_pObject) = 0;
  // INLINED
  virtual ~NRecycleObjectPoolInter() {
  }
};

static_assert(sizeof(NRecycleObjectPoolInter) == 0x4, "");
