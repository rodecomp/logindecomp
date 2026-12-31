#include "json/value.h"

namespace Json {

// OFFSET: 0x00401C97
// FUNCTION: fn_00059
bool Value::isArray() const {
  return type_ == nullValue || type_ == arrayValue;
}

// OFFSET: 0x00401CA8
// FUNCTION: fn_00060
bool Value::isObject() const {
  return type_ == nullValue || type_ == objectValue;
}

}
