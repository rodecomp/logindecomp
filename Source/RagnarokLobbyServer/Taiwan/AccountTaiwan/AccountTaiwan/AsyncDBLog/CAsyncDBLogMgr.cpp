#include "CAsyncDBLogMgr.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CConnectDBLogWork.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/AsyncDBLog/work/CPeakConcurrentUserDBLogWork.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NAsyncWorkPtr.h"

#include <cstring>
#include <new>
#include <utility>

// GLOBAL: gl_00105
CAsyncDBLogMgr* CAsyncDBLogMgr::m_cpSelf = nullptr;

// OFFSET: 0x0040CACF
// FUNCTION: fn_00437
CAsyncDBLogMgr::CAsyncDBLogMgr(const unsigned int in_ThreadNum) : NAsyncWorkMgr(in_ThreadNum) {
  m_bOK = true;
}

// OFFSET: 0x0040CB10
// FUNCTION: fn_00438
CAsyncDBLogMgr::~CAsyncDBLogMgr() {
}

// OFFSET: 0x0040CB86
// FUNCTION: fn_00440
bool CAsyncDBLogMgr::CreateInstance(const unsigned int in_ThreadNum) {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CAsyncDBLogMgr(in_ThreadNum);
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

// OFFSET: 0x0040CBF4
// FUNCTION: fn_00441
void CAsyncDBLogMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0040CC0D
// FUNCTION: fn_00442
void CAsyncDBLogMgr::AddConnectDBLog(const unsigned char in_Type, const unsigned int in_AID, const std::string in_ID, const NIPAddr in_IPAddr) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CConnectDBLogWork::m_Name);
  CConnectDBLogWork* pWork = static_cast<CConnectDBLogWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_Type, in_AID, in_ID, in_IPAddr);
    this->Push(work);
  }
}

// OFFSET: 0x0040CCD0
// FUNCTION: fn_00443
void CAsyncDBLogMgr::AddPeakConcurrentUserDBLog(const int in_SID, const std::string in_ServerName, const int in_UserCount) {
  NAsyncWorkPtr work(&m_RecycleObjectPoolMgr, CPeakConcurrentUserDBLogWork::m_Name);
  CPeakConcurrentUserDBLogWork* pWork = static_cast<CPeakConcurrentUserDBLogWork*>(work.Get());
  if (pWork != nullptr) {
    pWork->Set(in_SID, in_ServerName, in_UserCount);
    this->Push(work);
  }
}

struct StringAlloc {
  void* Allocate(unsigned int n);
};

// OFFSET: 0x0040213D
// FUNCTION: fn_00080
void* StringAlloc::Allocate(unsigned int n) {
  unsigned int bytes = (n > 0x0AAAAAAA) ? 0xFFFFFFFFu : n * 0x18;
  return std::_Allocate<8>(bytes);
}

struct MyString : std::string {
  MyString* InitFromPtr(const char* s);
  std::string* AssignCstr(const char* s);
  void Destroy();
  MyString* ReallocateFor(unsigned int new_size, unsigned int fn, const char* ptr);
  MyString* InitFromRange(const char* first, const char* last, const std::allocator<char>& al);
};

// OFFSET: 0x00401FA1
// FUNCTION: fn_00074
std::string* MyString::AssignCstr(const char* s) {
  return &this->assign(s, std::strlen(s));
}

// OFFSET: 0x00401DDD
// FUNCTION: fn_00066
MyString* MyString::InitFromPtr(const char* s) {
  this->_Tidy_init();
  this->AssignCstr(s);
  return this;
}

// FOLDED: fn_03278
void MyString::Destroy() {
  this->_Tidy_deallocate();
}



// OFFSET: 0x00402447
// FUNCTION: fn_00085
MyString* MyString::InitFromRange(const char* first, const char* last, const std::allocator<char>& al) {
  this->_Tidy_init();
  if (first != last) {
    this->assign(first, static_cast<unsigned int>(last - first));
  }
  return this;
}

