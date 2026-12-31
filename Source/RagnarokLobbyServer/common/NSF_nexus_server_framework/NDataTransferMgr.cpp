#include "NDataTransferMgr.h"
#include "NSyncObject.h"

#include <time.h>

// GLOBAL: gl_00162
NDataTransferMgr* NDataTransferMgr::m_cpSelf = nullptr;

namespace {

class lcDataTransferKeyGenerator {
public:
  /* 0004 */ unsigned int m_Key;

  // INLINED
  lcDataTransferKeyGenerator() : m_Key(0) {
  }
  // INLINED
  virtual ~lcDataTransferKeyGenerator() {
  }

  // INLINED
  unsigned int operator()() {
    return m_Key++;
  }
};

// GLOBAL: gl_00099
lcDataTransferKeyGenerator g_DataTransferKeyGenerator;

}

// OFFSET: 0x0043CAC4
// FUNCTION: fn_01843
NDataTransferMgr::lcData::lcData(const std::vector<unsigned char>& in_Data, const unsigned int in_Time)
  : m_Data(in_Data), m_Time(in_Time) {
}

// OFFSET: 0x0043CAFE
// FUNCTION: fn_01844
NDataTransferMgr::lcData::lcData() : m_Data(), m_Time(0) {
}

// OFFSET: 0x0043CBC4
// FUNCTION: fn_01847
NDataTransferMgr::lcData& NDataTransferMgr::lcData::operator=(const lcData& in_rhs) {
  m_Data = in_rhs.m_Data;
  m_Time = in_rhs.m_Time;
  return *this;
}

// OFFSET: 0x0043CC4D
// FUNCTION: fn_01849
unsigned int NDataTransferMgr::Put(const std::vector<unsigned char>& in_Data) {
  NSyncObject sync(m_CS);

  const unsigned int curTime = static_cast<unsigned int>(_time32(nullptr));
  const unsigned int key = g_DataTransferKeyGenerator();
  m_DataContainer[key] = lcData(in_Data, curTime);

  std::map<unsigned int, lcData>::iterator iter = m_DataContainer.begin();
  if (iter != m_DataContainer.end() && iter->second.m_Time + 30 < curTime) {
    m_DataContainer.erase(iter);
  }

  return key;
}

// OFFSET: 0x0043CD03
// FUNCTION: fn_01850
unsigned int NDataTransferMgr::Put(const std::string in_Data) {
  if (this == nullptr) {
    return 0;
  }

  std::vector<unsigned char> data(in_Data.begin(), in_Data.end());
  return this->Put(data);
}
