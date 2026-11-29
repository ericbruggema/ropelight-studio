// Simulatie: geen DNS-server (captive portal)
#pragma once
#include <WiFi.h>
enum class DNSReplyCode { NoError = 0, ServerFailure = 2, NonExistentDomain = 3 };
class DNSServer {
 public:
  void setErrorReplyCode(DNSReplyCode) {}
  bool start(uint16_t, const char *, const IPAddress &) { return true; }
  void stop() {}
  void processNextRequest() {}
};