struct StringVector : StringAlloc {
  std::string* first;
  std::string* last;
  std::string* end_cap;

  __declspec(noreturn) static void fn_00071();
  void Tidy();
  void ChangeArray(std::string* newvec, unsigned int newsize, unsigned int newcapacity);
  unsigned int CalculateGrowth(unsigned int newsize) const;
  static std::string* MoveStrings(std::string* first, std::string* last, std::string* dest, const StringAlloc& alloc);
  std::string* EmplaceReallocate(std::string* where, std::string* value);
};

// OFFSET: 0x00401F27
// FUNCTION: fn_00072
void StringVector::Tidy() {
  auto& firstPtr = this->first;
  auto& lastPtr = this->last;
  auto& endCapPtr = this->end_cap;
  if (firstPtr != nullptr) {
    std::allocator<std::string> al;
    std::_Destroy_range(firstPtr, lastPtr, al);
    al.deallocate(firstPtr, static_cast<unsigned int>(endCapPtr - firstPtr));
    firstPtr = nullptr;
    lastPtr = nullptr;
    endCapPtr = nullptr;
  }
}

// OFFSET: 0x004020DA
// FUNCTION: fn_00079
void StringVector::ChangeArray(std::string* newvec, unsigned int newsize, unsigned int newcapacity) {
  if (this->first != nullptr) {
    std::allocator<std::string> al;
    std::_Destroy_range(this->first, this->last, al);
    al.deallocate(this->first, static_cast<unsigned int>(this->end_cap - this->first));
  }
  this->first = newvec;
  this->last = newvec + newsize;
  this->end_cap = newvec + newcapacity;
}

// INLINED
unsigned int StringVector::CalculateGrowth(unsigned int newsize) const {
  const unsigned int oldcap = static_cast<unsigned int>(this->end_cap - this->first);
  if (oldcap > 0x0AAAAAAA - oldcap / 2) {
    return newsize;
  }
  const unsigned int geometric = oldcap + oldcap / 2;
  if (geometric < newsize) {
    return newsize;
  }
  return geometric;
}

// INLINED
std::string* StringVector::MoveStrings(std::string* first, std::string* last, std::string* dest, const StringAlloc& alloc) {
  std::string* out = dest;
  for (; first != last; ++first) {
    new (out) std::string(std::move(*first));
    ++out;
  }
  return out;
}


// OFFSET: 0x00402515
// FUNCTION: fn_00087
std::string* StringVector::EmplaceReallocate(std::string* where, std::string* value) {
  std::string* first = this->first;
  const unsigned int old_size = static_cast<unsigned int>(this->last - first);
  if (old_size == 0x0AAAAAAA) {
    fn_00071();
  }
  const unsigned int new_size = old_size + 1;
  const unsigned int new_capacity = this->CalculateGrowth(new_size);
  std::string* new_ptr = static_cast<std::string*>(this->Allocate(new_capacity));
  const unsigned int offset = static_cast<unsigned int>(where - first);
  new (new_ptr + offset) std::string(std::move(*value));
  if (where == this->last) {
    this->MoveStrings(this->first, this->last, new_ptr, *this);
  } else {
    this->MoveStrings(this->first, where, new_ptr, *this);
    this->MoveStrings(where, this->last, new_ptr + offset + 1, *this);
  }
  this->ChangeArray(new_ptr, new_size, new_capacity);
  return this->first + offset;
}

struct MyDBLogMgr : CAsyncDBLogMgr {
  CAsyncDBLogMgr* Delete(unsigned char flag);
};

// OFFSET: 0x0040CB64
// FUNCTION: fn_00439
CAsyncDBLogMgr* MyDBLogMgr::Delete(unsigned char flag) {
  this->CAsyncDBLogMgr::~CAsyncDBLogMgr();
  if (flag & 1) {
    ::operator delete(this, 0x54);
  }
  return this;
}

