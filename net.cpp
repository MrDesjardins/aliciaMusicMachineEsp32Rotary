#include "net.h"
#include "secrets.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

String gTracks[MAX_TRACKS];
int    gTrackCount = 0;
String gDevices[MAX_DEVICES];
int    gDeviceCount = 0;

const char* netSsid() {
  return WIFI_SSID;
}

bool netIsConnected() {
  return WiFi.status() == WL_CONNECTED;
}

bool netConnect(uint32_t timeoutMs) {
  if (netIsConnected()) return true;

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t start = millis();
  while (!netIsConnected() && (millis() - start) < timeoutMs) {
    delay(100);
  }
  if (netIsConnected()) {
    Serial.print("WiFi connected, IP: ");
    Serial.println(WiFi.localIP());
    return true;
  }
  Serial.println("WiFi connection failed");
  return false;
}

// Fetches a JSON array of strings ({"key":["a","b",...]}) into `out`.
static bool fetchStringArray(const String& url, const char* key,
                             String* out, int maxItems, int* outCount) {
  if (!netIsConnected()) return false;

  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(10000);
  if (!http.begin(url)) return false;

  int code = http.GET();
  if (code != 200) {
    Serial.printf("GET %s -> %d\n", url.c_str(), code);
    http.end();
    return false;
  }
  String payload = http.getString();
  http.end();

#if ARDUINOJSON_VERSION_MAJOR >= 7
  JsonDocument doc;
#else
  DynamicJsonDocument doc(32768);
#endif
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.print("JSON parse error: ");
    Serial.println(err.c_str());
    return false;
  }

  JsonArray arr = doc[key].as<JsonArray>();
  int n = 0;
  for (JsonVariant v : arr) {
    if (n >= maxItems) break;
    out[n++] = v.as<String>();
  }
  *outCount = n;
  Serial.printf("Fetched %d items from %s\n", n, url.c_str());
  return true;
}

bool netFetchTracks() {
  return fetchStringArray(String(SERVER_URL) + "/list", "tracks",
                          gTracks, MAX_TRACKS, &gTrackCount);
}

bool netFetchDevices() {
  return fetchStringArray(String(SERVER_URL) + "/listdevices", "devices",
                          gDevices, MAX_DEVICES, &gDeviceCount);
}

bool netSendPlay(const String& track, const String& device) {
  if (!netIsConnected()) return false;

  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(15000);
  if (!http.begin(String(SERVER_URL) + "/play")) return false;
  http.addHeader("Content-Type", "application/json");

  String payload = "{\"track\":\"" + track + "\"";
  if (device.length() > 0) {
    payload += ",\"device\":\"" + device + "\"";
  }
  payload += "}";

  int code = http.POST(payload);
  http.end();
  Serial.printf("POST /play %s -> %d\n", payload.c_str(), code);
  return code >= 200 && code < 300;
}
