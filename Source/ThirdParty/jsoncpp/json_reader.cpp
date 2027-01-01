#include "json/reader.h"

#include <cstdio>
#include <cstring>

// OFFSET: 0x004040D0
// FUNCTION: fn_03297
template <>
std::deque<Json::Value*>::~deque() noexcept {
  _Tidy();
}

namespace Json {

// INLINED
static __forceinline bool in(Reader::Char c, Reader::Char c1, Reader::Char c2, Reader::Char c3, Reader::Char c4) {
  return c == c1 || c == c2 || c == c3 || c == c4;
}

// INLINED
static __forceinline bool in(Reader::Char c, Reader::Char c1, Reader::Char c2, Reader::Char c3, Reader::Char c4, Reader::Char c5) {
  return c == c1 || c == c2 || c == c3 || c == c4 || c == c5;
}

// INLINED
static __forceinline bool containsNewLine(Reader::Location begin, Reader::Location end) {
  for (; begin < end; ++begin) {
    if (*begin == '\n' || *begin == '\r') {
      return true;
    }
  }
  return false;
}

// OFFSET: 0x00402E66
// FUNCTION: fn_00112
Reader::Reader() : features_(Features::all()) {
}

// OFFSET: 0x00402EB1
// FUNCTION: fn_00113
bool Reader::parse(const std::string& document, Value& root, bool collectComments) {
  document_ = document;
  const char* begin = document_.c_str();
  const char* end = begin + document_.length();
  return parse(begin, end, root, collectComments);
}

// OFFSET: 0x00402EE7
// FUNCTION: fn_00114
bool Reader::parse(const char* beginDoc, const char* endDoc, Value& root, bool collectComments) {
  if (!features_.allowComments_) {
    collectComments = false;
  }

  begin_ = beginDoc;
  end_ = endDoc;
  collectComments_ = collectComments;
  current_ = begin_;
  lastValueEnd_ = nullptr;
  lastValue_ = nullptr;
  commentsBefore_ = "";
  errors_.clear();
  while (!nodes_.empty()) {
    nodes_.pop_back();
  }
  nodes_.push_back(&root);

  bool successful = readValue();
  Token token;
  skipCommentTokens(token);
  if (collectComments_ && !commentsBefore_.empty()) {
    root.setComment(commentsBefore_, commentAfter);
  }
  if (features_.strictRoot_) {
    if (!root.isArray() && !root.isObject()) {
      token.type_ = tokenError;
      token.start_ = beginDoc;
      token.end_ = endDoc;
      addError("A valid JSON document must be either an array or an object value.", token);
      return false;
    }
  }
  return successful;
}

// OFFSET: 0x00402FFC
// FUNCTION: fn_00115
bool Reader::readValue() {
  Token token;
  skipCommentTokens(token);
  bool successful = true;

  if (collectComments_ && !commentsBefore_.empty()) {
    currentValue().setComment(commentsBefore_, commentBefore);
    commentsBefore_ = "";
  }

  switch (token.type_) {
  case tokenObjectBegin:
    successful = readObject(token);
    break;
  case tokenArrayBegin:
    successful = readArray(token);
    break;
  case tokenNumber:
    successful = decodeNumber(token);
    break;
  case tokenString:
    successful = decodeString(token);
    break;
  case tokenTrue:
    currentValue() = true;
    break;
  case tokenFalse:
    currentValue() = false;
    break;
  case tokenNull:
    currentValue() = Value();
    break;
  default:
    return addError("Syntax error: value, object or array expected.", token);
  }

  if (collectComments_) {
    lastValueEnd_ = current_;
    lastValue_ = &currentValue();
  }

  return successful;
}

// OFFSET: 0x00403167
// FUNCTION: fn_00116
void Reader::skipCommentTokens(Token& token) {
  if (features_.allowComments_) {
    do {
      readToken(token);
    } while (token.type_ == tokenComment);
  } else {
    readToken(token);
  }
}

// INLINED
__forceinline bool Reader::readString() {
  Char c = 0;
  while (current_ != end_) {
    c = getNextChar();
    if (c == '\\') {
      getNextChar();
    } else if (c == '"') {
      break;
    }
  }
  return c == '"';
}

// INLINED
__forceinline void Reader::readNumber() {
  while (current_ != end_) {
    if (!(*current_ >= '0' && *current_ <= '9') && !in(*current_, '.', 'e', 'E', '+', '-')) {
      break;
    }
    ++current_;
  }
}

// OFFSET: 0x00403194
// FUNCTION: fn_00117
bool Reader::readToken(Token& token) {
  skipSpaces();
  token.start_ = current_;
  Char c = getNextChar();
  bool ok = true;
  switch (c) {
  case '{':
    token.type_ = tokenObjectBegin;
    break;
  case '}':
    token.type_ = tokenObjectEnd;
    break;
  case '[':
    token.type_ = tokenArrayBegin;
    break;
  case ']':
    token.type_ = tokenArrayEnd;
    break;
  case '"':
    token.type_ = tokenString;
    ok = readString();
    break;
  case '/':
    token.type_ = tokenComment;
    ok = readComment();
    break;
  case '0':
  case '1':
  case '2':
  case '3':
  case '4':
  case '5':
  case '6':
  case '7':
  case '8':
  case '9':
  case '-':
    token.type_ = tokenNumber;
    readNumber();
    break;
  case 't':
    token.type_ = tokenTrue;
    ok = match("rue", 3);
    break;
  case 'f':
    token.type_ = tokenFalse;
    ok = match("alse", 4);
    break;
  case 'n':
    token.type_ = tokenNull;
    ok = match("ull", 3);
    break;
  case ',':
    token.type_ = tokenArraySeparator;
    break;
  case ':':
    token.type_ = tokenMemberSeparator;
    break;
  case 0:
    token.type_ = tokenEndOfStream;
    break;
  default:
    ok = false;
    break;
  }
  if (!ok) {
    token.type_ = tokenError;
  }
  token.end_ = current_;
  return true;
}

// OFFSET: 0x00403323
// FUNCTION: fn_00118
void Reader::skipSpaces() {
  while (current_ != end_) {
    Char c = *current_;
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      ++current_;
    } else {
      break;
    }
  }
}

