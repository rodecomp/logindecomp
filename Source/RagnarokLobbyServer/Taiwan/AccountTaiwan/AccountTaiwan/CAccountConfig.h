#pragma once

#include <string>

struct CResultSource {
  /* 0000 */ bool m_bOK;
  /* 0004 */ const char* m_pszMessage;
};

struct CResult {
  /* 0000 */ bool m_bOK;
  /* 0004 */ std::string m_strMessage;

  CResult(const CResultSource& in_Source);
};

class CAccountConfig {
public:
  static CAccountConfig* m_cpSelf;

  static bool CreateInstance();
  static void DestroyInstance();

  /* 0000 */ char m_szModuleFileName[0x104];
  /* 0104 */ std::string m_GoogleOTPURL;
  /* 011C */ bool m_bUnknown_011C;
  /* 011D */ bool m_bOK;
  /* 011E */ bool m_bUnknown_011E;
  /* 0120 */ unsigned long m_dwIOCPWorkerThreadNum;
  /* 0124 */ int m_nSID;
  /* 0128 */ std::string m_GlobalInfoDBPasswd;
  /* 0140 */ std::string m_LoginDBPasswd;
  /* 0158 */ std::string m_LogDBPasswd;
  /* 0170 */ std::string m_UnknownDBPasswd;
  /* 0188 */ std::string m_WUCSDBPasswd;
  /* 01A0 */ std::string m_BSSAgencyDBPasswd;

  CAccountConfig();
  ~CAccountConfig();

  // INLINED
  bool isOK() const {
    return m_bOK;
  }

  bool Create();
  CResult LoadDBPasswords();
  bool LoadLua();
  std::string GetBSSAgencyDBPasswd() const;
  std::string GetGlobalInfoDBPasswd() const;
  std::string GetLogDBPasswd() const;
  std::string GetWUCSDBPasswd() const;
  std::string GetLoginDBPasswd() const;
  std::string GetGoogleOTPURL() const;
  // INLINED
  static CAccountConfig* GetObj() {
    return m_cpSelf;
  }
  // INLINED
  int GetSID() const {
    return m_nSID;
  }
  void SetGoogleOTPURL(const std::string in_URL);
};

static_assert(sizeof(CAccountConfig) == 0x1B8, "");
