#include "CAdminServerAcceptThread.h"
#include "CAdminServer.h"
#include "CAdminServerConfig.h"
#include "CAdminServerFileLog.h"
#include "RagnarokLobbyServer/common/NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NMessageMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NRecycleObjectPoolInter.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NPacketHandler.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObject.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamObjectMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/Network_IOCP/NStreamOperationPacketLength.h"

#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

namespace {

class CAdminServerStreamOperationPacketLength : public NStreamOperationPacketLength {
public:
  // OFFSET: 0x00410DAF
  // FUNCTION: fn_00599
  virtual int GetPacketLength(const char* in_pBuf, const unsigned int in_Bytes) {
    if (in_Bytes < 8) {
      return 0;
    }

    char Header[5] = {};
    memcpy_s(Header, sizeof(Header), in_pBuf, 4);
    char Length[5] = {};
    memcpy_s(Length, sizeof(Length), in_pBuf + 4, 4);

    atol(Header);
    unsigned int nLength = atol(Length);
    if (nLength < 8 || nLength > 256) {
      return -1;
    }

    return (nLength <= in_Bytes) ? nLength : 0;
  }

  // INLINED
  virtual ~CAdminServerStreamOperationPacketLength() {
  }
};

// GLOBAL: gl_00114
CAdminServerStreamOperationPacketLength g_AdminServerStreamOperationPacketLength;

}

class CAdminSessionObjectPacketHandler : public NPacketHandler {
public:
  /* 0008 */ CAdminSessionObject* m_cpSession;
  /* 000C */ DWORD m_LastPacketTime;

  unsigned int GetObjectID() override;
  int Process() override;
};

class CAdminSessionObject : public NInter, public NRecycleObject, public NObject {
public:
  /* 0028 */ char unknown_0028[0xC];
  /* 0034 */ CAdminSessionObjectPacketHandler m_PacketHandler;
  /* 0044 */ NStreamObject* m_cpStreamObject;
  /* 0048 */ char unknown_0048[0x44];
  /* 008C */ NIPAddr m_IPAddr;
  /* 0094 */ char unknown_0094[0x8];
  /* 009C */ unsigned int m_IdentityKey;
  /* 00A0 */ unsigned long m_LastSendTime;

  // FOLDED: fn_00621
  NIPAddr GetIPAddr() {
    return m_IPAddr;
  }
  void fn_00685(NStreamObject* in_cpStreamObject, unsigned long in_IP);
  bool fn_00690();
  void OnUserKick(const unsigned int in_AID);
};

static_assert(sizeof(CAdminSessionObject) == 0xA4, "");

class CAdminSessionObjectMgr : public NRecycleObjectPoolInter {
public:
  /* 0004 */ char unknown_0004[0x3C];
  /* 0040 */ bool m_bOK;

  CAdminSessionObjectMgr(const int in_MaxObjCnt);
  virtual NRecycleObject* Get();
  virtual void Put(NRecycleObject* in_pObject);
  virtual ~CAdminSessionObjectMgr();
  virtual CAdminSessionObject* GetSession();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
};

static_assert(sizeof(CAdminSessionObjectMgr) == 0x44, "");

struct AdminServerStreamOperationPacketLengthDeleter : CAdminServerStreamOperationPacketLength {
  CAdminServerStreamOperationPacketLength* Delete(unsigned char in_Flags) noexcept;
};

struct StreamOperationPacketLengthDeleter : NStreamOperationPacketLength {
  NStreamOperationPacketLength* Delete(unsigned char in_Flags);
};

struct AdminServerNObjectDeleter : NObject {
  void* Delete(unsigned char in_Flags) noexcept;
};

struct SessionKeyLess {
  bool operator()(const __int64& in_Left, const __int64& in_Right) const;
};

typedef std::pair<const __int64, CAdminSessionObject*> SessionValue;
typedef std::_Tree_node<SessionValue, void*> SessionTreeNode;
typedef std::_Tmap_traits<__int64, CAdminSessionObject*, SessionKeyLess, std::allocator<SessionValue>, false> SessionMapTraits;

