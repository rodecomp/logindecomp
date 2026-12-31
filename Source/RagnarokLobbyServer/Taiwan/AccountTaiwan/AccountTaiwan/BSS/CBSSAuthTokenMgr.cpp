#include "CBSSAuthTokenMgr.h"

#include <algorithm>
#include <ctime>
#include <functional>
#include <new>
#include <random>

namespace {

// GLOBAL: gl_00115
std::mt19937 g_BSSAuthTokenMersenneTwister(static_cast<unsigned int>(std::time(nullptr)));
// GLOBAL: gl_00116
std::uniform_int_distribution<int> g_BSSAuthTokenDistribution;
// GLOBAL: gl_00117
auto g_BSSAuthTokenGenerator = std::bind(g_BSSAuthTokenDistribution, g_BSSAuthTokenMersenneTwister);

class CRandomPred {
public:
  // INLINED
  virtual ~CRandomPred() {
  }

  // INLINED
  unsigned int operator()(const unsigned int in_Max) {
    int r = g_BSSAuthTokenGenerator() % 20001;
    if (r != 0) {
      return r % in_Max;
    }
    return 0;
  }
};

}

// GLOBAL: gl_00030
CBSSAuthTokenMgr* CBSSAuthTokenMgr::m_cpSelf = nullptr;

// OFFSET: 0x004103F8
// FUNCTION: fn_00579
bool CBSSAuthTokenMgr::CreateInstance() {
  if (m_cpSelf != nullptr) {
    return false;
  }

  m_cpSelf = new (std::nothrow) CBSSAuthTokenMgr();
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

// OFFSET: 0x00410465
// FUNCTION: fn_00580
void CBSSAuthTokenMgr::DestroyInstance() {
  if (m_cpSelf != nullptr) {
    delete m_cpSelf;
    m_cpSelf = nullptr;
  }
}

// OFFSET: 0x0041047D
// FUNCTION: fn_00581
std::string CBSSAuthTokenMgr::GetAuthToken() {
  std::string AuthToken("MZi2rTgCAcRPO0yU", sizeof("MZi2rTgCAcRPO0yU") - 1);
  CRandomPred RandomPred;
  std::random_shuffle(AuthToken.begin(), AuthToken.end(), RandomPred);
  return AuthToken;
}