namespace Json {
class Value {
public:
  class CZString {
  public:
    CZString(const CZString&);
    ~CZString();
    void* m_ptr;
    unsigned int m_owned;
  };
  Value(const Value&);
  ~Value();
  union {
    int m_int;
    double m_real;
    void* m_ptr;
  } m_value;
  unsigned int m_type;
  void* m_comments;
};
}

typedef Json::Value::CZString TreeKey;
typedef Json::Value TreeValue;

struct TreeNode {
  TreeNode* left;
  TreeNode* parent;
  TreeNode* right;
  unsigned char color;
  unsigned char isnil;
  unsigned short padding;
  TreeKey key;
  TreeValue value;
};

static_assert(sizeof(TreeNode) == 0x28, "");

struct TreeIterator {
  TreeNode* ptr;

  // INLINED
  explicit TreeIterator(TreeNode* node) : ptr(node) {}
  TreeIterator& Next();
};

// INLINED
TreeIterator& TreeIterator::Next() {
  if (this->ptr->right->isnil) {
    TreeNode* pnode = this->ptr->parent;
    while (!pnode->isnil && this->ptr == pnode->right) {
      this->ptr = pnode;
      pnode = pnode->parent;
    }
    this->ptr = pnode;
  } else {
    TreeNode* pnode = this->ptr->right;
    while (!pnode->left->isnil) {
      pnode = pnode->left;
    }
    this->ptr = pnode;
  }
  return *this;
}

struct JsonTreeBase {
  TreeNode* head;
  unsigned int size;

  static TreeNode* BuyHeadNode();
  // INLINED
  __forceinline JsonTreeBase() : head(nullptr), size(0) {
    this->head = JsonTreeBase::BuyHeadNode();
  }
  // INLINED
  ~JsonTreeBase() {
    std::_Deallocate<8>(this->head, 0x28);
  }
};

struct Tree : JsonTreeBase {
  Tree(const Tree& right, const void* al);
  void Tidy();
  void EraseSubtree(TreeNode* rootnode);
  // INLINED
  __forceinline void Clear() noexcept {
    TreeNode* const sentinel = this->head;
    this->EraseSubtree(sentinel->parent);
    this->head->parent = sentinel;
    this->head->left = sentinel;
    this->head->right = sentinel;
    this->size = 0;
  }
  TreeIterator EraseRange(TreeIterator first, TreeIterator last);
  TreeIterator EraseNode(TreeIterator where);
  TreeNode* Extract(TreeIterator where);
  void Rrotate(TreeNode* wherenode);
  void Lrotate(TreeNode* wherenode);
  // INLINED
  __forceinline TreeNode* Min(TreeNode* node) const {
    while (!node->left->isnil) {
      node = node->left;
    }
    return node;
  }
  // INLINED
  __forceinline TreeNode* Max(TreeNode* node) const {
    while (!node->right->isnil) {
      node = node->right;
    }
    return node;
  }
  TreeNode* CopyNodes(TreeNode* rootnode, TreeNode* wherenode, const Tree* right);
  TreeNode* CopyOrMove(const TreeNode* src);
};

// INLINED
void Tree::Rrotate(TreeNode* wherenode) {
  TreeNode* pnode = wherenode->left;
  wherenode->left = pnode->right;
  if (!pnode->right->isnil) {
    pnode->right->parent = wherenode;
  }
  pnode->parent = wherenode->parent;
  if (wherenode == this->head->parent) {
    this->head->parent = pnode;
  } else if (wherenode == wherenode->parent->right) {
    wherenode->parent->right = pnode;
  } else {
    wherenode->parent->left = pnode;
  }
  pnode->right = wherenode;
  wherenode->parent = pnode;
}