struct SessionTreeBase {
  /* 0000 */ SessionTreeNode* head;
  /* 0004 */ unsigned int size;
  ~SessionTreeBase();
};

struct SessionTree : SessionTreeBase {
  ~SessionTree();
};

struct SessionMap : SessionTree {
  ~SessionMap();
};

struct SessionVectorLayout {
  /* 0000 */ CAdminSessionObject** first;
  /* 0004 */ CAdminSessionObject** last;
  /* 0008 */ CAdminSessionObject** end;
  ~SessionVectorLayout();
};

struct SessionMapCtor : std::_Tree<SessionMapTraits> {
  SessionMapCtor();
};

struct SessionTreeOps : std::_Tree<SessionMapTraits> {
  using _Mybase = std::_Tree<SessionMapTraits>;
  using _Nodeptr = SessionTreeNode*;
  using _Alnode = typename _Mybase::_Alnode;
  using _Alnode_traits = typename _Mybase::_Alnode_traits;
  using _Pairib = typename _Mybase::_Pairib;
  using iterator = typename _Mybase::iterator;

  SessionTreeNode* _Buynode(const SessionValue& in_Val);
  iterator _Insert_at(bool _Addleft, _Nodeptr _Wherenode, SessionValue&& _Val, std::_Not_a_node_tag _Node);
  _Pairib _Insert_nohint(bool _Leftish, SessionValue&& _Val, std::_Not_a_node_tag _Newnode);
  _Nodeptr _Lbound(const __int64& in_Keyval) const;
};

// GLOBAL: gl_00113
CAdminServer* CAdminServer::m_cpSelf = nullptr;

// OFFSET: 0x0041124F
// FUNCTION: fn_00610
CAdminServer::CAdminServer(const std::string in_Name, const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt)
  : CServer(in_Name), m_cpAcceptThread(nullptr), m_cpSessionPool(nullptr), m_SessionCount(0) {
  m_bOK = false;
  NMessageMgr::m_cpSelf->Insert(GetMyID(), this);
  if (Create(in_IPAddr, in_Port, in_MaxSessionCnt)) {
    m_bOK = true;
  }
}

// OFFSET: 0x0041142A
// FUNCTION: fn_00615
CAdminServer::~CAdminServer() {
  Destroy();
  NMessageMgr::m_cpSelf->Remove(GetMyID(), this);
}

// OFFSET: 0x00411508
// FUNCTION: fn_00618
bool CAdminServer::Create(const NIPAddr in_IPAddr, const int in_Port, const int in_MaxSessionCnt) {
  if (!CAdminServerFileLog::CreateInstance()) {
    return false;
  }

  m_cpSessionPool = new (std::nothrow) CAdminSessionObjectMgr(in_MaxSessionCnt);
  if (m_cpSessionPool == nullptr) {
    return false;
  }
  if (!m_cpSessionPool->isOK()) {
    delete m_cpSessionPool;
    m_cpSessionPool = nullptr;
    return false;
  }

  m_cpAcceptThread = new (std::nothrow) CAdminServerAcceptThread(GetMyID(), in_IPAddr, in_Port);
  if (m_cpAcceptThread == nullptr) {
    return false;
  }
  if (!m_cpAcceptThread->isOK()) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x004115EB
// FUNCTION: fn_00619
bool CAdminServer::CreateInstance() {
  NIPAddr ip = CAdminServerConfig::m_cpSelf->GetIPAddr();
  const int port = CAdminServerConfig::m_cpSelf->m_port;
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAdminServer(std::string("AdminServer", 11), ip, port, 2);
  if (m_cpSelf == nullptr) {
    return false;
  }

  if (!m_cpSelf->isOK()) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
    return false;
  }

  return true;
}

// OFFSET: 0x004116C3
// FUNCTION: fn_00620
void CAdminServer::Destroy() {
  if (m_cpAcceptThread != nullptr) {
    delete m_cpAcceptThread;
    m_cpAcceptThread = nullptr;
  }

  if (m_cpSessionPool != nullptr) {
    delete m_cpSessionPool;
    m_cpSessionPool = nullptr;
  }

  CAdminServerFileLog::DestroyInstance();
}

