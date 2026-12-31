#include "CConnectionIPRestriction.h"

#include <algorithm>
#include <new>

// GLOBAL: gl_00049
CConnectionIPRestriction* CConnectionIPRestriction::m_cpSelf = nullptr;

typedef std::_Tree_node<std::pair<const std::string, std::vector<NIPAddr>>, void*> TreeNode;

struct IPRestrictionTreeBase {
  /* 0000 */ TreeNode* head;
  /* 0004 */ unsigned int size;

  ~IPRestrictionTreeBase();
};

struct IPRestrictionTree : IPRestrictionTreeBase {
  ~IPRestrictionTree();
};

struct IPRestrictionMap : IPRestrictionTree {
  ~IPRestrictionMap();
};

struct IPRestrictionMapValue {
  /* 0000 */ std::string first;
  /* 0018 */ std::vector<NIPAddr> second;

  ~IPRestrictionMapValue();
};

struct IPRestrictionVectorLayout {
  /* 0000 */ NIPAddr* first;
  /* 0004 */ NIPAddr* last;
  /* 0008 */ NIPAddr* end;

  ~IPRestrictionVectorLayout();
};

struct DeletingDestructorHelper {
  void* ScalarDeletingDestructor(unsigned char flags);
};

// OFFSET: 0x00407F71
// FUNCTION: fn_00276
CConnectionIPRestriction::CConnectionIPRestriction() {
  m_bOK = true;
}

// OFFSET: 0x00407FA4
// FUNCTION: fn_00277
IPRestrictionTree::~IPRestrictionTree() {
  std::map<std::string, std::vector<NIPAddr>>* container = reinterpret_cast<std::map<std::string, std::vector<NIPAddr>>*>(this);
  container->erase(container->begin(), container->end());
}

// OFFSET: 0x00407FFD
// FUNCTION: fn_00278
inline IPRestrictionTreeBase::~IPRestrictionTreeBase() {
  std::allocator<TreeNode> alloc;
  alloc.deallocate(head, 1);
}

// OFFSET: 0x00408037
// FUNCTION: fn_00279
IPRestrictionMap::~IPRestrictionMap() {
}

// OFFSET: 0x00408073
// FUNCTION: fn_00280
IPRestrictionMapValue::~IPRestrictionMapValue() {
}

// OFFSET: 0x004080C1
// FUNCTION: fn_00281
IPRestrictionVectorLayout::~IPRestrictionVectorLayout() {
  typedef std::vector<NIPAddr> NIPAddrVector;
  reinterpret_cast<NIPAddrVector*>(this)->~NIPAddrVector();
}

// OFFSET: 0x004080F5
// FUNCTION: fn_00282
CConnectionIPRestriction::~CConnectionIPRestriction() {
}

// OFFSET: 0x00408141
// FUNCTION: fn_00283
void* DeletingDestructorHelper::ScalarDeletingDestructor(unsigned char flags) {
  CConnectionIPRestriction* obj = reinterpret_cast<CConnectionIPRestriction*>(this);
  obj->CConnectionIPRestriction::~CConnectionIPRestriction();
  if (flags & 1) {
    ::operator delete(obj, sizeof(CConnectionIPRestriction));
  }
  return obj;
}

// OFFSET: 0x00408163
// FUNCTION: fn_00284
bool CConnectionIPRestriction::Insert(const std::string in_ID, const NIPAddr in_IP) {
  std::map<std::string, std::vector<NIPAddr>>::iterator iter = m_Container.find(in_ID);
  if (iter != m_Container.end()) {
    std::vector<NIPAddr>& list = iter->second;
    if (std::find(list.begin(), list.end(), in_IP) == list.end()) {
      list.push_back(in_IP);
    }
    return true;
  }

  std::pair<std::map<std::string, std::vector<NIPAddr>>::iterator, bool> ret =
      m_Container.insert(std::make_pair(in_ID, std::vector<NIPAddr>(1, in_IP)));
  return ret.second;
}

// OFFSET: 0x0040822D
// FUNCTION: fn_00285
bool CConnectionIPRestriction::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CConnectionIPRestriction();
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

// OFFSET: 0x00408297
// FUNCTION: fn_00286
void CConnectionIPRestriction::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040859B
// FUNCTION: fn_00300
bool CConnectionIPRestriction::IsPermitted(const std::string in_ID, const NIPAddr in_IP) {
  std::map<std::string, std::vector<NIPAddr>>::iterator iter = m_Container.find(in_ID);
  if (iter != m_Container.end()) {
    std::vector<NIPAddr>& list = iter->second;
    return std::find(list.begin(), list.end(), in_IP) != list.end();
  }

  return true;
}

struct IPRestrictionNode {
  /* 0000 */ IPRestrictionNode* left;
  /* 0004 */ IPRestrictionNode* parent;
  /* 0008 */ IPRestrictionNode* right;
  /* 000C */ unsigned char color;
  /* 000D */ unsigned char isnil;
  /* 000E */ unsigned short padding;
  /* 0010 */ IPRestrictionMapValue value;
};

struct IPRestrictionIterator {
  IPRestrictionNode* ptr;
  IPRestrictionIterator& fn_00238();
};

struct IPRestrictionVectorOps {
  /* 0000 */ NIPAddr* first;
  /* 0004 */ NIPAddr* last;
  /* 0008 */ NIPAddr* end;

