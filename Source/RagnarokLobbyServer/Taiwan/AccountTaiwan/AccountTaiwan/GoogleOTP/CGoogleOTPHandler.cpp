#include "CGoogleOTPHandler.h"
#include "RagnarokLobbyServer/Taiwan/AccountTaiwan/AccountTaiwan/CAccountConfig.h"
#include "RagnarokLobbyServer/common/NUtil.h"
#include "ThirdParty/jsoncpp/json/reader.h"

#include <stdio.h>
#include <string>

typedef void CURL;

enum CURLcode {
  CURLE_OK = 0,
};

enum CURLoption {
  CURLOPT_SSL_VERIFYPEER = 64,
  CURLOPT_SSL_VERIFYHOST = 81,
  CURLOPT_WRITEDATA = 10001,
  CURLOPT_URL = 10002,
  CURLOPT_WRITEFUNCTION = 20011,
};

extern "C" __declspec(dllimport) CURL* curl_easy_init();
extern "C" __declspec(dllimport) CURLcode curl_easy_setopt(CURL* curl, CURLoption option, ...);
extern "C" __declspec(dllimport) CURLcode curl_easy_perform(CURL* curl);
extern "C" __declspec(dllimport) void curl_easy_cleanup(CURL* curl);
extern "C" __declspec(dllimport) const char* curl_easy_strerror(CURLcode code);

size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp);

// OFFSET: 0x004107C3
// FUNCTION: fn_00589
CGoogleOTPHandler::CGoogleOTPHandler() {
}

// OFFSET: 0x004107CC
// FUNCTION: fn_00590
CGoogleOTPHandler::~CGoogleOTPHandler() {
}

// OFFSET: 0x00410832
// FUNCTION: fn_00593
std::tuple<bool, std::string, std::string, int> CGoogleOTPHandler::Verify(const std::string in_AccountID, const std::string in_OTPCode) {
  CURL* curl = curl_easy_init();
  if (curl != nullptr) {
    std::string response;
    char url[1024] = {};
    _snprintf_s(
        url, sizeof(url), _TRUNCATE, "%s?acc=%s&code=%s", CAccountConfig::m_cpSelf->GetGoogleOTPURL().c_str(), in_AccountID.c_str(), in_OTPCode.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    std::tuple<bool, std::string, std::string, int> result(
        false, "unknown",
        "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
        "taiwan\\accounttaiwan\\accounttaiwan\\googleotp\\cgoogleotphandler.cpp",
        75);
    CURLcode code = curl_easy_perform(curl);
    if (code != CURLE_OK) {
      result = std::tuple<bool, std::string, std::string, int>(
          false, curl_easy_strerror(code),
          "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
          "taiwan\\accounttaiwan\\accounttaiwan\\googleotp\\cgoogleotphandler.cpp",
          79);
    } else {
      Json::Value root;
      Json::Reader reader;
      if (reader.parse(response, root)) {
        bool success = root["Success"].asBool();
        std::string message = root["Message"].asString();
        int messageCode = root["MsgCode"].asInt();
        result = std::tuple<bool, std::string, std::string, int>(
            success, GetFormatString("%s(%d)", message.c_str(), messageCode),
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
            "taiwan\\accounttaiwan\\accounttaiwan\\googleotp\\cgoogleotphandler.cpp",
            92);
      } else {
        result = std::tuple<bool, std::string, std::string, int>(
            false, GetFormatString("jsonparse error %s", response.c_str()),
            "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
            "taiwan\\accounttaiwan\\accounttaiwan\\googleotp\\cgoogleotphandler.cpp",
            96);
      }
    }

    curl_easy_cleanup(curl);
    return result;
  }

  return std::tuple<bool, std::string, std::string, int>(
      false, "system fail",
      "f:\\taiwan\\20191129(illusion6_guild_ui_renewal_indoor)\\ragnaroklobbyserver\\"
      "taiwan\\accounttaiwan\\accounttaiwan\\googleotp\\cgoogleotphandler.cpp",
      109);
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
