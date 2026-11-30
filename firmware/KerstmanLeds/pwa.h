// "Zet op beginscherm" (PWA): manifest en app-iconen. De data staat (gzip) in web_pages.h,
// gemaakt door web/embed.py (iconen: tools/make_icons.py). Gebruikt de globale `server`,
// dus includen na `WebServer server(80);` en na web_pages.h.
#pragma once
#ifdef SIM_BUILD
static void pwaSetupWeb() {}                                   // simulatie: geen eigen webserver
#else
// web_pages.h is al door KerstmanLeds.ino ingevoegd

static void pwaSend(const char *type, const uint8_t *data, size_t len) {
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send_P(200, type, (const char *)data, len);
}

static void pwaSetupWeb() {
  server.on("/manifest.json", HTTP_GET, [] { pwaSend("application/manifest+json", PWA_MANIFEST, PWA_MANIFEST_LEN); });
  server.on("/icon-192.png", HTTP_GET, [] { pwaSend("image/png", PWA_ICON_192, PWA_ICON_192_LEN); });
  server.on("/apple-touch-icon.png", HTTP_GET, [] { pwaSend("image/png", PWA_ICON_192, PWA_ICON_192_LEN); });   // zelfde icoon
}
#endif
