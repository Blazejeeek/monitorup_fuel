// MonitorUp - siec: Ethernet W5500, WiFi klient, Access Point, mDNS
#pragma once
#include <Arduino.h>

// 0.6.2: nazwa mDNS egzemplarza z końcówki MAC (jak SSID AP): monitorup-4acc -> http://monitorup-4acc.local
const char *netMdnsName();

extern bool ethStarted;
extern bool apOn;

bool ethHasIp();
bool wifiHasIp();
void netBegin();
void netLoop();                    // co 1 s
