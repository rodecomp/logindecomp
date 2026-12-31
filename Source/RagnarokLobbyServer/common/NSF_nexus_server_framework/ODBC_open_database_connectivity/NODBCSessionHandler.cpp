#include "NODBCSessionHandler.h"

#include "NODBCSessionMgr.h"
#include <cstring>

namespace {

// INLINED
__forceinline NODBCSessionMgr* GetSessionMgr() {
  return NODBCSessionMgr::m_cpSelf;
}

}

// OFFSET: 0x004249FD
// FUNCTION: fn_01317
NODBCSessionHandler::NODBCSessionHandler(const std::string in_Name) : m_cpSessionObject(nullptr), m_hstmt(SQL_NULL_HSTMT) {
  m_bOK = false;
  m_cpSessionObject = GetSessionMgr()->GetSession(in_Name);
  if (m_cpSessionObject != nullptr) {
    SQLRETURN result = SQLAllocHandle(SQL_HANDLE_STMT, m_cpSessionObject->m_hdbc, &m_hstmt);
    if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result) {
      return;
    }
  }
  m_bOK = true;
}

// OFFSET: 0x00424A8C
// FUNCTION: fn_01318
NODBCSessionHandler::~NODBCSessionHandler() {
  if (m_hstmt != SQL_NULL_HSTMT) {
    SQLCloseCursor(m_hstmt);
    SQLFreeHandle(SQL_HANDLE_STMT, m_hstmt);
    m_hstmt = SQL_NULL_HSTMT;
  }
  if (m_cpSessionObject != nullptr) {
    GetSessionMgr()->PutSession(m_cpSessionObject);
    m_cpSessionObject = nullptr;
  }
}

// OFFSET: 0x00424B1B
// FUNCTION: fn_01320
SQLRETURN NODBCSessionHandler::BindCol(
    SQLUSMALLINT in_ColumnNumber,
    SQLSMALLINT in_TargetType,
    SQLPOINTER in_TargetValue,
    SQLLEN in_BufferLength,
    SQLLEN* in_StrLen_or_Ind) {
  return SQLBindCol(m_hstmt, in_ColumnNumber, in_TargetType, in_TargetValue, in_BufferLength, in_StrLen_or_Ind);
}

// OFFSET: 0x00424B39
// FUNCTION: fn_01321
SQLRETURN NODBCSessionHandler::BindParameter(
    SQLUSMALLINT in_ParameterNumber,
    SQLSMALLINT in_InputOutputType,
    SQLSMALLINT in_ValueType,
    SQLSMALLINT in_ParameterType,
    SQLULEN in_ColumnSize,
    SQLSMALLINT in_DecimalDigits,
    SQLPOINTER in_ParameterValuePtr,
    SQLLEN in_BufferLength,
    SQLLEN* in_StrLen_or_IndPtr) {
  return SQLBindParameter(
      m_hstmt,
      in_ParameterNumber,
      in_InputOutputType,
      in_ValueType,
      in_ParameterType,
      in_ColumnSize,
      in_DecimalDigits,
      in_ParameterValuePtr,
      in_BufferLength,
      in_StrLen_or_IndPtr);
}

// OFFSET: 0x00424B63
// FUNCTION: fn_01322
void NODBCSessionHandler::Disconnect() {
  if (m_hstmt != SQL_NULL_HSTMT) {
    SQLCloseCursor(m_hstmt);
    SQLFreeHandle(SQL_HANDLE_STMT, m_hstmt);
    m_hstmt = SQL_NULL_HSTMT;
  }
  if (m_cpSessionObject != nullptr) {
    m_cpSessionObject->Disconnect();
  }
}

// OFFSET: 0x00424B8F
// FUNCTION: fn_01323
SQLRETURN NODBCSessionHandler::ExecDirect(const std::string in_strQuery) {
  return SQLExecDirect(m_hstmt, reinterpret_cast<SQLCHAR*>(const_cast<char*>(in_strQuery.c_str())), SQL_NTS);
}

// OFFSET: 0x00424BCF
// FUNCTION: fn_01324
SQLRETURN NODBCSessionHandler::Fetch() {
  return SQLFetch(m_hstmt);
}

// OFFSET: 0x00424BD8
// FUNCTION: fn_01325
std::string NODBCSessionHandler::GetErrorString() {
  if (m_hstmt == SQL_NULL_HSTMT) {
    return "odbc statement handler null";
  }

  SQLCHAR state[64] = {};
  SQLCHAR message[1024] = {};
  SQLINTEGER nativeError = 0;
  std::string error;
  for (int record = 1; record < 10; ++record) {
    SQLRETURN result = SQLGetDiagRec(SQL_HANDLE_STMT, m_hstmt, record, state, &nativeError, message, sizeof(message), nullptr);
    if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result) {
      break;
    }
    error += std::string(reinterpret_cast<const char*>(message));
  }
  return error.empty() ? std::string("unknown") : error;
}

// OFFSET: 0x00424DBE
// FUNCTION: fn_01326
void NODBCSessionHandler::LogError(const char* in_File, int in_Line, int in_Option) {
  const char* fileName = std::strrchr(in_File, '\\') ? std::strrchr(in_File, '\\') + 1 : in_File;
  if (m_hstmt == SQL_NULL_HSTMT) {
    return;
  }

  SQLCHAR state[64] = {};
  SQLCHAR message[1024] = {};
  SQLINTEGER nativeError = 0;
  for (int record = 1; record < 10; ++record) {
    SQLRETURN result = SQLGetDiagRec(SQL_HANDLE_STMT, m_hstmt, record, state, &nativeError, message, sizeof(message), nullptr);
    if (SQL_SUCCESS != result && SQL_SUCCESS_WITH_INFO != result) {
      break;
    }
  }
}
