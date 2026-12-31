#pragma once

#include <windows.h>
#include <sql.h>
#include <sqlext.h>
#include <string>
#include <tuple>

class NODBCSessionObject {
public:
  /* 0004 */ const std::string m_strName;
  /* 001C */ const std::string m_strConnectionStr;
  /* 0034 */ bool m_bOK;
  /* 0038 */ SQLHENV m_henv;
  /* 003C */ SQLHDBC m_hdbc;

  NODBCSessionObject(const std::string in_strName, const std::string in_strConnectionStr);
  virtual ~NODBCSessionObject();

  // FOLDED: fn_00623
  std::string GetName() const {
    return m_strName;
  }
  std::tuple<bool, std::string, std::string, int> Connect();
  bool Create();
  void Disconnect();
  bool isConnect() const;
  bool isOK() const;
};

static_assert(sizeof(NODBCSessionObject) == 0x40, "");
