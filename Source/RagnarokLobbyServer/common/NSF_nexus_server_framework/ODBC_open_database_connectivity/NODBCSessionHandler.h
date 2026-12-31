#pragma once

#include "NODBCSessionObject.h"
#include <string>

class NODBCSessionHandler {
public:
  /* 0004 */ bool m_bOK;
  /* 0008 */ NODBCSessionObject* m_cpSessionObject;
  /* 000C */ SQLHSTMT m_hstmt;

  NODBCSessionHandler(const std::string in_Name);
  virtual ~NODBCSessionHandler();

  SQLRETURN BindCol(
      SQLUSMALLINT in_ColumnNumber,
      SQLSMALLINT in_TargetType,
      SQLPOINTER in_TargetValue,
      SQLLEN in_BufferLength,
      SQLLEN* in_StrLen_or_Ind);
  SQLRETURN BindParameter(
      SQLUSMALLINT in_ParameterNumber,
      SQLSMALLINT in_InputOutputType,
      SQLSMALLINT in_ValueType,
      SQLSMALLINT in_ParameterType,
      SQLULEN in_ColumnSize,
      SQLSMALLINT in_DecimalDigits,
      SQLPOINTER in_ParameterValuePtr,
      SQLLEN in_BufferLength,
      SQLLEN* in_StrLen_or_IndPtr);
  void Disconnect();
  SQLRETURN ExecDirect(const std::string in_strQuery);
  SQLRETURN Fetch();
  std::string fn_01325();
  std::string GetErrorString();
  void LogError(const char* in_File, int in_Line, int in_Option);
};

static_assert(sizeof(NODBCSessionHandler) == 0x10, "");
