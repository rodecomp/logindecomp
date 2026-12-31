#pragma once

#include <map>
#include <string>

namespace Json {

enum CommentPlacement {
  commentBefore = 0,
  commentAfterOnSameLine,
  commentAfter,
  numberOfCommentPlacement
};

enum ValueType {
  nullValue = 0,
  intValue,
  uintValue,
  realValue,
  stringValue,
  booleanValue,
  arrayValue,
  objectValue
};

class Value {
  class CZString;
  struct CommentInfo;
  typedef std::map<CZString, Value> ObjectValues;

  union ValueHolder {
    /* 0000 */ int int_;
    /* 0000 */ unsigned int uint_;
    /* 0000 */ double real_;
    /* 0000 */ bool bool_;
    /* 0000 */ char* string_;
    /* 0000 */ ObjectValues* map_;
  };

  /* 0000 */ ValueHolder value_;
  /* 0008 */ ValueType type_ : 8;
  /* 0008 */ unsigned int allocated_ : 1;
  /* 000C */ CommentInfo* comments_;

public:
  bool isArray() const;
  bool isObject() const;
};

static_assert(sizeof(Value) == 16, "");

}