// OFFSET: 0x0040334A
// FUNCTION: fn_00119
bool Reader::match(Location pattern, int patternLength) {
  if (end_ - current_ < patternLength) {
    return false;
  }
  int index = patternLength;
  while (index--) {
    if (current_[index] != pattern[index]) {
      return false;
    }
  }
  current_ += patternLength;
  return true;
}

// INLINED
__forceinline bool Reader::readCStyleComment() {
  while (current_ != end_) {
    Char c = getNextChar();
    if (c == '*' && *current_ == '/') {
      break;
    }
  }
  return getNextChar() == '/';
}

// INLINED
__forceinline bool Reader::readCppStyleComment() {
  while (current_ != end_) {
    Char c = getNextChar();
    if (c == '\r' || c == '\n') {
      break;
    }
  }
  return true;
}

// OFFSET: 0x00403396
// FUNCTION: fn_00120
bool Reader::readComment() {
  Location commentBegin = current_ - 1;
  Char c = getNextChar();
  bool successful = false;
  if (c == '*') {
    successful = readCStyleComment();
  } else if (c == '/') {
    successful = readCppStyleComment();
  }
  if (!successful) {
    return false;
  }

  if (collectComments_) {
    CommentPlacement placement = commentBefore;
    if (lastValueEnd_ && !containsNewLine(lastValueEnd_, commentBegin)) {
      if (c != '*' || !containsNewLine(commentBegin, current_)) {
        placement = commentAfterOnSameLine;
      }
    }

    addComment(commentBegin, current_, placement);
  }
  return true;
}

// OFFSET: 0x00403457
// FUNCTION: fn_00121
void Reader::addComment(Location begin, Location end, CommentPlacement placement) {
  if (placement == commentAfterOnSameLine) {
    lastValue_->setComment(std::string(begin, end), placement);
  } else {
    std::string& comments = commentsBefore_;
    if (!comments.empty()) {
      comments += "\n";
    }
    comments += std::string(begin, end);
  }
}

// OFFSET: 0x00403B17
// FUNCTION: fn_00126
bool Reader::decodeString(Token& token) {
  std::string decoded;
  if (!decodeString(token, decoded)) {
    return false;
  }
  currentValue() = decoded;
  return true;
}

