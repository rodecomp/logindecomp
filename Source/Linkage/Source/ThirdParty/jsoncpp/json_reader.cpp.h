#include "ThirdParty/jsoncpp/json/reader.h"
#include <string>

template __declspec(noinline) std::string& std::basic_string<char>::assign(const char*);
template __forceinline decltype(auto) Json::Reader::Errors::emplace_back<>();
