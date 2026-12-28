// SPDX-FileCopyrightText: 2026 algo-giti
// SPDX-License-Identifier: GPL-3.0-or-later
#include "web.h"

#include <Arduino.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>

#include <atomic>

#include "learning.h"
#include "profiles.h"
#include "programmer.h"
#include "samples.h"
#include "settings.h"

namespace {

constexpr const char* HOSTNAME = "barobumper";  // -> barobumper.local
constexpr const char* AP_SSID = "BaroBumper";   // open hotspot, no password
constexpr const char* NVS_NS = "wlan";          // Preferences namespace
constexpr const char* SETUP_URL = "http://192.168.4.1/setup.html";
constexpr uint32_t STA_TIMEOUT_MS = 15000;
constexpr uint32_t RETRY_MS = 30000;      // reconnect attempt while home WLAN is lost
constexpr uint32_t HOTSPOT_RETRY_MS = 60000;  // hotspot: look for the home WLAN again
constexpr uint32_t SEND_PERIOD_MS = 50;   // ~20 packets/s
constexpr uint32_t MAX_PER_PACKET = 120;  // ~0.7 s at 170/s, normally ~9
constexpr uint32_t HEADER_LEN = 12;       // live packet header
constexpr int MAX_SCAN = 25;
constexpr uint32_t PING_MS = 1000;        // during a trial: is a page still connected?

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
DNSServer dns;

String savedSsid, savedPass;  // from NVS, empty = none stored
std::atomic<bool> apMode{false};
std::atomic<bool> staFailed{false};  // hotspot: attempt to reach the home WLAN failed
bool fsOk = false;

// Requests from the web server task, executed in the net task.
std::atomic<bool> scanRequested{false};
std::atomic<uint32_t> restartAt{0};

// Last scan result as JSON array, guarded by scanLock.
SemaphoreHandle_t scanLock;
String scanJson = "[]";
std::atomic<bool> scanRunning{false};

String jsonStr(const String& in) {
  String s = "\"";
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '"' || c == '\\') {
      s += '\\';
      s += c;
    } else if ((uint8_t)c < 0x20) {
      char buf[8];
      snprintf(buf, sizeof buf, "\\u%04x", c);
      s += buf;
    } else {
      s += c;
    }
  }
  return s + "\"";
}

String infoJson() {
  bool up = !apMode && WiFi.status() == WL_CONNECTED;
  String s = "{\"t\":\"info\",\"serial\":";
  s += g_serialOut.load() ? "true" : "false";
  s += ",\"net\":\"";
  s += apMode ? "AP" : "WLAN";
  s += "\",\"ssid\":" + jsonStr(apMode ? String(AP_SSID) : WiFi.SSID());
  s += ",\"saved\":" + jsonStr(savedSsid);
  s += ",\"rssi\":" + String(up ? WiFi.RSSI() : 0);
  s += ",\"ip\":\"" + (apMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString());
  s += "\",\"dropped\":" + String(g_samples.dropped()) + "}";
  return s;
}

const char* idText(profiles::Id id) { return id == profiles::Id::Learned ? "learned" : "own"; }

// Both sets of bumper settings with limits and defaults (single source: bumper.h).
// "learned" is null as long as nothing has been learned.
String cfgJson() {
  auto fields = [](const bumper::Config& c) {
    return "{\"thr\":" + String(c.thresholdPa) + ",\"hold\":" + String(c.holdMs) +
           ",\"track\":" + String(c.trackS) + "}";
  };
  const profiles::Profiles p = settings::all();
  return "{\"t\":\"cfg\",\"active\":\"" + String(idText(p.active)) + "\",\"own\":" + fields(p.own) +
         ",\"learned\":" + (p.hasLearned ? fields(p.learned) : String("null")) +
         ",\"min\":" + fields(bumper::CONFIG_MIN) + ",\"max\":" + fields(bumper::CONFIG_MAX) +
         ",\"def\":" + fields(bumper::DEFAULTS) + "}";
}

