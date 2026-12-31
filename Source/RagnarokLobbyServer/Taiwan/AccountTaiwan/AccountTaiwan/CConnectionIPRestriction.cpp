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
  if (iter == m_Container.end()) {
    return true;
  }

  std::vector<NIPAddr>::iterator begin = iter->second.begin();
  std::vector<NIPAddr>::iterator end = iter->second.end();
  return std::find(begin, end, in_IP) != end;
}
