#include "NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <cstdio>
#include <cstring>
#include <new>

// GLOBAL: gl_00027
NOutputTextMgr* NOutputTextMgr::m_cpSelf = nullptr;

typedef std::_Tree_node<std::pair<const unsigned int, std::vector<char>>, void*> NoteTreeNode;

struct NoteTreeBase {
  /* 0000 */ NoteTreeNode* head;
  /* 0004 */ unsigned int size;

  // INLINED
  inline ~NoteTreeBase() {
    std::allocator<NoteTreeNode> alloc;
    alloc.deallocate(head, 1);
  }
};

struct NoteTree : NoteTreeBase {
  ~NoteTree();
};

struct NoteMap : NoteTree {
  ~NoteMap();
};

struct NotePair {
  /* 0000 */ unsigned int first;
  /* 0004 */ std::vector<char> second;

  ~NotePair();
};

struct NoteVector {
  /* 0000 */ char* first;
  /* 0004 */ char* last;
  /* 0008 */ char* end;

  ~NoteVector();
};

struct NOutputTextMgrDeletingDestructor {
  void* ScalarDeletingDestructor(unsigned char flags);
};

// OFFSET: 0x00411AEB
// FUNCTION: fn_00632
template class std::_Tree_comp_alloc<std::_Tmap_traits<unsigned int, std::vector<char>, std::less<unsigned int>, std::allocator<std::pair<const unsigned int, std::vector<char>>>, false>>;

// OFFSET: 0x0041F525
// FUNCTION: fn_01066
NoteTree::~NoteTree() {
  std::map<unsigned int, std::vector<char>>* container = reinterpret_cast<std::map<unsigned int, std::vector<char>>*>(this);
  container->erase(container->begin(), container->end());
}

// OFFSET: 0x0041F57E
// FUNCTION: fn_01067
NoteMap::~NoteMap() {
}

// OFFSET: 0x0041F5BA
// FUNCTION: fn_01068
NotePair::~NotePair() {
}

// OFFSET: 0x0041F5F9
// FUNCTION: fn_01069
NoteVector::~NoteVector() {
  typedef std::vector<char> CharVector;
  reinterpret_cast<CharVector*>(this)->~CharVector();
}

// OFFSET: 0x0041F6DF
// FUNCTION: fn_01072
void* NOutputTextMgrDeletingDestructor::ScalarDeletingDestructor(unsigned char flags) {
  NOutputTextMgr* obj = reinterpret_cast<NOutputTextMgr*>(this);
  obj->NOutputTextMgr::~NOutputTextMgr();
  if (flags & 1) {
    ::operator delete(obj, sizeof(NOutputTextMgr));
  }
  return obj;
}

// OFFSET: 0x0041F4E0
// FUNCTION: fn_01065
NOutputTextMgr::NOutputTextMgr() : m_LineCnt(0) {
  m_bOK = false;
  InitializeCriticalSection(&m_CS);
  m_bOK = true;
}

// OFFSET: 0x0041F62D
// FUNCTION: fn_01070
NOutputTextMgr::~NOutputTextMgr() {
  DeleteCriticalSection(&m_CS);
}

// OFFSET: 0x0041F701
// FUNCTION: fn_01073
bool NOutputTextMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) NOutputTextMgr();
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

// OFFSET: 0x0041F76B
// FUNCTION: fn_01074
void NOutputTextMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0041F783
// FUNCTION: fn_01075
unsigned int NOutputTextMgr::GetMaxLineCnt() {
  NSyncObject sync(m_CS);
  return m_LineCnt;
}

// OFFSET: 0x0041F7B8
// FUNCTION: fn_01076
std::string NOutputTextMgr::GetNote(unsigned int in_Line) {
  NSyncObject sync(m_CS);
  std::map<unsigned int, std::vector<char>>::iterator it = m_Note.find(in_Line);
  if (it == m_Note.end()) {
    return std::string("");
  }
  return std::string(it->second.begin(), it->second.end());
}

// OFFSET: 0x0041F838
// FUNCTION: fn_01077
void NOutputTextMgr::Insert(std::string in_Text) {
  if (this != nullptr) {
    NSyncObject sync(m_CS);
    SYSTEMTIME time;
    GetLocalTime(&time);
    char buf[0x800] = "00:00:00:0000";
    sprintf_s(buf, sizeof(buf), "[%02d:%02d:%02d:%04d] %s", time.wHour, time.wMinute, time.wSecond, time.wMilliseconds, in_Text.c_str());
    ++m_LineCnt;
    m_Note.insert(std::make_pair(m_LineCnt, std::vector<char>(buf, buf + strlen(buf))));
    if (m_Note.size() > 0x32) {
      m_Note.erase(m_Note.begin());
    }
  }
}

// OFFSET: 0x0041F9AD
// FUNCTION: fn_01078
void NOutputTextMgr::InsertFmt(NOutputTextMgr* in_Mgr, const char* in_Fmt, ...) {
  if (in_Mgr != nullptr) {
    char buf[0x801];
    memset(buf, 0, sizeof(buf));
    va_list args;
    va_start(args, in_Fmt);
    _vsnprintf(buf, 0x800, in_Fmt, args);
    va_end(args);
    in_Mgr->Insert(std::string(buf));
  }
}