const char* phaseText(learn::Phase p) {
  using learn::Phase;
  switch (p) {
    case Phase::Idle: return "idle";
    case Phase::Rest: return "rest";
    case Phase::Wait: return "wait";
    case Phase::Press: return "press";
    case Phase::Done: return "done";
    case Phase::Restless: return "restless";
    case Phase::SensorFault: return "fault";
    case Phase::Timeout: return "timeout";
  }
  return "idle";
}

// Status of the learning. "peaks" has one entry [ms, Pa] per press wanted,
// Pa = 0: not recorded or deleted. "cur" is the press in progress.
String learnJson(const learn::Status& s) {
  auto peak = [](const learn::Peak& p) { return "[" + String(p.ms) + "," + String(p.pa) + "]"; };
  auto flag = [](bool b) { return b ? "true" : "false"; };
  String j = "{\"t\":\"learn\",\"phase\":\"" + String(phaseText(s.phase)) + "\",\"count\":" + String(s.count);
  j += ",\"slot\":" + String(s.slot) + ",\"again\":" + flag(s.again);
  j += ",\"failed\":\"" + String(phaseText(s.failed)) + "\"";
  j += ",\"since\":" + String(s.sinceMs) + ",\"zero\":" + String(s.zeroPa);
  j += ",\"noise\":" + String(s.noisePa) + ",\"floor\":" + String(s.floorPa);
  j += ",\"mean\":" + String(s.meanPa) + ",\"thr\":" + String(s.thresholdPa);
  j += ",\"lo\":" + String(s.minPa) + ",\"hi\":" + String(s.maxPa);
  j += ",\"usable\":" + String(flag(s.usable)) + ",\"sel\":" + String(s.selected);
  j += ",\"missed\":" + String(s.missed) + ",\"cur\":" + peak(s.current) + ",\"peaks\":[";
  for (int i = 0; i < s.count; i++) {
    if (i) j += ',';
    j += peak(s.peaks[i]);
  }
  j += "],\"restMs\":" + String(s.again ? learn::REST_AGAIN_MS : learn::REST_MS);
  j += ",\"waitMs\":" + String(learn::WAIT_MS) + ",\"noiseMax\":" + String(learn::NOISE_MAX_PA);
  j += ",\"thrMax\":" + String(bumper::CONFIG_MAX.thresholdPa) + "}";
  return j;
}

// Trial of a threshold that is not stored yet.
String trialJson(const trial::Status& s) {
  return "{\"t\":\"trial\",\"active\":" + String(s.active ? "true" : "false") +
         ",\"lost\":" + String(s.lost ? "true" : "false") + ",\"thr\":" + String(s.cfg.thresholdPa) +
         ",\"hold\":" + String(s.cfg.holdMs) + ",\"track\":" + String(s.cfg.trackS) +
         ",\"n\":" + String(s.triggers) + ",\"at\":" + String(s.triggerMs) + ",\"peak\":" + String(s.peakPa) + "}";
}

// ATtiny firmwares in this build.
String fwJson() {
  return "{\"t\":\"fw\",\"ver\":" + jsonStr(programmer::firmwareVersion()) +
         ",\"t85\":" + String(programmer::firmwareSize(isp::Chip::Tiny85)) +
         ",\"t45\":" + String(programmer::firmwareSize(isp::Chip::Tiny45)) + "}";
}

// Status of the programming socket.
String attinyJson(const programmer::Status& s) {
  using programmer::Job;
  static constexpr const char* STEPS[] = {"connect", "erase", "flash", "flashcheck",
                                          "eeprom", "eepromcheck", "fuses", "test"};
  static constexpr const char* ERRORS[] = {"", "supply", "nochip", "wrong", "verify", "outlow", "outhigh"};
  static constexpr const char* CHIPS[] = {"", "ATtiny85", "ATtiny45"};
  char sig[9];
  snprintf(sig, sizeof sig, "%02X %02X %02X", s.isp.signature[0], s.isp.signature[1], s.isp.signature[2]);
  String j = "{\"t\":\"attiny\",\"job\":\"";
  j += s.job == Job::Check ? "check" : s.job == Job::Program ? "program" : "";
  j += "\",\"busy\":" + String(s.busy ? "true" : "false");
  j += ",\"step\":\"" + String(STEPS[(int)s.isp.step]) + "\",\"pct\":" + String(s.isp.percent);
  j += ",\"err\":\"" + String(ERRORS[(int)s.isp.error]) + "\",\"chip\":\"" + CHIPS[(int)s.isp.chip];
  j += "\",\"sig\":\"" + String(sig) + "\",\"set\":\"" + idText(s.set) + "\",\"thr\":" + String(s.cfg.thresholdPa);
  j += ",\"hold\":" + String(s.cfg.holdMs) + ",\"track\":" + String(s.cfg.trackS) + "}";
  return j;
}

