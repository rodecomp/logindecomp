#include "CGoogleOTPHandler.h"

#include <string>

// OFFSET: 0x004107C3
// FUNCTION: fn_00589
CGoogleOTPHandler::CGoogleOTPHandler() {
}

// OFFSET: 0x004107CC
// FUNCTION: fn_00590
CGoogleOTPHandler::~CGoogleOTPHandler() {
}

// OFFSET: 0x00410CCA
// FUNCTION: fn_00594
size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
  size_t realsize = 0;
  if (userp != nullptr) {
    realsize = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<const char*>(contents), realsize);
  }
  return realsize;
}
