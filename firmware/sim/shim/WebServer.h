// Simulatie: een WebServer zonder netwerk. De handlers van de firmware worden gewoon
// geregistreerd; sim_main.cpp (simRequest) voert een "verzoek" uit vanuit JavaScript en
// vangt het antwoord op. Zo werken alle bewerk-endpoints ook op een gesimuleerd ontwerp.
#pragma once
#include <Arduino.h>
#include <WiFi.h>

typedef enum { HTTP_ANY = 0, HTTP_GET, HTTP_HEAD, HTTP_POST, HTTP_PUT, HTTP_PATCH, HTTP_DELETE, HTTP_OPTIONS } HTTPMethod;
typedef enum { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED } HTTPUploadStatus;
typedef enum { BASIC_AUTH, DIGEST_AUTH } HTTPAuthMethod;
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)

struct HTTPUpload {
  HTTPUploadStatus status = UPLOAD_FILE_START;
  String filename, name, type;
  size_t totalSize = 0, currentSize = 0;
  uint8_t buf[16];
};

class SimClient {
 public:
  IPAddress remoteIP() { return IPAddress(127, 0, 0, 1); }
  IPAddress localIP() { return IPAddress(127, 0, 0, 1); }
};

class WebServer;
namespace Middleware { typedef std::function<bool(void)> Callback; }

class WebServer {
 public:
  typedef std::function<void(void)> THandlerFunction;
  typedef std::function<bool(WebServer &, Middleware::Callback)> TMiddleware;
  struct Route { String path; HTTPMethod method; THandlerFunction fn; };
  enum { MAX_ROUTES = 160, MAX_ARGS = 24 };
  Route routes[MAX_ROUTES];
  int nRoutes = 0;
  THandlerFunction notFound;
  TMiddleware middleware;

  // huidig verzoek
  HTTPMethod curMethod = HTTP_GET;
  String curUri;
  String argNames[MAX_ARGS], argVals[MAX_ARGS];
  int nArgs = 0;
  // antwoord
  int respCode = 0;
  String respType, respBody, respHeaders;
  HTTPUpload upl;
  SimClient cl;

  WebServer(int = 80) {}
  void on(const char *path, HTTPMethod m, THandlerFunction fn) {
    if (nRoutes < MAX_ROUTES) { routes[nRoutes].path = path; routes[nRoutes].method = m; routes[nRoutes].fn = fn; nRoutes++; }
  }
  void on(const char *path, THandlerFunction fn) { on(path, HTTP_ANY, fn); }
  void on(const char *path, HTTPMethod m, THandlerFunction fn, THandlerFunction) { on(path, m, fn); }
  void onNotFound(THandlerFunction fn) { notFound = fn; }
  WebServer &addMiddleware(TMiddleware mw) { middleware = mw; return *this; }
  void begin() {}
  void handleClient() {}
  void close() {}

  bool hasArg(const String &n) const { for (int k = 0; k < nArgs; k++) if (argNames[k] == n) return true; return false; }
  String arg(const String &n) const { for (int k = 0; k < nArgs; k++) if (argNames[k] == n) return argVals[k]; return String(); }
  String arg(int i) const { return i >= 0 && i < nArgs ? argVals[i] : String(); }
  String argName(int i) const { return i >= 0 && i < nArgs ? argNames[i] : String(); }
  int args() const { return nArgs; }
  HTTPMethod method() const { return curMethod; }
  String uri() const { return curUri; }
  String hostHeader() const { return "sim"; }
  String header(const String &) const { return String(); }
  bool hasHeader(const String &) const { return false; }
  SimClient &client() { return cl; }
  HTTPUpload &upload() { return upl; }
  bool authenticate(const char *, const char *) { return true; }
  void requestAuthentication(HTTPAuthMethod = BASIC_AUTH, const char * = nullptr, const String & = String()) {
    send(401, "text/plain", "inloggen nodig");
  }

  void sendHeader(const String &name, const String &value, bool = false) { respHeaders += name + ": " + value + "\n"; }
  void setContentLength(size_t) {}
  void send(int code, const char *type = "text/plain", const String &body = String()) {
    respCode = code; respType = type ? type : ""; respBody = body;
  }
  void send(int code, const String &type, const String &body) { send(code, type.c_str(), body); }
  void send(int code, const char *type, const char *body) { send(code, type, String(body)); }
  void send_P(int code, const char *type, const char *data, size_t len) { respCode = code; respType = type; respBody = String(data, len); }
  void send_P(int code, const char *type, const char *data) { send(code, type, data); }
  void sendContent(const String &s) { respBody += s; }
  void sendContent(const char *s, size_t n) { respBody.concat(s, n); }
  void sendContent(const char *s) { respBody += s; }
  void sendContent_P(const char *s, size_t n) { respBody.concat(s, n); }
};