// ---------- NVS ----------

void loadCredentials() {
  Preferences p;
  p.begin(NVS_NS, true);
  savedSsid = p.getString("ssid", "");
  savedPass = p.getString("pass", "");
  p.end();
}

void storeCredentials(const String& ssid, const String& pass) {
  Preferences p;
  p.begin(NVS_NS, false);
  p.putString("ssid", ssid);
  p.putString("pass", pass);
  p.end();
}

void clearCredentials() {
  Preferences p;
  p.begin(NVS_NS, false);
  p.clear();
  p.end();
}

// ---------- WLAN scan ----------

// Builds the JSON list from a finished scan: hidden networks skipped,
// duplicates (several access points) merged, strongest first.
void storeScanResult(int n) {
  int idx[MAX_SCAN];
  int cnt = 0;
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    int dup = -1;
    for (int k = 0; k < cnt; k++)
      if (WiFi.SSID(idx[k]) == ssid) dup = k;
    if (dup >= 0) {
      if (WiFi.RSSI(i) > WiFi.RSSI(idx[dup])) idx[dup] = i;
    } else if (cnt < MAX_SCAN) {
      idx[cnt++] = i;
    }
  }
  for (int a = 1; a < cnt; a++)  // insertion sort by RSSI, descending
    for (int b = a; b > 0 && WiFi.RSSI(idx[b]) > WiFi.RSSI(idx[b - 1]); b--) std::swap(idx[b], idx[b - 1]);

  String s = "[";
  for (int k = 0; k < cnt; k++) {
    int i = idx[k];
    if (k) s += ',';
    s += "{\"s\":" + jsonStr(WiFi.SSID(i)) + ",\"r\":" + String(WiFi.RSSI(i)) + ",\"o\":";
    s += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true}" : "false}";
  }
  s += "]";
  WiFi.scanDelete();

  xSemaphoreTake(scanLock, portMAX_DELAY);
  scanJson = s;
  xSemaphoreGive(scanLock);
  Serial.printf("# Wi-Fi scan: %d networks\n", cnt);
}

void pollScan() {
  if (scanRequested.exchange(false) && !scanRunning) {
    if (WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING) scanRunning = true;
  }
  if (scanRunning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      storeScanResult(n);
      scanRunning = false;
    } else if (n == WIFI_SCAN_FAILED) {
      scanRunning = false;
    }
  }
}

// ---------- WLAN / hotspot ----------

bool connectHome() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // no modem sleep: lower latency for the live stream
  WiFi.begin(savedSsid.c_str(), savedPass.c_str());
  Serial.printf("# Wi-Fi: connecting to \"%s\" ...\n", savedSsid.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < STA_TIMEOUT_MS) {
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.setAutoReconnect(true);
    Serial.printf("# Wi-Fi: connected, IP %s\n", WiFi.localIP().toString().c_str());
    return true;
  }
  Serial.println("# Wi-Fi: no connection after 15 s, starting hotspot");
  WiFi.disconnect(true, true);
  return false;
}

