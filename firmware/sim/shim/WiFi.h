// Simulatie: wifi bestaat niet; alles geeft "verbonden" met nepwaarden zodat de firmware rustig blijft.
#pragma once
#include <Arduino.h>

class IPAddress {
  uint8_t a[4];
 public:
  IPAddress(uint8_t p = 0, uint8_t q = 0, uint8_t r = 0, uint8_t s = 0) { a[0] = p; a[1] = q; a[2] = r; a[3] = s; }
  String toString() const { char b[16]; snprintf(b, sizeof(b), "%u.%u.%u.%u", a[0], a[1], a[2], a[3]); return String(b); }
  bool operator==(const IPAddress &o) const { return memcmp(a, o.a, 4) == 0; }
  bool operator!=(const IPAddress &o) const { return !(*this == o); }
};

typedef enum { WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL, WL_SCAN_COMPLETED, WL_CONNECTED, WL_CONNECT_FAILED,
               WL_CONNECTION_LOST, WL_DISCONNECTED } wl_status_t;
typedef enum { WIFI_OFF = 0, WIFI_STA, WIFI_AP, WIFI_AP_STA } wifi_mode_t;
#define WIFI_MODE_NULL WIFI_OFF
typedef enum { WIFI_POWER_19_5dBm = 78, WIFI_POWER_8_5dBm = 34 } wifi_power_t;
typedef enum {
  WIFI_AUTH_OPEN = 0, WIFI_AUTH_WEP, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA_WPA2_PSK,
  WIFI_AUTH_WPA2_ENTERPRISE, WIFI_AUTH_WPA3_PSK, WIFI_AUTH_WPA2_WPA3_PSK, WIFI_AUTH_MAX
} wifi_auth_mode_t;
typedef int wifi_err_reason_t;
typedef enum {
  ARDUINO_EVENT_WIFI_STA_CONNECTED, ARDUINO_EVENT_WIFI_STA_GOT_IP, ARDUINO_EVENT_WIFI_STA_DISCONNECTED,
  ARDUINO_EVENT_WIFI_AP_STACONNECTED, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED, ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED,
  ARDUINO_EVENT_MAX
} WiFiEvent_t;
typedef struct { struct { uint8_t reason; } wifi_sta_disconnected; } WiFiEventInfo_t;
typedef void (*WiFiEventCb)(WiFiEvent_t, WiFiEventInfo_t);

class SimWiFi {
 public:
  wl_status_t status() { return WL_CONNECTED; }
  void mode(wifi_mode_t) {}
  wifi_mode_t getMode() { return WIFI_STA; }
  void setHostname(const char *) {}
  void setSleep(bool) {}
  void setTxPower(wifi_power_t) {}
  int getTxPower() { return 78; }
  void setMinSecurity(wifi_auth_mode_t) {}
  void begin(const char *, const char * = nullptr) {}
  void disconnect(bool = false) {}
  void softAP(const char *, const char * = nullptr) {}
  void softAPdisconnect(bool = false) {}
  int softAPgetStationNum() { return 0; }
  IPAddress localIP() { return IPAddress(127, 0, 0, 1); }
  IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); }
  IPAddress gatewayIP() { return IPAddress(127, 0, 0, 1); }
  IPAddress subnetMask() { return IPAddress(255, 0, 0, 0); }
  IPAddress dnsIP() { return IPAddress(127, 0, 0, 1); }
  String macAddress() { return "00:00:00:00:00:00"; }
  String SSID(int = 0) { return "simulatie"; }
  int RSSI(int = 0) { return -50; }
  int channel(int = 0) { return 1; }
  wifi_auth_mode_t encryptionType(int) { return WIFI_AUTH_OPEN; }
  int scanNetworks() { return 0; }
  void scanDelete() {}
  void onEvent(WiFiEventCb) {}
  const char *disconnectReasonName(wifi_err_reason_t) { return "sim"; }
};
extern SimWiFi WiFi;
