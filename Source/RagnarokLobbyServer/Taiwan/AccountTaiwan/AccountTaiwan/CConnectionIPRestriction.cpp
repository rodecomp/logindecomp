#include "CConnectionIPRestriction.h"

#include <algorithm>
#include <new>

// GLOBAL: gl_00049
CConnectionIPRestriction* CConnectionIPRestriction::m_cpSelf = nullptr;

// OFFSET: 0x00407F71
// FUNCTION: fn_00276
CConnectionIPRestriction::CConnectionIPRestriction() {
  m_bOK = true;
}

// OFFSET: 0x004080F5
// FUNCTION: fn_00282
CConnectionIPRestriction::~CConnectionIPRestriction() {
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