// OFFSET: 0x0041178F
// FUNCTION: fn_00624
CAdminSessionObject* CAdminServer::GetSessionObject(const unsigned int in_IdentityKey) {
  auto iter = m_SessionContainer.find(in_IdentityKey);
  if (iter == m_SessionContainer.end()) {
    return nullptr;
  }

  return iter->second;
}

// OFFSET: 0x004117C4
// FUNCTION: fn_00625
void CAdminServer::ProcessMessage() {
  if (WaitForSingleObject(m_MessageQueue.GetSemaphoreHandle(), 0) == WAIT_OBJECT_0) {
    auto ret = m_MessageQueue.Get();
    if (std::get<0>(ret) == true && std::get<1>(ret) == CAdminServerAcceptThread::MSG_ACCEPT) {
      OnAccept(static_cast<SOCKET>(std::get<2>(ret)), std::get<3>(ret));
    }
  }
}

// OFFSET: 0x00411807
// FUNCTION: fn_00626
void CAdminServer::OnAccept(const SOCKET in_Socket, const unsigned long in_IP) {
  NStreamObject* stream = NStreamObjectMgr::m_cpSelf->Alloc(0x5000, 0x19000);
  if (stream == nullptr) {
    closesocket(in_Socket);
    return;
  }

  CAdminSessionObject* session = m_cpSessionPool->GetSession();
  if (session == nullptr) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(stream);
    return;
  }

  stream->Init(&session->m_PacketHandler, &g_AdminServerStreamOperationPacketLength);
  session->fn_00685(stream, in_IP);
  auto result = m_SessionContainer.insert(decltype(m_SessionContainer)::value_type(session->m_IdentityKey, session));
  if (!result.second) {
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(stream);
    m_cpSessionPool->Put(session);
    return;
  }

  if (!stream->fn_01338(in_Socket)) {
    m_SessionContainer.erase(result.first);
    closesocket(in_Socket);
    NStreamObjectMgr::m_cpSelf->Free(stream);
    m_cpSessionPool->Put(session);
    return;
  }

  NOutputTextMgr::InsertFmt(NOutputTextMgr::m_cpSelf, "[%s] accept session object( %s )", session->GetName().c_str(), NIPAddrcnv(session->GetIPAddr()));
}

// OFFSET: 0x00411952
// FUNCTION: fn_00627
void CAdminServer::Process() {
  ProcessMessage();

  m_SessionCount = m_SessionContainer.size();
  std::vector<CAdminSessionObject*> deleteList;
  for (auto iter = m_SessionContainer.begin(); iter != m_SessionContainer.end(); ++iter) {
    CAdminSessionObject* session = iter->second;
    if (!session->fn_00690()) {
      deleteList.push_back(session);
    }
  }

  for (auto entry = deleteList.begin(); entry != deleteList.end(); ++entry) {
    CAdminSessionObject* session = *entry;
    std::map<__int64, CAdminSessionObject*>::const_iterator iter = m_SessionContainer.find(session->m_IdentityKey);
    if (iter != m_SessionContainer.end()) {
      NOutputTextMgr::InsertFmt(NOutputTextMgr::m_cpSelf, "[%s] disconnect session object( %s )", session->GetName().c_str(), NIPAddrcnv(session->GetIPAddr()));
      m_SessionContainer.erase(iter);
      NStreamObjectMgr::m_cpSelf->Free(session->m_cpStreamObject);
      m_cpSessionPool->Put(session);
    }
  }
}

// OFFSET: 0x00411AAC
// FUNCTION: fn_00628
void CAdminServer::Receive(const unsigned int in_Msg, const unsigned int in_wParam, const unsigned int in_lParam) {
  m_MessageQueue.Put(in_Msg, in_wParam, in_lParam);
}

// OFFSET: 0x00411AB8
// FUNCTION: fn_00629
bool CAdminServer::Start() {
  if (!m_cpAcceptThread->Start()) {
    return false;
  }
  return true;
}

// OFFSET: 0x00411AC6
// FUNCTION: fn_00630
void CAdminServer::Stop() {
  m_cpAcceptThread->End();
}