void startHotspot() {
  apMode = true;
  // Attempts only from retryHome(), otherwise the radio keeps leaving the hotspot channel.
  WiFi.setAutoReconnect(false);
  WiFi.onEvent(
      [](arduino_event_id_t, arduino_event_info_t info) {
        // ASSOC_LEAVE = our own disconnect()
        if (info.wifi_sta_disconnected.reason != WIFI_REASON_ASSOC_LEAVE) staFailed = true;
      },
      ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  // Scan once before the hotspot is up (no disturbance for clients yet).
  WiFi.mode(WIFI_STA);
  storeScanResult(WiFi.scanNetworks(false));

  // AP+STA so the setup page can scan again later.
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID);  // no password = open
  WiFi.setSleep(false);
  // Every DNS name points to us -> phones detect a captive portal.
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.printf("# Hotspot: \"%s\" (open) active, IP %s, setup %s\n", AP_SSID,
                WiFi.softAPIP().toString().c_str(), SETUP_URL);
}

void connectWifi() {
  WiFi.persistent(false);  // credentials live in our own NVS namespace only
  WiFi.setHostname(HOSTNAME);
  loadCredentials();
  if (savedSsid.isEmpty()) {
    Serial.println("# Wi-Fi: no credentials stored");
  } else if (connectHome()) {
    return;
  }
  startHotspot();
}

void startMdns() {
  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("# mDNS: http://%s.local/\n", HOSTNAME);
  }
}

// Hotspot although a home WLAN is stored (router was off at start): try again
// every HOTSPOT_RETRY_MS, but only while nobody uses the hotspot, because an
// attempt disturbs it. Never blocks. Runs only in the net task.
void retryHome() {
  static uint32_t last = millis();  // end of the last attempt or of the last hotspot use
  static uint32_t startedAt = 0;
  static bool trying = false;
  if (!apMode || savedSsid.isEmpty()) return;
  uint32_t now = millis();

  if (WiFi.softAPgetStationNum() > 0) {
    if (trying) WiFi.disconnect();
    trying = false;
    last = now;
  } else if (!trying) {
    if (now - last < HOTSPOT_RETRY_MS || scanRunning) return;
    Serial.printf("# Wi-Fi: trying \"%s\" again\n", savedSsid.c_str());
    trying = true;
    startedAt = now;
    staFailed = false;
    WiFi.begin(savedSsid.c_str(), savedPass.c_str());
  } else if (WiFi.status() == WL_CONNECTED) {
    trying = false;
    dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.setAutoReconnect(true);
    apMode = false;
    Serial.printf("# Wi-Fi: connected, IP %s, hotspot off\n", WiFi.localIP().toString().c_str());
    MDNS.end();
    startMdns();
  } else if (staFailed || now - startedAt >= STA_TIMEOUT_MS) {
    WiFi.disconnect();
    trying = false;
    last = now;
  }
}

// Home WLAN lost: autoReconnect usually handles it; if it is still down,
// force a new attempt every RETRY_MS. Runs only in the net task.
void watchHome() {
  static uint32_t lostAt = 0, lastTry = 0;
  if (apMode) return;
  uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (lostAt) {
      Serial.printf("# Wi-Fi: connected again after %lu s, IP %s\n", (unsigned long)((now - lostAt) / 1000),
                    WiFi.localIP().toString().c_str());
      lostAt = 0;
    }
    return;
  }
  if (!lostAt) {
    lostAt = lastTry = now;
    Serial.println("# Wi-Fi: connection lost, trying again");
  } else if (now - lastTry >= RETRY_MS) {
    lastTry = now;
    Serial.println("# Wi-Fi: new connection attempt");
    WiFi.reconnect();
  }
}

// ---------- Web server ----------

void onWsEvent(AsyncWebSocket*, AsyncWebSocketClient* client, AwsEventType type, void* arg,
               uint8_t* data, size_t len) {
  using learning::Request;
  if (type == WS_EVT_CONNECT || type == WS_EVT_PONG) learning::request(Request::Contact);
  if (type == WS_EVT_CONNECT) {
    client->text(infoJson());
    client->text(cfgJson());
    client->text(learnJson(learning::status()));
    client->text(trialJson(learning::trialStatus()));
    client->text(fwJson());
    client->text(attinyJson(programmer::status()));
  } else if (type == WS_EVT_DATA) {
    auto* info = static_cast<AwsFrameInfo*>(arg);
    if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT) return;
    // Commands: "serial 0" / "serial 1"
    if (len == 8 && memcmp(data, "serial ", 7) == 0) {
      g_serialOut = (data[7] == '1');
      ws.textAll(infoJson());
    }
  }
}

