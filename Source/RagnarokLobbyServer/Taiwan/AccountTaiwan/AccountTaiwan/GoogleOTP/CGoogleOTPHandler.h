#pragma once

#include <string>
#include <tuple>

class CGoogleOTPHandler {
public:
  CGoogleOTPHandler();
  virtual ~CGoogleOTPHandler();

  std::tuple<bool, std::string, std::string, int> Verify(const std::string in_AccountID, const std::string in_OTPCode);
};

static_assert(sizeof(CGoogleOTPHandler) == 0x4, "");
