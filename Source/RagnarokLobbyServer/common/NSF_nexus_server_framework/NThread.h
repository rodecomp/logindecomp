#pragma once

#include <windows.h>
#include <string>

class NThread {
public:
  enum enumState { STATE_NONE = 0, STATE_RUN = 1, STATE_SUSPEND = 2, STATE_END = 3 };

  /* 0004 */ unsigned int m_ThreadID;
  /* 0008 */ bool m_bOK;
  /* 000C */ enumState m_State;
  /* 0010 */ HANDLE m_hThread;
  /* 0014 */ const std::string m_Name;

  static unsigned int __stdcall ThreadFunctionCaller(void* in_pParam);

  NThread(const std::string in_Name);
  virtual ~NThread();
  virtual unsigned int ThreadFunction() = 0;
  virtual void PostThreadQuitMessage() = 0;

  bool Begin();
  void End();
  void Resume();
  bool isRunning();
};

static_assert(sizeof(NThread) == 0x2C, "");
