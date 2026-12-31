#include "ThirdParty/jsoncpp/json/reader.h"
#include <string>

template __declspec(noinline) std::string& std::basic_string<char>::assign(const char*);
template __declspec(noinline) std::string& std::basic_string<char>::append(const char*);
template __forceinline decltype(auto) Json::Reader::Errors::emplace_back<>();
template __declspec(noinline) std::deque<Json::Value*>::deque();
template __forceinline std::_Deque_alloc<std::_Deque_base_types<Json::Value*, std::allocator<Json::Value*>>>::_Deque_alloc();
template __forceinline void std::deque<Json::Value*>::_Mybase::_Alloc_proxy();
template __declspec(noinline) std::deque<Json::Reader::ErrorInfo>::deque();
template __forceinline std::_Deque_alloc<std::_Deque_base_types<Json::Reader::ErrorInfo, std::allocator<Json::Reader::ErrorInfo>>>::_Deque_alloc();
template __forceinline void std::deque<Json::Reader::ErrorInfo>::_Mybase::_Alloc_proxy();
template __forceinline void std::_Default_allocator_traits<Json::Reader::Errors::allocator_type>::construct(allocator_type&, value_type*, value_type&);
