#include "NODBCSessionObject.h"
#include "RagnarokLobbyServer/common/NUtil.h"

// OFFSET: 0x0042EFA3
// FUNCTION: fn_01373
NODBCSessionObject::NODBCSessionObject(const std::string in_strName, const std::string in_strConnectionStr)
  : m_strName(in_strName), m_strConnectionStr(in_strConnectionStr), m_bOK(false) {
  if (Create()) {
    m_bOK = true;
  }
}

// OFFSET: 0x0042F025
// FUNCTION: fn_01374
NODBCSessionObject::~NODBCSessionObject() {
  if (m_hdbc != SQL_NULL_HDBC) {
    SQLDisconnect(m_hdbc);
    SQLFreeHandle(SQL_HANDLE_DBC, m_hdbc);
    m_hdbc = SQL_NULL_HDBC;
  }
  if (m_henv != SQL_NULL_HENV) {
    SQLFreeHandle(SQL_HANDLE_ENV, m_henv);
    m_henv = SQL_NULL_HENV;
  }
}

// OFFSET: 0x0042F333
// FUNCTION: fn_01377
void NODBCSessionObject::Disconnect() {
  if (m_hdbc != SQL_NULL_HDBC) {
    SQLDisconnect(m_hdbc);
    SQLFreeHandle(SQL_HANDLE_DBC, m_hdbc);
    m_hdbc = SQL_NULL_HDBC;
  }
}

// OFFSET: 0x0042F354
// FUNCTION: fn_01378
bool NODBCSessionObject::Create() {
  m_henv = SQL_NULL_HENV;
  m_hdbc = SQL_NULL_HDBC;

  SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &m_henv);
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    return false;
  }

  ret = SQLSetEnvAttr(m_henv, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3), SQL_IS_INTEGER);
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    return false;
  }

  return true;
}

// OFFSET: 0x0042F3A2
// FUNCTION: fn_01379
bool NODBCSessionObject::isConnect() const {
  return m_hdbc != SQL_NULL_HDBC;
}

// OFFSET: 0x0042F3AA
// FUNCTION: fn_01380
bool NODBCSessionObject::isOK() const {
  return m_bOK;
}

// OFFSET: 0x0042F0D3
// FUNCTION: fn_01376
std::tuple<bool, std::string, std::string, int> NODBCSessionObject::Connect() {
  SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_DBC, m_henv, &m_hdbc);
  if (SQL_SUCCESS != ret && SQL_SUCCESS_WITH_INFO != ret) {
    return std::tuple<bool, std::string, std::string, int>(false, "SQLAllocHandle",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionobject.cpp", 63);
  }

  SQLCHAR connection[1024] = {};
  _snprintf_s(reinterpret_cast<char*>(connection), sizeof(connection), _TRUNCATE, "%s", m_strConnectionStr.c_str());
  SQLCHAR output[1024] = {};
  ret = SQLDriverConnect(m_hdbc, nullptr, connection, SQL_NTS, output, sizeof(output), nullptr, SQL_DRIVER_NOPROMPT);
  if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) {
    SQLCHAR state[64] = {};
    SQLCHAR message[1024] = "unknown";
    SQLINTEGER nativeError = 0;
    SQLGetDiagRec(SQL_HANDLE_DBC, m_hdbc, 1, state, &nativeError, message, sizeof(message), nullptr);
    if (m_hdbc != SQL_NULL_HDBC) {
      SQLFreeHandle(SQL_HANDLE_DBC, m_hdbc);
      m_hdbc = SQL_NULL_HDBC;
    }
    return std::tuple<bool, std::string, std::string, int>(false, GetFormatString("%s\n%s", GetName().c_str(), message),
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionobject.cpp", 88);
  }

  return std::tuple<bool, std::string, std::string, int>(true, "good",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\common\\"
      "nsf(nexus server framework)\\odbc(open database connectivity)\\nodbcsessionobject.cpp", 91);
}