// OFFSET: 0x00411ACE
// FUNCTION: fn_00631
void CAdminServer::OnUserKick(const unsigned int in_IdentityKey, const unsigned int in_AID) {
  CAdminSessionObject* session = GetSessionObject(in_IdentityKey);
  if (session != nullptr) {
    session->OnUserKick(in_AID);
  }
}

// OFFSET: 0x00410E3A
// FUNCTION: fn_00600
CAdminServerStreamOperationPacketLength* AdminServerStreamOperationPacketLengthDeleter::Delete(unsigned char in_Flags) noexcept {
  this->CAdminServerStreamOperationPacketLength::~CAdminServerStreamOperationPacketLength();
  if (in_Flags & 1) {
    ::operator delete(this, sizeof(CAdminServerStreamOperationPacketLength));
  }
  return this;
}

// OFFSET: 0x00410E98
// FUNCTION: fn_00602
NStreamOperationPacketLength* StreamOperationPacketLengthDeleter::Delete(unsigned char in_Flags) {
  this->NStreamOperationPacketLength::~NStreamOperationPacketLength();
  if (in_Flags & 1) {
    ::operator delete(this, sizeof(NStreamOperationPacketLength));
  }
  return this;
}

// OFFSET: 0x004114BB
// FUNCTION: fn_00616
bool SessionKeyLess::operator()(const __int64& in_Left, const __int64& in_Right) const {
  return in_Left < in_Right;
}

// OFFSET: 0x004111C6
// FUNCTION: fn_00607
SessionTreeNode* SessionTreeOps::_Lbound(const __int64& in_Keyval) const {
  SessionTreeNode* where = this->_Get_data()._Myhead;
  SessionTreeNode* node = where->_Parent;
  while (!node->_Isnil) {
    if (this->_Compare(this->_Key(node), in_Keyval)) {
      node = node->_Right;
    } else {
      where = node;
      node = node->_Left;
    }
  }
  return where;
}

// OFFSET: 0x00410EBB
// FUNCTION: fn_00603
SessionTreeNode* SessionTreeOps::_Buynode(const SessionValue& in_Val) {
  SessionTreeNode* node = this->_Buynode0();
  node->_Color = _Red;
  node->_Isnil = false;
  try {
    _Alnode_traits::construct(this->_Getal(), &node->_Myval, in_Val);
  } catch (...) {
    this->_Freenode0(node);
    throw;
  }
  return node;
}

// OFFSET: 0x00410FDB
// FUNCTION: fn_00605
SessionTreeOps::iterator SessionTreeOps::_Insert_at(bool _Addleft, _Nodeptr _Wherenode, SessionValue&& _Val, std::_Not_a_node_tag _Node) {
  auto& data = this->_Get_data();
  if (this->max_size() - 1 <= data._Mysize) {
    this->_Destroy_if_node(_Node);
    std::_Xlength_error("map/set<T> too long");
  }
  SessionTreeNode* newnode = this->_Buy_if_not_node(_Node, std::forward<SessionValue>(_Val));
  ++data._Mysize;
  newnode->_Parent = _Wherenode;
  if (_Wherenode == data._Myhead) {
    data._Root() = newnode;
    data._Lmost() = newnode;
    data._Rmost() = newnode;
  } else if (_Addleft) {
    _Wherenode->_Left = newnode;
    if (_Wherenode == data._Lmost()) {
      data._Lmost() = newnode;
    }
  } else {
    _Wherenode->_Right = newnode;
    if (_Wherenode == data._Rmost()) {
      data._Rmost() = newnode;
    }
  }
  for (SessionTreeNode* pnode = newnode; pnode->_Parent->_Color == _Red;) {
    if (pnode->_Parent == pnode->_Parent->_Parent->_Left) {
      _Wherenode = pnode->_Parent->_Parent->_Right;
      if (_Wherenode->_Color == _Red) {
        pnode->_Parent->_Color = _Black;
        _Wherenode->_Color = _Black;
        pnode->_Parent->_Parent->_Color = _Red;
        pnode = pnode->_Parent->_Parent;
      } else {
        if (pnode == pnode->_Parent->_Right) {
          pnode = pnode->_Parent;
          data._Lrotate(pnode);
        }
        pnode->_Parent->_Color = _Black;
        pnode->_Parent->_Parent->_Color = _Red;
        data._Rrotate(pnode->_Parent->_Parent);
      }
    } else {
      _Wherenode = pnode->_Parent->_Parent->_Left;
      if (_Wherenode->_Color == _Red) {
        pnode->_Parent->_Color = _Black;
        _Wherenode->_Color = _Black;
        pnode->_Parent->_Parent->_Color = _Red;
        pnode = pnode->_Parent->_Parent;
      } else {
        if (pnode == pnode->_Parent->_Left) {
          pnode = pnode->_Parent;
          data._Rrotate(pnode);
        }
        pnode->_Parent->_Color = _Black;
        pnode->_Parent->_Parent->_Color = _Red;
        data._Lrotate(pnode->_Parent->_Parent);
      }
    }
  }
  data._Root()->_Color = _Black;
  return iterator(newnode, &data);
}