// INLINED
void Tree::Lrotate(TreeNode* wherenode) {
  TreeNode* pnode = wherenode->right;
  wherenode->right = pnode->left;
  if (!pnode->left->isnil) {
    pnode->left->parent = wherenode;
  }
  pnode->parent = wherenode->parent;
  if (wherenode == this->head->parent) {
    this->head->parent = pnode;
  } else if (wherenode == wherenode->parent->left) {
    wherenode->parent->left = pnode;
  } else {
    wherenode->parent->right = pnode;
  }
  pnode->left = wherenode;
  wherenode->parent = pnode;
}

// OFFSET: 0x00402430
// FUNCTION: fn_00084
TreeNode* JsonTreeBase::BuyHeadNode() {
  unsigned int node_size = 0x28;
  TreeNode* pnode = static_cast<TreeNode*>(std::_Allocate<8>(node_size));
  pnode->left = pnode;
  pnode->parent = pnode;
  pnode->right = pnode;
  pnode->color = 1;
  pnode->isnil = 1;
  return pnode;
}

// OFFSET: 0x00401E4B
// FUNCTION: fn_00068
void Tree::Tidy() {
  this->EraseRange(TreeIterator{this->head->left}, TreeIterator{this->head});
}

// OFFSET: 0x00401E5F
// FUNCTION: fn_00069
void Tree::EraseSubtree(TreeNode* rootnode) {
  for (TreeNode* cursor = rootnode; !cursor->isnil; rootnode = cursor) {
    this->EraseSubtree(cursor->right);
    cursor = cursor->left;
    auto& value = rootnode->value;
    auto& key = rootnode->key;
    value.~TreeValue();
    key.~TreeKey();
    std::_Deallocate<8>(rootnode, 0x28);
  }
}

// OFFSET: 0x00401EAE
// FUNCTION: fn_00070
TreeIterator Tree::EraseRange(TreeIterator first, TreeIterator last) {
  if (first.ptr == this->head->left && last.ptr == this->head) {
    Clear();
    return TreeIterator{this->head->left};
  } else {
    while (first.ptr != last.ptr) {
      TreeIterator old = first;
      first.Next();
      this->EraseNode(old);
    }
    return first;
  }
}

// OFFSET: 0x00402092
// FUNCTION: fn_00078
TreeIterator Tree::EraseNode(TreeIterator where) {
  TreeIterator successor = where;
  successor.Next();
  TreeNode* erased = this->Extract(where);
  auto& value = erased->value;
  auto& key = erased->key;
  value.~TreeValue();
  key.~TreeKey();
  unsigned int node_size = 0x28;
  std::_Deallocate<8>(erased, node_size);
  return TreeIterator{successor.ptr};
}

