#include <winsock2.h>

class NThread {
public:
  /* 0004 */ unsigned int m_ThreadID;
  /* 0008 */ bool m_bOK;
  /* 000C */ int m_State;
  /* 0010 */ HANDLE m_hThread;
  /* 0014 */ char m_Name[0x18];

  virtual ~NThread();
  virtual unsigned int ThreadFunction() = 0;
  virtual void PostThreadQuitMessage() = 0;

  void End();
};

class NInter {
public:
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) = 0;
  virtual ~NInter();
};

class NObject {
public:
  /* 0004 */ unsigned int m_MyID;

  virtual ~NObject();
};

class NMessageQueue {
public:
  /* 0004 */ char unknown_0004[0x2C];
  /* 0030 */ HANDLE m_hSemaphore;
  /* 0034 */ bool m_bOK;

  virtual ~NMessageQueue();

  void Put(const unsigned int in_Message, const unsigned int in_wParam, const unsigned int in_lParam);
};

class NIPAddr {
public:
  /* 0004 */ unsigned long m_IP;

  virtual ~NIPAddr();
};

class CAdminServerAcceptThread : public NThread, public NInter, public NObject {
public:
  enum {
    MSG_THREAD_QUIT = 0xCE0000,
  };

  /* 0038 */ unsigned int m_ParentID;
  /* 003C */ bool m_bOK;
  /* 0040 */ NMessageQueue m_MessageQueue;
  /* 0078 */ NIPAddr m_IPAddr;
  /* 0080 */ int m_Port;
  /* 0084 */ SOCKET m_Socket;

  virtual void PostThreadQuitMessage();
  virtual void Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam);

  void End();
};

// OFFSET: 0x0041205B
// FUNCTION: fn_00649
void CAdminServerAcceptThread::PostThreadQuitMessage() {
  if (this->m_Socket != INVALID_SOCKET) {
    closesocket(this->m_Socket);
    this->m_Socket = INVALID_SOCKET;
  }

  this->m_MessageQueue.Put(MSG_THREAD_QUIT, 0, 0);
}

// OFFSET: 0x0041208A
// FUNCTION: fn_00650
void CAdminServerAcceptThread::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  this->m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00412096
// FUNCTION: fn_00651
void CAdminServerAcceptThread::End() {
  if (this->m_Socket != INVALID_SOCKET) {
    closesocket(this->m_Socket);
    this->m_Socket = INVALID_SOCKET;
  }

  NThread::End();
}
