#pragma once

#include <windows.h>
#include <memory>
#include <set>

template <typename T>
class NSchedulerTask {
public:
  /* 0004 */ unsigned int m_Identity;
  /* 0008 */ unsigned long m_Time;

  // OFFSET: 0x004149E7
  // FUNCTION: fn_00773
  virtual bool operator()(T* in_cpObject) {
    return true;
  }
  // OFFSET: 0x004148F8
  // FUNCTION: fn_00770
  virtual ~NSchedulerTask() {
  }

  NSchedulerTask(const unsigned int in_Identity, const unsigned long in_Time) : m_Identity(in_Identity), m_Time(in_Time) {
  }

  // INLINED
  unsigned long GetTime() const {
    return m_Time;
  }
};

template <typename T>
class NScheduler {
public:
  struct lcTaskCompare {
    // INLINED
    __forceinline bool operator()(const std::shared_ptr<NSchedulerTask<T>>& in_lhs, const std::shared_ptr<NSchedulerTask<T>>& in_rhs) const {
      return in_lhs->GetTime() < in_rhs->GetTime();
    }
  };

  /* 0004 */ std::multiset<std::shared_ptr<NSchedulerTask<T>>, lcTaskCompare> m_Tasks;

  // OFFSET: 0x00412694
  // FUNCTION: fn_00668
  // OFFSET: 0x00414745
  // FUNCTION: fn_00766
  // OFFSET: 0x00416C16
  // FUNCTION: fn_00872
  NScheduler() {
  }
  // OFFSET: 0x004127EE
  // FUNCTION: fn_00672
  // OFFSET: 0x0041489D
  // FUNCTION: fn_00769
  // OFFSET: 0x00416D84
  // FUNCTION: fn_00875
  virtual ~NScheduler() {
    Clear();
  }

  // OFFSET: 0x00412B25
  // FUNCTION: fn_00687
  void AddTask(const std::shared_ptr<NSchedulerTask<T>>& in_Task) {
    if (in_Task) {
      m_Tasks.insert(in_Task);
    }
  }
  // INLINED
  void Clear() {
    m_Tasks.clear();
  }
  // OFFSET: 0x00412B98
  // FUNCTION: fn_00689
  bool Process(T* in_cpObject) {
    auto iter = m_Tasks.begin();
    if (iter == m_Tasks.end()) {
      return false;
    }

    bool processed = false;
    std::shared_ptr<NSchedulerTask<T>> task = *iter;
    if (task->GetTime() <= timeGetTime()) {
      m_Tasks.erase(iter);
      if (!(*task)(in_cpObject)) {
        AddTask(task);
      }
      processed = true;
    }
    return processed;
  }
};