// OFFSET: 0x004110FD
// FUNCTION: fn_00606
SessionTreeOps::_Pairib SessionTreeOps::_Insert_nohint(bool _Leftish, SessionValue&& _Val, std::_Not_a_node_tag _Newnode) {
  auto& data = this->_Get_data();
  try {
    SessionTreeNode* wherenode = data._Myhead;
    SessionTreeNode* trynode = wherenode->_Parent;
    bool addleft = true;
    while (!trynode->_Isnil) {
      wherenode = trynode;
      if (_Leftish) {
        addleft = !this->_Getcomp()(this->_Key(trynode), this->_Kfn(_Val));
      } else {
        addleft = this->_Getcomp()(this->_Kfn(_Val), this->_Key(trynode));
      }
      trynode = addleft ? trynode->_Left : trynode->_Right;
    }
    if (this->_Multi) {
      return _Pairib(_Insert_at(addleft, wherenode, std::forward<SessionValue>(_Val), _Newnode), true);
    }
    iterator where(wherenode, &data);
    if (!addleft) {
    } else if (where == begin()) {
      return _Pairib(_Insert_at(true, wherenode, std::forward<SessionValue>(_Val), _Newnode), true);
    } else {
      --where;
    }
    if (this->_Getcomp()(this->_Kfn(*where), this->_Kfn(_Val))) {
      return _Pairib(_Insert_at(addleft, wherenode, std::forward<SessionValue>(_Val), _Newnode), true);
    }
    this->_Destroy_if_node(_Newnode);
    return _Pairib(where, false);
  } catch (...) {
    this->_Destroy_if_node(_Newnode);
    throw;
  }
}

// OFFSET: 0x00411224
// FUNCTION: fn_00609
SessionMapCtor::SessionMapCtor() : std::_Tree<SessionMapTraits>(SessionKeyLess()) {
}

// OFFSET: 0x00411380
// FUNCTION: fn_00612
inline SessionTreeBase::~SessionTreeBase() {
  std::allocator<SessionTreeNode> alloc;
  alloc.deallocate(head, 1);
}

// OFFSET: 0x00411327
// FUNCTION: fn_00611
SessionTree::~SessionTree() {
  std::map<__int64, CAdminSessionObject*>* container = reinterpret_cast<std::map<__int64, CAdminSessionObject*>*>(this);
  container->erase(container->begin(), container->end());
}

// OFFSET: 0x004113BA
// FUNCTION: fn_00613
SessionMap::~SessionMap() {
}

// OFFSET: 0x004113F6
// FUNCTION: fn_00614
SessionVectorLayout::~SessionVectorLayout() {
  typedef std::vector<CAdminSessionObject*> SessionVector;
  reinterpret_cast<SessionVector*>(this)->~SessionVector();
}

// OFFSET: 0x004114DE
// FUNCTION: fn_00617
void* AdminServerNObjectDeleter::Delete(unsigned char in_Flags) noexcept {
  CAdminServer* session = reinterpret_cast<CAdminServer*>(reinterpret_cast<char*>(this) - 4);
  session->CAdminServer::~CAdminServer();
  if (in_Flags & 1) {
    ::operator delete(session, sizeof(CAdminServer));
  }
  return session;
}
