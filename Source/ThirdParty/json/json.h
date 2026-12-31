#pragma once

#include <deque>
#include <map>
#include <stack>
#include <string>

namespace Json {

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

class Features {
public:
  /* 0000 */ bool allowComments_;
  /* 0001 */ bool strictRoot_;
  /* 0002 */ bool allowDroppedNullPlaceholders_;
  /* 0003 */ bool allowNumericKeys_;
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
  /* 0010 */ size_t start_;
  /* 0014 */ size_t limit_;

public:
  Value(ValueType type = nullValue);
  ~Value();
  std::string asString() const;
  int asInt() const;
  bool asBool() const;
  Value& operator[](const char* key);
};

static_assert(sizeof(Value) == 0x18, "");

class Reader {
public:
  typedef char Char;
  typedef const Char* Location;

  Reader();
  bool parse(const std::string& document, Value& root, bool collectComments = true);

private:
  enum TokenType {
    tokenEndOfStream = 0,
    tokenObjectBegin,
    tokenObjectEnd,
    tokenArrayBegin,
    tokenArrayEnd,
    tokenString,
    tokenNumber,
    tokenTrue,
    tokenFalse,
    tokenNull,
    tokenArraySeparator,
    tokenMemberSeparator,
    tokenComment,
    tokenError
  };

  class Token {
  public:
    /* 0000 */ TokenType type_;
    /* 0004 */ Location start_;
    /* 0008 */ Location end_;
  };

  class ErrorInfo {
  public:
    /* 0000 */ Token token_;
    /* 000C */ std::string message_;
    /* 0024 */ Location extra_;
  };

  typedef std::deque<ErrorInfo> Errors;
  typedef std::stack<Value*> Nodes;

  /* 0000 */ Nodes nodes_;
  /* 0014 */ Errors errors_;
  /* 0028 */ std::string document_;
  /* 0040 */ Location begin_;
  /* 0044 */ Location end_;
  /* 0048 */ Location current_;
  /* 004C */ Location lastValueEnd_;
  /* 0050 */ Value* lastValue_;
  /* 0054 */ std::string commentsBefore_;
  /* 006C */ Features features_;
  /* 0070 */ bool collectComments_;
};

static_assert(sizeof(Reader) == 0x74, "");

}
