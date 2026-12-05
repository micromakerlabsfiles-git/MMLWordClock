#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <sys/time.h>
#include <time.h>

struct WifiEntry {
  String ssid;
  String password;
};

class NetworkManager {
public:
  static const int MAX_SAVED_WIFIS = 5;

  NetworkManager(const char *fallbackSsid = "",
                 const char *fallbackPassword = "",
                 const char *defaultMdnsHost = "wordclock");
  void setup();
  void update();

  // Wi-Fi management (multi-network + default fallback)
  void setWiFiCredentials(const String &newSsid, const String &newPassword);
  bool removeWiFiCredentials(const String &targetSsid);
  void clearWiFiCredentials();
  void setDefaultWiFi(const String &defSsid, const String &defPassword);
  void setMdnsHostname(const String &hostname);
  void reconnectNow(unsigned long delayMs = 0);

  void setWifiPowerTimers(unsigned long connectTimeoutMs,
                          unsigned long sleepDelayMs);
  void setTimezoneMode(bool autoTz, long manualOffsetSec);
  void setManualEpochTime(long long epochSec, bool hasOffset,
                          long offsetSec);
  void syncNow();
  void notifyWebActivity();
  void wakeWiFi();

  bool isConnected() const;
  bool isApActive() const;
  bool isWebReady() const;
  bool isTimeSynced() const;
  bool isTimezoneAuto() const;
  bool isWifiSleeping() const;
  bool isModemPowerSave() const;
  bool isWifiConnectTimedOut() const;
  bool isUsingDefaultWifi() const;
  unsigned long getWifiConnectTimeoutMs() const;
  unsigned long getWifiSleepDelayMs() const;
  long getGmtOffsetSec() const;
  String getSsid() const;
  String getApSsid() const;
  String getIpAddress() const;
  int getRssi() const;
  String getMdnsHostname() const;
  String getDefaultSsid() const;
  int getSavedWifiCount() const;
  String getSavedWifiSsid(int index) const;

  struct tm getLocalTimeStruct();

private:
  WifiEntry savedWifis[MAX_SAVED_WIFIS];
  int savedWifiCount;

  String fallbackDefaultSsid;
  String fallbackDefaultPassword;
  String defaultSsid;
  String defaultPassword;
  String mdnsHost;

  String activeSsid;
  bool usingDefaultWifi;

  long gmtOffset_sec;
  int daylightOffset_sec;
  bool tzAuto;
  bool timezoneSynced;
  bool wasConnected;
  bool wifiSleeping;
  bool wifiConnectTimedOut;
  unsigned long wifiAwakeSince;
  unsigned long wifiConnectedAt;
  unsigned long lastSyncTime;
  unsigned long lastNtpAttemptTime;
  unsigned long lastTzRetryTime;

  unsigned long wifiConnectTimeoutMs; // default 0 (0 = disabled)
  unsigned long wifiSleepDelayMs;     // default 0 (0 = Modem Sleep only; >0 = WIFI_OFF after idle)
  static const unsigned long syncInterval = 86400000;  // 24 hours
  static const unsigned long ntpRetryInterval = 30000; // 30 seconds
  static const unsigned long tzRetryInterval = 60000;  // 1 minute
  static const unsigned long webIdleModemSleepMs = 30000; // 30s idle -> modem sleep

  WifiEntry candidates[MAX_SAVED_WIFIS + 1];
  bool candidateIsDefault[MAX_SAVED_WIFIS + 1];
  int candidateCount;
  int candidateIndex;
  bool waitingForScan;
  bool connectingCycle;
  bool pendingReconnect;
  bool apActive;
  bool modemPowerSave;
  DNSServer dnsServer;
  unsigned long pendingReconnectAt;
  unsigned long candidateStartMs;
  unsigned long lastReconnectCycleMs;
  unsigned long lastWebActivityMs;

  void loadSettings();
  void saveWifiList();
  void connectWiFi();
  void startApFallback();
  void stopApFallback();
  void buildCandidatesFromScan(int found);
  void startCandidate(int idx);
  void advanceCandidate();
  bool isSavedSsid(const String &targetSsid) const;
  void startMdns();
  void sleepWiFi();
  void applyTimezoneOffset();
  bool fetchTimezoneFromIP();
  void syncTimeWithNTP();
  static String sanitizeHostname(const String &raw);
};

#endif
