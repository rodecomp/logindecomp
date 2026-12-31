#include "NOutputTextMgr.h"
#include "RagnarokLobbyServer/common/NSF_nexus_server_framework/NSyncObject.h"

#include <cstdio>
#include <cstring>
#include <new>

// GLOBAL: gl_00027
NOutputTextMgr* NOutputTextMgr::m_cpSelf = nullptr;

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
    char buf[0x800];
    memset(buf, 0, sizeof(buf));
    sprintf_s(buf, sizeof(buf), "[%02d:%02d:%02d:%04d] %s", time.wHour, time.wMinute, time.wSecond, time.wMilliseconds, in_Text.c_str());
    ++m_LineCnt;
    std::vector<char> note(buf, buf + strlen(buf));
    m_Note.insert(std::make_pair(m_LineCnt, note));
    if (m_Note.size() > 0x32) {
      m_Note.erase(m_Note.begin());
    }
  }
}