// OFFSET: 0x0040215C
// FUNCTION: fn_00081
TreeNode* Tree::Extract(TreeIterator where) {
  TreeNode* erased = where.ptr;
  where.Next();
  TreeNode* pnode = erased;
  TreeNode* fixnode;
  TreeNode* fixparent;
  if (pnode->left->isnil) {
    fixnode = pnode->right;
  } else if (pnode->right->isnil) {
    fixnode = pnode->left;
  } else {
    pnode = where.ptr;
    fixnode = pnode->right;
  }
  if (pnode == erased) {
    fixparent = erased->parent;
    if (!fixnode->isnil) {
      fixnode->parent = fixparent;
    }
    if (this->head->parent == erased) {
      this->head->parent = fixnode;
    } else if (fixparent->left == erased) {
      fixparent->left = fixnode;
    } else {
      fixparent->right = fixnode;
    }
    if (this->head->left == erased) {
      this->head->left = fixnode->isnil ? fixparent : this->Min(fixnode);
    }
    if (this->head->right == erased) {
      this->head->right = fixnode->isnil ? fixparent : this->Max(fixnode);
    }
  } else {
    erased->left->parent = pnode;
    pnode->left = erased->left;
    if (pnode == erased->right) {
      fixparent = pnode;
    } else {
      fixparent = pnode->parent;
      if (!fixnode->isnil) {
        fixnode->parent = fixparent;
      }
      fixparent->left = fixnode;
      pnode->right = erased->right;
      erased->right->parent = pnode;
    }
    if (this->head->parent == erased) {
      this->head->parent = pnode;
    } else if (erased->parent->left == erased) {
      erased->parent->left = pnode;
    } else {
      erased->parent->right = pnode;
    }
    pnode->parent = erased->parent;
    std::swap(erased->color, pnode->color);
  }
  if (erased->color == 1) {
    while (fixnode != this->head->parent && fixnode->color == 1) {
      if (fixnode == fixparent->left) {
        pnode = fixparent->right;
        if (pnode->color == 0) {
          pnode->color = 1;
          fixparent->color = 0;
          this->Lrotate(fixparent);
          pnode = fixparent->right;
        }
        if (pnode->isnil) {
          fixnode = fixparent;
        } else if (pnode->left->color == 1 && pnode->right->color == 1) {
          pnode->color = 0;
          fixnode = fixparent;
        } else {
          if (pnode->right->color == 1) {
            pnode->left->color = 1;
            pnode->color = 0;
            this->Rrotate(pnode);
            pnode = fixparent->right;
          }
          pnode->color = fixparent->color;
          fixparent->color = 1;
          pnode->right->color = 1;
          this->Lrotate(fixparent);
          break;
        }
      } else {
        pnode = fixparent->left;
        if (pnode->color == 0) {
          pnode->color = 1;
          fixparent->color = 0;
          this->Rrotate(fixparent);
          pnode = fixparent->left;
        }
        if (pnode->isnil) {
          fixnode = fixparent;
        } else if (pnode->right->color == 1 && pnode->left->color == 1) {
          pnode->color = 0;
          fixnode = fixparent;
        } else {
          if (pnode->left->color == 1) {
            pnode->right->color = 1;
            pnode->color = 0;
            this->Lrotate(pnode);
            pnode = fixparent->left;
          }
          pnode->color = fixparent->color;
          fixparent->color = 1;
          pnode->left->color = 1;
          this->Rrotate(fixparent);
          break;
        }
      }
      fixparent = fixnode->parent;
    }
    fixnode->color = 1;
  }
  if (this->size > 0) {
    --this->size;
  }
  return erased;
}

// INLINED
TreeNode* Tree::CopyOrMove(const TreeNode* src) {
  TreeNode* pnode = static_cast<TreeNode*>(std::_Allocate<8>(0x28));
  pnode->color = 0;
  pnode->isnil = 0;
  new (&pnode->key) TreeKey(src->key);
  new (&pnode->value) TreeValue(src->value);
  return pnode;
}

// INLINED
TreeNode* Tree::CopyNodes(TreeNode* rootnode, TreeNode* wherenode, const Tree* right) {
  TreeNode* newroot = this->head;
  if (!rootnode->isnil) {
    TreeNode* pnode = this->CopyOrMove(rootnode);
    pnode->parent = wherenode;
    pnode->color = rootnode->color;
    if (newroot->isnil) {
      newroot = pnode;
    }
    pnode->left = this->CopyNodes(rootnode->left, pnode, right);
    pnode->right = this->CopyNodes(rootnode->right, pnode, right);
  }
  return newroot;
}

// OFFSET: 0x00402476
// FUNCTION: fn_00086
Tree::Tree(const Tree& right, const void* al) {
  TreeNode* const newhead = this->head;
  try {
    newhead->parent = this->CopyNodes(right.head->parent, newhead, &right);
    this->size = right.size;

    TreeNode* const root = this->head->parent;
    if (!root->isnil) {
      this->head->left = this->Min(root);
      this->head->right = this->Max(this->head->parent);
    } else {
      this->head->left = this->head;
      this->head->right = this->head;
    }
  } catch (...) {
    this->Tidy();
    throw;
  }
}