// In hotspot mode every request for a foreign host name (connectivity checks
// of phones and laptops) is redirected to the setup page.
class CaptiveHandler : public AsyncWebHandler {
 public:
  bool canHandle(AsyncWebServerRequest* req) const override {
    if (!apMode) return false;
    const String& h = req->host();
    return h != WiFi.softAPIP().toString() && !h.startsWith(HOSTNAME);
  }
  void handleRequest(AsyncWebServerRequest* req) override { req->redirect(SETUP_URL); }
};

void restartSoon() { restartAt = millis() + 1500; }

// Form field, nullptr if it is missing.
const char* formText(AsyncWebServerRequest* req, const char* name) {
  return req->hasParam(name, true) ? req->getParam(name, true)->value().c_str() : nullptr;
}

// Message for the user in both languages
struct Text {
  const char *de, *en;
};
constexpr Text OK = {"ok", "ok"};

// The pages send their language, other requests carry the one of the browser.
// Everything but German gets English, as in data/i18n.js.
bool german(AsyncWebServerRequest* req) {
  return strncasecmp(req->header("Accept-Language").c_str(), "de", 2) == 0;
}

void sendText(AsyncWebServerRequest* req, int code, const char* text) {
  req->send(code, "text/plain; charset=utf-8", text);
}
void sendText(AsyncWebServerRequest* req, int code, const Text& text) {
  sendText(req, code, german(req) ? text.de : text.en);
}

constexpr Text NOT_LEARNED = {"Es wurde noch nichts gelernt, „Gelernt“ ist nicht wählbar.",
                              "Nothing has been learned yet, “Learned” cannot be selected."};

void logSet(const char* name, const bumper::Config& c) {
  Serial.printf("# %s: threshold %u Pa, hold time %u ms, tracking time %u s\n", name, c.thresholdPa, c.holdMs,
                c.trackS);
}

constexpr Text OUT_OF_RANGE = {"Wert außerhalb der Grenzen. Nichts gespeichert.", "Value out of range. Nothing saved."};
constexpr Text NOT_STORED = {"Speichern fehlgeschlagen, die Änderung gilt nur bis zum Neustart.",
                             "Saving failed, the change only lasts until the next restart."};

// Answers a change of the settings and tells all browsers about it.
void reply(AsyncWebServerRequest* req, profiles::Result r) {
  using profiles::Result;
  switch (r) {
    case Result::NotLearned: sendText(req, 409, NOT_LEARNED); return;
    case Result::Invalid: sendText(req, 400, OUT_OF_RANGE); return;
    case Result::Ok: sendText(req, 200, OK); break;
    case Result::NotStored:
      sendText(req, 500, NOT_STORED);
      Serial.println("# settings: saving failed");
      break;
  }
  const profiles::Profiles p = settings::all();
  logSet("custom values", p.own);
  if (p.hasLearned) logSet("learned values", p.learned);
  Serial.printf("# active: %s\n", p.active == profiles::Id::Learned ? "learned" : "custom");
  ws.textAll(cfgJson());
}