// OFFSET: 0x00403BAD
// FUNCTION: fn_00127
bool Reader::decodeString(Token& token, std::string& decoded) {
  decoded.reserve(token.end_ - token.start_ - 2);
  Location current = token.start_ + 1;
  Location end = token.end_ - 1;
  while (current != end) {
    Char c = *current++;
    if (c == '"') {
      break;
    } else if (c == '\\') {
      if (current == end) {
        return addError("Empty escape sequence in string", token, current);
      }
      Char escape = *current++;
      switch (escape) {
      case '"':
        decoded += '"';
        break;
      case '/':
        decoded += '/';
        break;
      case '\\':
        decoded += '\\';
        break;
      case 'b':
        decoded += '\b';
        break;
      case 'f':
        decoded += '\f';
        break;
      case 'n':
        decoded += '\n';
        break;
      case 'r':
        decoded += '\r';
        break;
      case 't':
        decoded += '\t';
        break;
      case 'u': {
        unsigned int unicode;
        if (!decodeUnicodeCodePoint(token, current, end, unicode)) {
          return false;
        }
        decoded += codePointToUTF8(unicode);
      } break;
      default:
        return addError("Bad escape sequence in string", token, current);
      }
    } else {
      decoded += c;
    }
  }
  return true;
}

// OFFSET: 0x00403D3F
// FUNCTION: fn_00128
bool Reader::decodeUnicodeCodePoint(Token& token, Location& current, Location end, unsigned int& unicode) {
  if (!decodeUnicodeEscapeSequence(token, current, end, unicode)) {
    return false;
  }
  if (unicode >= 0xD800 && unicode <= 0xDBFF) {
    if (end - current < 6) {
      return addError("additional six characters expected to parse unicode surrogate pair.", token, current);
    }
    unsigned int surrogatePair;
    if (*(current++) == '\\' && *(current++) == 'u') {
      if (decodeUnicodeEscapeSequence(token, current, end, surrogatePair)) {
        unicode = 0x10000 + ((unicode & 0x3FF) << 10) + (surrogatePair & 0x3FF);
      } else {
        return false;
      }
    } else {
      return addError("expecting another \\u token to begin the second half of a unicode surrogate pair", token, current);
    }
  }
  return true;
}

// OFFSET: 0x00403E5D
// FUNCTION: fn_00129
bool Reader::decodeUnicodeEscapeSequence(Token& token, Location& current, Location end, unsigned int& unicode) {
  if (end - current < 4) {
    return addError("Bad unicode escape sequence in string: four digits expected.", token, current);
  }
  unicode = 0;
  for (int index = 0; index < 4; ++index) {
    Char c = *current++;
    unicode *= 16;
    if (c >= '0' && c <= '9') {
      unicode += c - '0';
    } else if (c >= 'a' && c <= 'f') {
      unicode += c - 'a' + 10;
    } else if (c >= 'A' && c <= 'F') {
      unicode += c - 'A' + 10;
    } else {
      return addError("Bad unicode escape sequence in string: hexadecimal digit expected.", token, current);
    }
  }
  return true;
}

// OFFSET: 0x00403F58
// FUNCTION: fn_00130
bool Reader::addError(const std::string& message, Token& token, Location extra) {
  ErrorInfo info;
  info.token_ = token;
  info.message_ = message;
  info.extra_ = extra;
  errors_.emplace_back(info);
  return false;
}

// INLINED
__forceinline bool Reader::addErrorAndRecover(const std::string& message, Token& token, TokenType skipUntilToken) {
  addError(message, token);
  return recoverFromError(skipUntilToken);
}

// OFFSET: 0x004034CE
// FUNCTION: fn_00122
bool Reader::readObject(Token&) {
  Token tokenName;
  std::string name;
  currentValue() = Value(objectValue);
  while (readToken(tokenName)) {
    bool initialTokenOk = true;
    while (tokenName.type_ == tokenComment && initialTokenOk) {
      initialTokenOk = readToken(tokenName);
    }
    if (!initialTokenOk) {
      break;
    }
    if (tokenName.type_ == tokenObjectEnd && name.empty()) {
      return true;
    }
    if (tokenName.type_ != tokenString) {
      break;
    }

    name = "";
    if (!decodeString(tokenName, name)) {
      return recoverFromError(tokenObjectEnd);
    }

    Token colon;
    if (!readToken(colon) || colon.type_ != tokenMemberSeparator) {
      return addErrorAndRecover("Missing ':' after object member name", colon, tokenObjectEnd);
    }
    Value& value = currentValue()[name];
    nodes_.push_back(&value);
    bool ok = readValue();
    nodes_.pop_back();
    if (!ok) {
      return recoverFromError(tokenObjectEnd);
    }

    Token comma;
    if (!readToken(comma) || (comma.type_ != tokenObjectEnd && comma.type_ != tokenArraySeparator && comma.type_ != tokenComment)) {
      return addErrorAndRecover("Missing ',' or '}' in object declaration", comma, tokenObjectEnd);
    }
    bool finalizeTokenOk = true;
    while (comma.type_ == tokenComment && finalizeTokenOk) {
      finalizeTokenOk = readToken(comma);
    }
    if (comma.type_ == tokenObjectEnd) {
      return true;
    }
  }
  return addErrorAndRecover("Missing '}' or object member name", tokenName, tokenObjectEnd);
}

