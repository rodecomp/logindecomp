#pragma once

#include "features.h"
#include "value.h"

#include <deque>
#include <stack>
#include <string>

namespace Json {

std::string codePointToUTF8(unsigned int cp);

class Reader {
public:
  typedef char Char;
  typedef const Char* Location;

  Reader();

  bool parse(const std::string& document, Value& root, bool collectComments = true);
  bool parse(const char* beginDoc, const char* endDoc, Value& root, bool collectComments = true);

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

    // INLINED
    ErrorInfo() = default;

    // INLINED
    __forceinline ErrorInfo(const ErrorInfo& other) : token_(other.token_), message_(other.message_), extra_(other.extra_) {}
  };

  typedef std::deque<ErrorInfo> Errors;
  typedef std::deque<Value*> Nodes;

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
  /* 006E */ bool collectComments_;

  bool readToken(Token& token);
  void skipSpaces();
  bool match(Location pattern, int patternLength);
  bool readComment();
  bool readCStyleComment();
  bool readCppStyleComment();
  bool readString();
  void readNumber();
  bool readValue();
  bool readObject(Token& token);
  bool readArray(Token& token);
  bool decodeNumber(Token& token);
  bool decodeDouble(Token& token);
  bool decodeString(Token& token);
  bool decodeString(Token& token, std::string& decoded);
  bool decodeUnicodeCodePoint(Token& token, Location& current, Location end, unsigned int& unicode);
  bool decodeUnicodeEscapeSequence(Token& token, Location& current, Location end, unsigned int& unicode);
  bool addError(const std::string& message, Token& token, Location extra = nullptr);
  bool recoverFromError(TokenType skipUntilToken);
  bool addErrorAndRecover(const std::string& message, Token& token, TokenType skipUntilToken);
  Value& currentValue();
  Char getNextChar();
  void addComment(Location begin, Location end, CommentPlacement placement);
  void skipCommentTokens(Token& token);
};

static_assert(sizeof(Reader) == 0x70, "");

}