void setupApi() {
  using learning::Request;
  // Own set (form fields thr, hold, track)
  server.on("/api/settings", HTTP_POST, [](AsyncWebServerRequest* req) {
    bumper::Config c;
    char error[128];
    if (!profiles::parseConfig(formText(req, "thr"), formText(req, "hold"), formText(req, "track"), c, error,
                               sizeof error, german(req))) {
      sendText(req, 400, error);
      return;
    }
    reply(req, settings::saveOwn(c));
  });
  server.on("/api/defaults", HTTP_POST,
            [](AsyncWebServerRequest* req) { reply(req, settings::saveOwn(bumper::DEFAULTS)); });
  server.on("/api/copy", HTTP_POST,
            [](AsyncWebServerRequest* req) { reply(req, settings::copyLearnedToOwn()); });

  // Active set (form field set = own or learned)
  static constexpr Text CHOOSE = {"Bitte „Gelernt“ oder „Eigene“ wählen.", "Please select “Learned” or “Custom”."};
  server.on("/api/active", HTTP_POST, [](AsyncWebServerRequest* req) {
    profiles::Id id;
    if (!profiles::parseId(formText(req, "set"), id)) {
      sendText(req, 400, CHOOSE);
      return;
    }
    reply(req, settings::activate(id));
  });
  server.on("/api/zero", HTTP_POST, [](AsyncWebServerRequest* req) {
    g_zeroRequest = true;
    sendText(req, 200, OK);
  });

  // Learning and trial run in the measurement loop, nothing is stored before "apply".
  static constexpr Text BUSY = {"Gerade überlastet, bitte noch einmal versuchen.", "Busy right now, please try again."};
  static auto send = [](AsyncWebServerRequest* req, Request r, uint16_t arg = 0) {
    const bool ok = learning::request(r, arg);
    sendText(req, ok ? 200 : 503, ok ? OK : BUSY);
  };
  // Request with a number in a form field
  static auto sendNumber = [](AsyncWebServerRequest* req, Request r, const char* field, uint16_t min, uint16_t max,
                              uint16_t offset = 0) {
    uint16_t n;
    if (!profiles::parseNumber(formText(req, field), min, max, n)) {
      char error[64];
      snprintf(error, sizeof error,
               german(req) ? "Erlaubt sind ganze Zahlen von %u bis %u." : "Whole numbers from %u to %u are allowed.", min, max);
      sendText(req, 400, error);
      return;
    }
    send(req, r, (uint16_t)(n - offset));
  };
  static constexpr Text NO_THRESHOLD = {"Keine Schwelle vorhanden, bitte mindestens einen Druck auswählen.",
                                        "There is no threshold, please select at least one press."};
  static constexpr Text NOT_DONE = {"Das geht erst, wenn alle Drücke aufgenommen sind.",
                                    "This is only possible once all presses are recorded."};
  static constexpr Text CHANGED = {
      "Die Schwelle hat sich gerade geändert, bitte noch einmal prüfen. Nichts gespeichert.",
      "The threshold has just changed, please check it again. Nothing saved."};
  static auto isDone = [](AsyncWebServerRequest* req) {
    if (learning::status().phase == learn::Phase::Done) return true;
    sendText(req, 409, NOT_DONE);
    return false;
  };

  server.on("/api/learn/start", HTTP_POST, [](AsyncWebServerRequest* req) {
    sendNumber(req, Request::Start, "count", 1, learn::PRESSES_MAX);
  });
  server.on("/api/learn/cancel", HTTP_POST, [](AsyncWebServerRequest* req) { send(req, Request::Cancel); });
  // Form field thr in Pa, the learning limits it further
  server.on("/api/learn/threshold", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (isDone(req)) {
      sendNumber(req, Request::Threshold, "thr", bumper::CONFIG_MIN.thresholdPa, bumper::CONFIG_MAX.thresholdPa);
    }
  });
  // Single presses (form field press = 1..8)
  server.on("/api/learn/select", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (isDone(req)) sendNumber(req, Request::Select, "press", 1, learn::PRESSES_MAX, 1);
  });
  server.on("/api/learn/deselect", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (isDone(req)) sendNumber(req, Request::Deselect, "press", 1, learn::PRESSES_MAX, 1);
  });
  server.on("/api/learn/remove", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (isDone(req)) sendNumber(req, Request::Remove, "press", 1, learn::PRESSES_MAX, 1);
  });
  server.on("/api/learn/again", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (isDone(req)) sendNumber(req, Request::Again, "press", 1, learn::PRESSES_MAX, 1);
  });
  // Stores the threshold in the learned set and ends the trial. The active set
  // stays selected. Form field thr = the value the user saw.
  server.on("/api/learn/apply", HTTP_POST, [](AsyncWebServerRequest* req) {
    const learn::Status l = learning::status();
    uint16_t seen = 0;
    if (!l.usable) {
      sendText(req, 409, NO_THRESHOLD);
      return;
    }
    if (!profiles::parseNumber(formText(req, "thr"), 0, UINT16_MAX, seen) || seen != l.thresholdPa) {
      sendText(req, 409, CHANGED);
      return;
    }
    const profiles::Result r = settings::saveLearned(l.thresholdPa);
    if (r == profiles::Result::Ok) learning::request(Request::Cancel);
    reply(req, r);
  });

  server.on("/api/test/start", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (learning::status().usable) {
      send(req, Request::TestStart);
    } else {
      sendText(req, 409, NO_THRESHOLD);
    }
  });
  server.on("/api/test/stop", HTTP_POST, [](AsyncWebServerRequest* req) { send(req, Request::TestStop); });
  server.on("/api/test/reset", HTTP_POST, [](AsyncWebServerRequest* req) { send(req, Request::TestReset); });

  // ATtiny in the programming socket: only one job at a time.
  static constexpr Text RUNNING = {"Es läuft schon ein Vorgang.", "A job is already running."};
  static auto replyJob = [](AsyncWebServerRequest* req, bool started) {
    sendText(req, started ? 202 : 409, started ? OK : RUNNING);
  };
  server.on("/api/attiny/check", HTTP_POST,
            [](AsyncWebServerRequest* req) { replyJob(req, programmer::startCheck()); });
  // Writes the values of one set (form field set = own or learned) into the chip.
  server.on("/api/attiny/program", HTTP_POST, [](AsyncWebServerRequest* req) {
    profiles::Id id;
    if (!profiles::parseId(formText(req, "set"), id)) {
      sendText(req, 400, CHOOSE);
      return;
    }
    const profiles::Profiles p = settings::all();
    if (id == profiles::Id::Learned && !p.hasLearned) {
      sendText(req, 409, NOT_LEARNED);
      return;
    }
    replyJob(req, programmer::startProgram(id, p.set(id)));
  });

  // Scan result; the setup page polls while "running" is true.
  server.on("/api/scan", HTTP_GET, [](AsyncWebServerRequest* req) {
    xSemaphoreTake(scanLock, portMAX_DELAY);
    String s = "{\"running\":" + String(scanRunning || scanRequested ? "true" : "false") +
               ",\"saved\":" + jsonStr(savedSsid) + ",\"list\":" + scanJson + "}";
    xSemaphoreGive(scanLock);
    req->send(200, "application/json", s);
  });
  server.on("/api/scan", HTTP_POST, [](AsyncWebServerRequest* req) {
    scanRequested = true;
    req->send(202, "application/json", "{\"running\":true}");
  });

  // Store credentials (form fields ssid, pass) and restart.
  server.on("/api/wifi", HTTP_POST, [](AsyncWebServerRequest* req) {
    String ssid = req->hasParam("ssid", true) ? req->getParam("ssid", true)->value() : "";
    String pass = req->hasParam("pass", true) ? req->getParam("pass", true)->value() : "";
    if (ssid.isEmpty() || ssid.length() > 32) {
      sendText(req, 400, Text{"WLAN-Name fehlt oder ist länger als 32 Zeichen.",
                              "The Wi-Fi name is missing or longer than 32 characters."});
      return;
    }
    if (pass.length() > 63 || (pass.length() > 0 && pass.length() < 8)) {
      sendText(req, 400, Text{"Passwort muss leer sein oder 8 bis 63 Zeichen haben.",
                              "The password must be empty or have 8 to 63 characters."});
      return;
    }
    storeCredentials(ssid, pass);
    Serial.printf("# Wi-Fi: \"%s\" stored, restarting\n", ssid.c_str());
    sendText(req, 200, OK);
    restartSoon();
  });

  // Forget credentials and restart into the hotspot.
  server.on("/api/forget", HTTP_POST, [](AsyncWebServerRequest* req) {
    clearCredentials();
    Serial.println("# Wi-Fi: credentials deleted, restarting into the hotspot");
    sendText(req, 200, OK);
    restartSoon();
  });
}

