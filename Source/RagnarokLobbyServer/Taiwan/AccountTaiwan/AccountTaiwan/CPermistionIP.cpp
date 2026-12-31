#include "CPermistionIP.h"

#include <new>

// GLOBAL: gl_00070
CPermistionIP* CPermistionIP::m_cpSelf = nullptr;

typedef std::_Tree_node<NIPAddr, void*> TreeNode;
typedef std::_Tree<std::_Tset_traits<NIPAddr, std::less<NIPAddr>, std::allocator<NIPAddr>, false>> NIPAddrTree;

struct IPSetBase {
  /* 0000 */ TreeNode* head;
  /* 0004 */ unsigned int size;

  // INLINED
  __forceinline IPSetBase() {
    head = nullptr;
    size = 0;
    head = reinterpret_cast<NIPAddrTree*>(this)->_Buyheadnode();
  }

  ~IPSetBase();
};

struct IPSet : IPSetBase {
  // INLINED
  __forceinline IPSet() {
  }

  ~IPSet();

  TreeNode* Lbound(const NIPAddr& key) const;
};

struct IPSetMap : IPSet {
  IPSetMap();
  ~IPSetMap();
};

// OFFSET: 0x00408B58
// FUNCTION: fn_00312
TreeNode* IPSet::Lbound(const NIPAddr& key) const {
  TreeNode* where = head;
  TreeNode* node = where->_Parent;
  while (!node->_Isnil) {
    if (node->_Myval < key) {
      node = node->_Right;
    } else {
      where = node;
      node = node->_Left;
    }
  }
  return where;
}

// OFFSET: 0x00408B86
// FUNCTION: fn_00313
IPSetMap::IPSetMap() {
}

// OFFSET: 0x00408BB1
// FUNCTION: fn_00314
CPermistionIP::CPermistionIP() {
  m_bEnable = false;
  m_bOK = true;
}

// OFFSET: 0x00408BE1
// FUNCTION: fn_00315
IPSet::~IPSet() {
  std::set<NIPAddr>* container = reinterpret_cast<std::set<NIPAddr>*>(this);
  container->erase(container->begin(), container->end());
}

// OFFSET: 0x00408C3A
// FUNCTION: fn_00316
inline IPSetBase::~IPSetBase() {
  std::allocator<TreeNode> alloc;
  alloc.deallocate(head, 1);
}

// OFFSET: 0x00408C74
// FUNCTION: fn_00317
IPSetMap::~IPSetMap() {
}

// OFFSET: 0x00408CB0
// FUNCTION: fn_00318
CPermistionIP::~CPermistionIP() {
}

// OFFSET: 0x00408CF6
// FUNCTION: fn_00319
bool CPermistionIP::Insert(const NIPAddr in_IP) {
  return m_Container.insert(in_IP).second;
}

// OFFSET: 0x00408D32
// FUNCTION: fn_00320
bool CPermistionIP::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CPermistionIP();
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

// OFFSET: 0x00408DA6
// FUNCTION: fn_00321
void CPermistionIP::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x00408DCB
// FUNCTION: fn_00322
bool CPermistionIP::IsPermitted(const NIPAddr in_IP) {
  if (!m_bEnable) {
    return true;
  }

  std::set<NIPAddr>::iterator iter = m_Container.find(in_IP);
  return iter != m_Container.end();
}
