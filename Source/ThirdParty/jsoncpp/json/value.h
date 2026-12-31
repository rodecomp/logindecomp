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

class ValueAllocator {
public:
  // INLINED
  virtual ~ValueAllocator() = default;

  virtual char* makeMemberName(const char* name) = 0;
  virtual void releaseMemberName(char* name) = 0;
  virtual char* duplicateStringValue(const char* value, unsigned int length = -1) = 0;
  virtual void releaseStringValue(char* value) = 0;
};

ValueAllocator*& valueAllocator();

class Value {
  class CZString {
  public:
    enum DuplicationPolicy { noDuplication, duplicate, duplicateOnCopy };

    // INLINED
    explicit CZString(int index) : cstr_(nullptr), index_(index) {}

    CZString(const char* cstr, DuplicationPolicy policy);
    CZString(const CZString& other);
    ~CZString();
    bool operator<(const CZString& other) const;
    bool operator==(const CZString& other) const;

  private:
    /* 0000 */ const char* cstr_;
    /* 0004 */ int index_;
  };

  typedef std::map<CZString, Value> ObjectValues;

  struct CommentInfo {
    /* 0000 */ char* comment_ = nullptr;

    CommentInfo();
    ~CommentInfo();
    void setComment(const char* text);
  };

  union ValueHolder {
    /* 0000 */ int int_;
    /* 0000 */ unsigned int uint_;
    /* 0000 */ double real_;
    /* 0000 */ bool bool_;
    /* 0000 */ char* string_;
    /* 0000 */ ObjectValues* map_;
  };

public:
  static const Value null;
  static const int minInt = int(~(unsigned(-1) / 2));
  static const int maxInt = int(unsigned(-1) / 2);
  static const unsigned int maxUInt = unsigned(-1);

private:
  /* 0000 */ ValueHolder value_;
  /* 0008 */ ValueType type_ : 8;
  /* 0008 */ unsigned int allocated_ : 1;
  /* 000C */ CommentInfo* comments_;

  Value& resolveReference(const char* key, bool isStatic);

public:
  // INLINED
  Value() : type_(nullValue), allocated_(false), comments_(nullptr) {}

  Value(ValueType type);

  // INLINED
  __forceinline Value(int value) : type_(intValue), allocated_(false), comments_(nullptr) {
    value_.int_ = value;
  }

  // INLINED
  __forceinline Value(unsigned int value) : type_(uintValue), allocated_(false), comments_(nullptr) {
    value_.uint_ = value;
  }

  // INLINED
  __forceinline Value(double value) : type_(realValue), allocated_(false), comments_(nullptr) {
    value_.real_ = value;
  }

  // INLINED
  __forceinline Value(bool value) : type_(booleanValue), allocated_(false), comments_(nullptr) {
    value_.bool_ = value;
  }

  // INLINED
  __forceinline Value(const std::string& value) : type_(stringValue), allocated_(true), comments_(nullptr) {
    value_.string_ = valueAllocator()->duplicateStringValue(value.c_str(), static_cast<unsigned int>(value.length()));
  }

  Value(const Value& other);
  ~Value();
  Value& operator=(const Value& other);
  std::string asString() const;
  int asInt() const;
  bool asBool() const;
  Value& operator[](unsigned int index);
  Value& operator[](const char* key);

  // INLINED
  __forceinline Value& operator[](const std::string& key) {
    return resolveReference(key.c_str(), false);
  }

  bool isArray() const;
  bool isObject() const;
  void swap(Value& other);
  void setComment(const std::string& comment, CommentPlacement placement);
};

static_assert(sizeof(Value) == 16, "");

}
