#pragma once

#include <string>
#include <tuple>

const char* GetFormatString(const char* in_pFmt, ...);
const char* GetResultString(const std::tuple<bool, std::string, std::string, int>& in_Ret);
