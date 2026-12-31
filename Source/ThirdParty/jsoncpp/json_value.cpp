#include "json/value.h"

#include <cstdlib>
#include <cstring>
#include <stdexcept>

#pragma intrinsic(strcmp, strlen, memcpy)

namespace Json {

class ValueAllocator {
public:
  // INLINED
  virtual ~ValueAllocator() = default;

  virtual char* makeMemberName(const char* name) = 0;
  virtual void releaseMemberName(char* name) = 0;
  virtual char* duplicateStringValue(const char* value, unsigned int length = -1) = 0;
  virtual void releaseStringValue(char* value) = 0;
};

class DefaultValueAllocator : public ValueAllocator {
public:
  char* makeMemberName(const char* name) override;
  void releaseMemberName(char* name) override;
  char* duplicateStringValue(const char* value, unsigned int length) override;
  void releaseStringValue(char* value) override;
};

// GLOBAL: gl_00134
const Value Value::null;

// OFFSET: 0x004013FA
// FUNCTION: fn_00036
char* DefaultValueAllocator::makeMemberName(const char* name) {
  return duplicateStringValue(name, -1);
}

// OFFSET: 0x0040140B
// FUNCTION: fn_00037
void DefaultValueAllocator::releaseMemberName(char* name) {
  releaseStringValue(name);
}

// OFFSET: 0x00401414
// FUNCTION: fn_00038
char* DefaultValueAllocator::duplicateStringValue(const char* value, unsigned int length) {
  if (length == -1) {
    length = static_cast<unsigned int>(strlen(value));
  }
  char* copy = static_cast<char*>(malloc(length + 1));
  memcpy(copy, value, length);
  copy[length] = 0;
  return copy;
}

// OFFSET: 0x00401454
// FUNCTION: fn_00039
void DefaultValueAllocator::releaseStringValue(char* value) {
  if (value) {
    free(value);
  }
}

// OFFSET: 0x0040146A
// FUNCTION: fn_00040
static ValueAllocator*& valueAllocator() {
  // GLOBAL: gl_00135
  static DefaultValueAllocator defaultValueAllocator;
  // GLOBAL: gl_00136
  static ValueAllocator* allocator = &defaultValueAllocator;
  return allocator;
}

Value::CommentInfo::CommentInfo() = default;

// OFFSET: 0x004014BE
// FUNCTION: fn_00042
Value::CommentInfo::~CommentInfo() {
  if (comment_) {
    valueAllocator()->releaseStringValue(comment_);
  }
}

// OFFSET: 0x00401504
// FUNCTION: fn_00043
void Value::CommentInfo::setComment(const char* text) {
  if (comment_) {
    valueAllocator()->releaseStringValue(comment_);
  }
  if (*text && *text != '/') {
    throw std::runtime_error("Comments must start with /");
  }
  comment_ = valueAllocator()->duplicateStringValue(text);
}

// OFFSET: 0x00401561
// FUNCTION: fn_00044
Value::CZString::CZString(const char* cstr, DuplicationPolicy policy)
    : cstr_(policy == duplicate ? valueAllocator()->makeMemberName(cstr) : cstr), index_(policy) {}

// OFFSET: 0x00401591
// FUNCTION: fn_00045
Value::CZString::CZString(const CZString& other)
    : cstr_(other.index_ != noDuplication && other.cstr_ ? valueAllocator()->makeMemberName(other.cstr_) : other.cstr_),
      index_(other.cstr_ ? (other.index_ != noDuplication ? duplicate : noDuplication) : other.index_) {}

// OFFSET: 0x004015D7
// FUNCTION: fn_00046
Value::CZString::~CZString() {
  if (cstr_ && index_ == duplicate) {
    valueAllocator()->releaseMemberName(const_cast<char*>(cstr_));
  }
}

// OFFSET: 0x00401623
// FUNCTION: fn_00047
bool Value::CZString::operator<(const CZString& other) const {
  if (cstr_) {
    return strcmp(cstr_, other.cstr_) < 0;
  }
  return index_ < other.index_;
}

// OFFSET: 0x00401668
// FUNCTION: fn_00048
bool Value::CZString::operator==(const CZString& other) const {
  if (cstr_) {
    return strcmp(cstr_, other.cstr_) == 0;
  }
  return index_ == other.index_;
}

// OFFSET: 0x004016AC
// FUNCTION: fn_00049
Value::Value(ValueType type) : type_(type), allocated_(false), comments_(nullptr) {
  switch (type) {
  case nullValue:
    break;
  case intValue:
  case uintValue:
    value_.int_ = 0;
    break;
  case realValue:
    value_.real_ = 0.0;
    break;
  case stringValue:
    value_.string_ = nullptr;
    break;
  case booleanValue:
    value_.bool_ = false;
    break;
  case arrayValue:
  case objectValue:
    value_.map_ = new ObjectValues();
    break;
  }
}

// INLINED
Value::Value(const std::string& value) : type_(stringValue), allocated_(true), comments_(nullptr) {
  value_.string_ = valueAllocator()->duplicateStringValue(value.c_str(), static_cast<unsigned int>(value.length()));
}

// OFFSET: 0x00401725
// FUNCTION: fn_00050
Value::Value(const Value& other) : type_(other.type_), comments_(nullptr) {
  switch (type_) {
  case nullValue:
  case intValue:
  case uintValue:
  case realValue:
  case booleanValue:
    value_ = other.value_;
    break;
  case stringValue:
    if (other.value_.string_) {
      value_.string_ = valueAllocator()->duplicateStringValue(other.value_.string_);
      allocated_ = true;
    } else {
      value_.string_ = nullptr;
    }
    break;
  case arrayValue:
  case objectValue:
    value_.map_ = new ObjectValues(*other.value_.map_);
    break;
  }

  if (other.comments_) {
    comments_ = new CommentInfo[numberOfCommentPlacement];
    for (int i = 0; i < numberOfCommentPlacement; ++i) {
      if (other.comments_[i].comment_) {
        comments_[i].setComment(other.comments_[i].comment_);
      }
    }
  }
}

// OFFSET: 0x00401821
// FUNCTION: fn_00051
Value::~Value() {
  switch (type_) {
  case stringValue:
    if (allocated_) {
      valueAllocator()->releaseStringValue(value_.string_);
    }
    break;
  case arrayValue:
  case objectValue:
    delete value_.map_;
    break;
  }
  delete[] comments_;
}

// INLINED
__forceinline void Value::swap(Value& other) {
  ValueType type = type_;
  type_ = other.type_;
  other.type_ = type;
  std::swap(value_, other.value_);
  int allocated = allocated_;
  allocated_ = other.allocated_;
  other.allocated_ = allocated;
}

// OFFSET: 0x004018C4
// FUNCTION: fn_00052
Value& Value::operator=(const Value& other) {
  Value temp(other);
  swap(temp);
  return *this;
}

// OFFSET: 0x0040192C
// FUNCTION: fn_00053
std::string Value::asString() const {
  switch (type_) {
  case stringValue:
    return value_.string_ ? value_.string_ : "";
  case booleanValue:
    return value_.bool_ ? "true" : "false";
  case intValue:
  case uintValue:
  case realValue:
  case arrayValue:
  case objectValue:
    throw std::runtime_error("Type is not convertible to string");
  default:
    return std::string();
  }
}

// OFFSET: 0x004019B7
// FUNCTION: fn_00054
int Value::asInt() const {
  switch (type_) {
  case nullValue:
    return 0;
  case intValue:
    return value_.int_;
  case uintValue:
    if (!(value_.uint_ < 2147483647u)) {
      throw std::runtime_error("integer out of signed integer range");
    }
    return value_.uint_;
  case realValue:
    if (!(value_.real_ >= -2147483648.0 && value_.real_ <= 2147483647.0)) {
      throw std::runtime_error("Real out of signed integer range");
    }
    return static_cast<int>(value_.real_);
  case booleanValue:
    return value_.bool_ ? 1 : 0;
  case stringValue:
  case arrayValue:
  case objectValue:
    throw std::runtime_error("Type is not convertible to int");
  }
  return 0;
}

// OFFSET: 0x00401A57
// FUNCTION: fn_00055
bool Value::asBool() const {
  switch (type_) {
  case nullValue:
    return false;
  case intValue:
    return value_.int_ != 0;
  case uintValue:
    return value_.uint_ != 0;
  case realValue:
    return value_.real_ != 0.0;
  case booleanValue:
    return value_.bool_;
  case stringValue:
    return value_.string_ && value_.string_[0] != 0;
  case arrayValue:
  case objectValue:
    return !value_.map_->empty();
  }
  return false;
}

// OFFSET: 0x00401ABF
// FUNCTION: fn_00056
Value& Value::operator[](unsigned int index) {
  if (type_ == nullValue) {
    *this = Value(arrayValue);
  }
  CZString key(index);
  ObjectValues::iterator it = value_.map_->lower_bound(key);
  if (it != value_.map_->end() && it->first == key) {
    return it->second;
  }
  return value_.map_->insert(it, std::pair<CZString, Value>(key, null))->second;
}

// OFFSET: 0x00401BA9
// FUNCTION: fn_00057
Value& Value::operator[](const char* key) {
  return resolveReference(key, false);
}

// OFFSET: 0x00401BB9
// FUNCTION: fn_00058
Value& Value::resolveReference(const char* key, bool) {
  if (type_ == nullValue) {
    *this = Value(objectValue);
  }
  CZString name(key, CZString::duplicateOnCopy);
  ObjectValues::iterator it;
  it = value_.map_->lower_bound(name);
  if (it != value_.map_->end() && it->first == name) {
    return it->second;
  }
  return value_.map_->insert(it, std::pair<CZString, Value>(name, null))->second;
}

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

// OFFSET: 0x00401CB9
// FUNCTION: fn_00061
void Value::setComment(const std::string& comment, CommentPlacement placement) {
  const char* text = comment.c_str();
  if (!comments_) {
    comments_ = new CommentInfo[numberOfCommentPlacement];
  }
  comments_[placement].setComment(text);
}

}
