#pragma once

#include <map>
#include <utility>

struct SUserData {
  /* 0000 */ int m_nSex;
  /* 0004 */ unsigned int m_nAuthCode;
  /* 0008 */ unsigned int m_nAID;
  /* 000C */ char m_szID[24];
  /* 0024 */ char m_szPersonalNum[25];
  /* 003D */ char m_szEmail[40];
  /* 0068 */ int m_nTotalUsingTime;
  /* 006C */ unsigned long m_dwIP;
  /* 0070 */ int m_nSID;
  /* 0074 */ int m_bIsConnected;
  /* 0078 */ char unknown_0078[4];
  /* 007C */ unsigned short m_nRateType;
  /* 0080 */ unsigned long m_dwExpireTime;
  /* 0084 */ char m_szAuthToken[0x14];
};

static_assert(sizeof(SUserData) == 0x98, "");

class CUserList {
public:
  static CUserList* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0004 */ bool m_bOK;
  /* 0008 */ int m_nConnectedUserCount;
  /* 000C */ std::map<unsigned int, SUserData> m_list;

  CUserList();
  virtual ~CUserList();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }
  void Delete(const unsigned int in_AID);
  SUserData* Find(const unsigned int in_AID);
  std::pair<bool, SUserData> Get(const unsigned int in_AID);
  void Insert(const unsigned int in_AID, const SUserData& in_Data);
  void UpdateVerifyTime(const unsigned int in_AID, const unsigned long in_ExpireTime);
};

static_assert(sizeof(CUserList) == 0x14, "");