  IPRestrictionVectorOps(IPRestrictionVectorOps&& right);
  bool Buy(unsigned int count);
  void Tidy();
  static NIPAddr* __stdcall fn_00210(unsigned int count);
  __declspec(noreturn) static void fn_00071();
};

typedef std::map<std::string, std::vector<NIPAddr>> IPRestrictionContainer;

struct IPRestrictionTreeOps {
  /* 0000 */ IPRestrictionNode* head;
  /* 0004 */ unsigned int size;

  void EraseSubtree(IPRestrictionNode* rootnode);
  void EraseRange(IPRestrictionIterator* out, IPRestrictionIterator first, IPRestrictionIterator last);
  IPRestrictionContainer::iterator EraseNode(IPRestrictionContainer::const_iterator where);
  void Find(IPRestrictionIterator* out, const std::string& key);
  void FreeNode(IPRestrictionNode* node);
  void Deallocate(IPRestrictionNode* node);
  void Deallocate(IPRestrictionNode* node, unsigned int count);
  void fn_00294();
  IPRestrictionNode* fn_00252(IPRestrictionIterator where);
  IPRestrictionNode* fn_00267(const std::string& key);
};

// OFFSET: 0x00407EE3
// FUNCTION: fn_00274
IPRestrictionVectorOps::IPRestrictionVectorOps(IPRestrictionVectorOps&& right) {
  first = nullptr;
  last = nullptr;
  end = nullptr;
  first = right.first;
  last = right.last;
  end = right.end;
  right.first = nullptr;
  right.last = nullptr;
  right.end = nullptr;
}

// OFFSET: 0x004082AF
// FUNCTION: fn_00287
bool IPRestrictionVectorOps::Buy(unsigned int count) {
  first = nullptr;
  last = nullptr;
  end = nullptr;
  if (count == 0) {
    return false;
  }
  if (count > 0x1fffffff) {
    fn_00071();
  }
  first = fn_00210(count);
  last = first;
  end = first + count;
  return true;
}

// OFFSET: 0x00408392
// FUNCTION: fn_00290
void IPRestrictionTreeOps::FreeNode(IPRestrictionNode* node) {
  node->value.~IPRestrictionMapValue();
  std::allocator<IPRestrictionNode> alloc;
  alloc.deallocate(node, 1);
}

// OFFSET: 0x004083B0
// FUNCTION: fn_00291
void IPRestrictionTreeOps::EraseSubtree(IPRestrictionNode* rootnode) {
  for (IPRestrictionNode* pnode = rootnode; !pnode->isnil; rootnode = pnode) {
    EraseSubtree(pnode->right);
    pnode = pnode->left;
    rootnode->value.~IPRestrictionMapValue();
    std::allocator<IPRestrictionNode> alloc;
    alloc.deallocate(rootnode, 1);
  }
}

// OFFSET: 0x004083F0
// FUNCTION: fn_00292
void IPRestrictionTreeOps::Deallocate(IPRestrictionNode* node) {
  std::allocator<IPRestrictionNode> alloc;
  alloc.deallocate(node, 1);
}

// OFFSET: 0x00408403
// FUNCTION: fn_00293
void IPRestrictionVectorOps::Tidy() {
  if (first != nullptr) {
    std::_Destroy_range(first, last, std::allocator<NIPAddr>());
    std::_Deallocate<8>(first, (reinterpret_cast<char*>(end) - reinterpret_cast<char*>(first)) & ~7u);
    first = nullptr;
    last = nullptr;
    end = nullptr;
  }
}

// OFFSET: 0x004084C6
// FUNCTION: fn_00296
void IPRestrictionTreeOps::Deallocate(IPRestrictionNode* node, unsigned int count) {
  std::_Deallocate<8>(node, count * 0x34);
}

// OFFSET: 0x004084DC
// FUNCTION: fn_00297
void IPRestrictionTreeOps::EraseRange(IPRestrictionIterator* out, IPRestrictionIterator first, IPRestrictionIterator last) {
  if (first.ptr == head->left && last.ptr == head) {
    fn_00294();
    *out = IPRestrictionIterator{head->left};
  } else {
    while (first.ptr != last.ptr) {
      IPRestrictionIterator old = first;
      first.fn_00238();
      EraseNode(IPRestrictionContainer::const_iterator(reinterpret_cast<TreeNode*>(old.ptr), nullptr));
    }
    *out = first;
  }
}

// OFFSET: 0x00408529
// FUNCTION: fn_00298
IPRestrictionContainer::iterator IPRestrictionTreeOps::EraseNode(IPRestrictionContainer::const_iterator where) {
  IPRestrictionContainer::const_iterator successor = where;
  ++successor;
  IPRestrictionNode* erased = fn_00252(IPRestrictionIterator{reinterpret_cast<IPRestrictionNode*>(where._Ptr)});
  erased->value.~IPRestrictionMapValue();
  std::allocator<IPRestrictionNode> alloc;
  alloc.deallocate(erased, 1);
  return IPRestrictionContainer::iterator(successor._Ptr, nullptr);
}

// OFFSET: 0x00408569
// FUNCTION: fn_00299
void IPRestrictionTreeOps::Find(IPRestrictionIterator* out, const std::string& key) {
  IPRestrictionNode* node = fn_00267(key);
  IPRestrictionNode* end = head;
  if (node == end || key.compare(node->value.first) < 0) {
    node = end;
  }
  *out = IPRestrictionIterator{node};
}
