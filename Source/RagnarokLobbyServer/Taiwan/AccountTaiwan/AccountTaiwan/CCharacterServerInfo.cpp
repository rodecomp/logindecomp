#include "CCharacterServerInfo.h"

#include <windows.h>
#include <cstdio>
#include <new>

// GLOBAL: gl_00040
CCharacterServerInfo* CCharacterServerInfo::m_cpSelf = nullptr;

typedef std::_Tree_node<std::pair<const int, CCharacterServerInfo::lcData>, void*> TreeNode;
typedef std::_Tree_val<std::_Tree_simple_types<std::pair<const int, CCharacterServerInfo::lcData>>> TreeVal;

struct CharacterTreeBase {
  /* 0000 */ TreeNode* head;
  /* 0004 */ unsigned int size;

  ~CharacterTreeBase();
};

struct Tree : CharacterTreeBase {
  ~Tree();
};

struct Map : Tree {
  ~Map();
};

struct TreeIterator {
  /* 0000 */ TreeNode* ptr;

  TreeIterator& operator++();
  TreeIterator& operator--();
};

struct VectorLayout {
  /* 0000 */ SERVER_ADDR* first;
  /* 0004 */ SERVER_ADDR* last;
  /* 0008 */ SERVER_ADDR* end;

  ~VectorLayout();
};

// OFFSET: 0x00407142
// FUNCTION: fn_00232
CCharacterServerInfo::CCharacterServerInfo() {
  m_bOK = true;
}

// OFFSET: 0x00407278
// FUNCTION: fn_00237
CCharacterServerInfo::~CCharacterServerInfo() {
}

// OFFSET: 0x0040737F
// FUNCTION: fn_00241
void CCharacterServerInfo::Insert(const SSERVERINFO& in_ServerInfo) {
  lcData data;
  data.m_nSID = in_ServerInfo.m_nSID;
  data.m_dwIP = in_ServerInfo.m_dwIP;
  data.m_nPort = static_cast<short>(in_ServerInfo.m_nPort);
  data.m_wState = 0;
  _snprintf_s(data.m_szName, sizeof(data.m_szName), _TRUNCATE, "%s", in_ServerInfo.m_szName);
  data.m_nUserCount = 0;
  m_Container[data.m_nSID] = data;
}

// OFFSET: 0x004073FA
// FUNCTION: fn_00242
bool CCharacterServerInfo::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CCharacterServerInfo();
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

// OFFSET: 0x00407464
// FUNCTION: fn_00243
void CCharacterServerInfo::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040747C
// FUNCTION: fn_00244
std::vector<SERVER_ADDR> CCharacterServerInfo::GetServerList() {
  std::vector<SERVER_ADDR> result;
  for (std::map<int, lcData>::iterator iter = m_Container.begin(); iter != m_Container.end(); ++iter) {
    SERVER_ADDR info;
    SecureZeroMemory(&info, sizeof(info));
    info.ip = iter->second.m_dwIP;
    info.port = iter->second.m_nPort;
    _snprintf_s(reinterpret_cast<char*>(info.name), sizeof(info.name), _TRUNCATE, "%s", iter->second.m_szName);
    info.usercount = static_cast<unsigned short>(iter->second.m_nUserCount);
    info.state = iter->second.m_wState;
    info.property = iter->second.m_wProperty;
    info.unknown = iter->second.m_nSID;
    result.push_back(info);
  }
  return result;
}

// OFFSET: 0x00407531
// FUNCTION: fn_00245
void CCharacterServerInfo::SetUserCount(const int in_nSID, const int in_nUserCount) {
  std::map<int, lcData>::iterator iter = m_Container.find(in_nSID);
  if (iter != m_Container.end()) {
    iter->second.m_nUserCount = in_nUserCount;
  }
}

// OFFSET: 0x004071CE
// FUNCTION: fn_00234
inline CharacterTreeBase::~CharacterTreeBase() {
  std::allocator<TreeNode> alloc;
  alloc.deallocate(head, 1);
}

// OFFSET: 0x00407175
// FUNCTION: fn_00233
Tree::~Tree() {
  std::map<int, CCharacterServerInfo::lcData>* container = reinterpret_cast<std::map<int, CCharacterServerInfo::lcData>*>(this);
  container->erase(container->begin(), container->end());
}

// OFFSET: 0x00407208
// FUNCTION: fn_00235
Map::~Map() {
}

// OFFSET: 0x00407244
// FUNCTION: fn_00236
VectorLayout::~VectorLayout() {
  typedef std::vector<SERVER_ADDR> ServerVector;
  reinterpret_cast<ServerVector*>(this)->~ServerVector();
}

// OFFSET: 0x004072C4
// FUNCTION: fn_00238
TreeIterator& TreeIterator::operator++() {
  if (ptr->_Right->_Isnil) {
    TreeNode* node;
    while (!(node = ptr->_Parent)->_Isnil && ptr == node->_Right) {
      ptr = node;
    }
    ptr = node;
  } else {
    ptr = TreeVal::_Min(ptr->_Right);
  }
  return *this;
}

// OFFSET: 0x004072F8
// FUNCTION: fn_00239
TreeIterator& TreeIterator::operator--() {
  if (ptr->_Isnil) {
    ptr = ptr->_Right;
  } else if (ptr->_Left->_Isnil) {
    TreeNode* node;
    while (!(node = ptr->_Parent)->_Isnil && ptr == node->_Left) {
      ptr = node;
    }
    if (!ptr->_Isnil) {
      ptr = node;
    }
  } else {
    ptr = TreeVal::_Max(ptr->_Left);
  }
  return *this;
}