void startServer() {
  fsOk = LittleFS.begin(false);
  if (!fsOk) Serial.println("# LittleFS missing: run 'pio run -t uploadfs'");

  server.addHandler(new CaptiveHandler());  // first, so it wins in hotspot mode
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  setupApi();

  if (fsOk) {
    server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html").setCacheControl("no-cache");
  }
  server.onNotFound([](AsyncWebServerRequest* req) {
    if (!fsOk) {
      sendText(req, 500, Text{"BaroBumper: Dateisystem fehlt. Mit 'pio run -t uploadfs' hochladen.",
                              "BaroBumper: file system missing. Upload it with 'pio run -t uploadfs'."});
    } else {
      req->send(404, "text/plain", "not found");
    }
  });
  server.begin();

  startMdns();
}

// Packet (binary, little endian):
//   u8 type = 2, u8 n, u16 rate, u8 state, u8 0, u16 threshold Pa, u32 zero Pa (0 = none),
//   then n x { u32 ms, u32 pa }. Sent with n = 0 too, so the state stays current.
void mainLoop() {
  static uint8_t pkt[HEADER_LEN + MAX_PER_PACKET * sizeof(Sample)];
  TickType_t last = xTaskGetTickCount();
  uint32_t lastInfo = millis();
  uint32_t learnSeq = 0;
  uint32_t trialSeq = 0;
  uint32_t lastPing = millis();
  uint32_t attinySeq = 0;

  for (;;) {
    vTaskDelayUntil(&last, pdMS_TO_TICKS(SEND_PERIOD_MS));

    if (apMode) dns.processNextRequest();
    retryHome();
    pollScan();
    watchHome();
    uint32_t r = restartAt.load();
    if (r && (int32_t)(millis() - r) >= 0 && !programmer::busy()) ESP.restart();

    // Always drain, even without clients, so the browser only sees fresh data.
    uint32_t n = 0;
    Sample s;
    while (n < MAX_PER_PACKET && g_samples.pop(s)) {
      memcpy(pkt + HEADER_LEN + n * sizeof(Sample), &s, sizeof(Sample));
      n++;
    }

    if (ws.count() > 0 && ws.availableForWriteAll()) {
      uint32_t rate = g_rate.load();
      uint16_t threshold = learning::config().thresholdPa;
      uint32_t zero = g_zeroPa.load();
      pkt[0] = 2;
      pkt[1] = (uint8_t)n;
      pkt[2] = rate & 0xFF;
      pkt[3] = (rate >> 8) & 0xFF;
      pkt[4] = g_state.load();
      pkt[5] = 0;
      memcpy(pkt + 6, &threshold, sizeof threshold);
      memcpy(pkt + 8, &zero, sizeof zero);
      ws.binaryAll(pkt, HEADER_LEN + n * sizeof(Sample));

      const learn::Status l = learning::status();
      if (l.seq != learnSeq) {
        learnSeq = l.seq;
        ws.textAll(learnJson(l));
      }
      const trial::Status t = learning::trialStatus();
      if (t.seq != trialSeq) {
        trialSeq = t.seq;
        ws.textAll(trialJson(t));
      }
      const programmer::Status a = programmer::status();
      if (a.seq != attinySeq) {
        attinySeq = a.seq;
        ws.textAll(attinyJson(a));
      }
    }

    // The browser answers by itself (WS_EVT_PONG), even with the page in the background.
    if (millis() - lastPing >= PING_MS) {
      lastPing = millis();
      static uint8_t payload[] = {'t'};
      if (learning::trialStatus().active) ws.pingAll(payload, sizeof payload);
    }

    if (millis() - lastInfo >= 2000) {  // status incl. network and drop counter
      lastInfo = millis();
      if (ws.count() > 0) ws.textAll(infoJson());
      ws.cleanupClients();
    }
  }
}

void netTask(void*) {
  connectWifi();
  startServer();
  mainLoop();
}

}  // namespace

namespace web {

void start() {
  scanLock = xSemaphoreCreateMutex();
  // Core 0 together with WiFi/lwIP/AsyncTCP; low priority.
  xTaskCreatePinnedToCore(netTask, "net", 6144, nullptr, 1, nullptr, 0);
}

}  // namespace web
