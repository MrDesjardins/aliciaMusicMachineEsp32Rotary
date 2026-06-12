#pragma once
#include <Arduino.h>
#include "config.h"

// WiFi + HTTP client for the audiobook server.
// Server API:
//   GET  /list         -> {"tracks":["a.mp3", ...]}
//   GET  /listdevices  -> {"devices":["Living Room", ...]}
//   POST /play         -> {"track":"a.mp3","device":"Living Room"}

extern String gTracks[MAX_TRACKS];
extern int    gTrackCount;
extern String gDevices[MAX_DEVICES];
extern int    gDeviceCount;

const char* netSsid();
bool netConnect(uint32_t timeoutMs);
bool netIsConnected();
bool netFetchTracks();
bool netFetchDevices();
bool netSendPlay(const String& track, const String& device);