// OFFSET: 0x00403716
// FUNCTION: fn_00123
bool Reader::readArray(Token&) {
  currentValue() = Value(arrayValue);
  skipSpaces();
  if (*current_ == ']') {
    Token endArray;
    readToken(endArray);
    return true;
  }
  int index = 0;
  while (true) {
    Value& value = currentValue()[index++];
    nodes_.push_back(&value);
    bool ok = readValue();
    nodes_.pop_back();
    if (!ok) {
      return recoverFromError(tokenArrayEnd);
    }

    Token token;
    ok = readToken(token);
    while (token.type_ == tokenComment && ok) {
      ok = readToken(token);
    }
    bool badTokenType = (token.type_ == tokenArraySeparator && token.type_ == tokenArrayEnd);
    if (!ok || badTokenType) {
      return addErrorAndRecover("Missing ',' or ']' in array declaration", token, tokenArrayEnd);
    }
    if (token.type_ == tokenArrayEnd) {
      break;
    }
  }
  return true;
}

// OFFSET: 0x0040381B
// FUNCTION: fn_00124
bool Reader::decodeNumber(Token& token) {
  bool isDouble = false;
  for (Location inspect = token.start_; inspect != token.end_; ++inspect) {
    isDouble = isDouble || in(*inspect, '.', 'e', 'E', '+') || (*inspect == '-' && inspect != token.start_);
  }
  if (isDouble) {
    return decodeDouble(token);
  }
  Location current = token.start_;
  bool isNegative = *current == '-';
  if (isNegative) {
    ++current;
  }
  unsigned int threshold = (isNegative ? unsigned(-Value::minInt) : Value::maxUInt) / 10;
  unsigned int value = 0;
  while (current < token.end_) {
    Char c = *current++;
    if (c < '0' || c > '9') {
      return addError("'" + std::string(token.start_, token.end_) + "' is not a number.", token);
    }
    if (value >= threshold) {
      return decodeDouble(token);
    }
    value = value * 10 + unsigned(c - '0');
  }
  if (isNegative) {
    currentValue() = -int(value);
  } else if (value <= unsigned(Value::maxInt)) {
    currentValue() = int(value);
  } else {
    currentValue() = value;
  }
  return true;
}

// OFFSET: 0x004039C0
// FUNCTION: fn_00125
bool Reader::decodeDouble(Token& token) {
  double value = 0;
  const int bufferSize = 32;
  int count;
  int length = int(token.end_ - token.start_);
  if (length <= bufferSize) {
    Char buffer[bufferSize];
    memcpy(buffer, token.start_, length);
    buffer[length] = 0;
    count = sscanf(buffer, "%lf", &value);
  } else {
    std::string buffer(token.start_, token.end_);
    count = sscanf(buffer.c_str(), "%lf", &value);
  }

  if (count != 1) {
    return addError("'" + std::string(token.start_, token.end_) + "' is not a number.", token);
  }
  currentValue() = value;
  return true;
}

// OFFSET: 0x00403FBD
// FUNCTION: fn_00132
bool Reader::recoverFromError(TokenType skipUntilToken) {
  int errorCount = int(errors_.size());
  Token skip;
  while (true) {
    if (!readToken(skip)) {
      errors_.resize(errorCount);
    }
    if (skip.type_ == skipUntilToken || skip.type_ == tokenEndOfStream) {
      break;
    }
  }
  errors_.resize(errorCount);
  return false;
}

// OFFSET: 0x00404003
// FUNCTION: fn_00133
Value& Reader::currentValue() {
  Nodes::iterator end = nodes_.end();
  const Nodes::const_iterator last = --end;
  return **last;
}

// OFFSET: 0x00404065
// FUNCTION: fn_00134
Reader::Char Reader::getNextChar() {
  if (current_ == end_) {
    return 0;
  }
  return *current_++;
}

}
