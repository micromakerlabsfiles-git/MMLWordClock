#include "NetworkManager.h"
#include "SerialHelper.h"

#define NVS_NAMESPACE "worldclock"
#define AP_FALLBACK_SSID "WordClock"
#define AP_FALLBACK_PASS "12345678"

NetworkManager::NetworkManager(const char *fallbackSsid,
                               const char *fallbackPassword,
                               const char *defaultMdnsHost)
    : savedWifiCount(0), fallbackDefaultSsid(fallbackSsid ? fallbackSsid : ""),
      fallbackDefaultPassword(fallbackPassword ? fallbackPassword : ""),
      defaultSsid(fallbackDefaultSsid),
      defaultPassword(fallbackDefaultPassword),
      mdnsHost(sanitizeHostname(defaultMdnsHost ? defaultMdnsHost : "wordclock")),
      activeSsid(""), usingDefaultWifi(false), gmtOffset_sec(0),
      daylightOffset_sec(0), tzAuto(true), timezoneSynced(false),
      wasConnected(false), wifiSleeping(false), wifiConnectTimedOut(false),
      wifiAwakeSince(0), wifiConnectedAt(0), lastSyncTime(0),
      lastNtpAttemptTime(0), lastTzRetryTime(0),
      wifiConnectTimeoutMs(0), wifiSleepDelayMs(0), candidateCount(0),
      candidateIndex(0), waitingForScan(false), connectingCycle(false),
      pendingReconnect(false), apActive(false), modemPowerSave(false),
      pendingReconnectAt(0), candidateStartMs(0), lastReconnectCycleMs(0),
      lastWebActivityMs(0) {}

String NetworkManager::sanitizeHostname(const String &raw) {
  String out = "";
  for (unsigned int i = 0; i < raw.length(); i++) {
    char c = tolower(raw[i]);
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') {
      out += c;
    }
  }
  while (out.startsWith("-"))
    out.remove(0, 1);
  while (out.endsWith("-"))
    out.remove(out.length() - 1);
  if (out.length() == 0) {
    out = "wordclock";
  }
  if (out.length() > 32) {
    out = out.substring(0, 32);
  }
  return out;
}

void NetworkManager::loadSettings() {
  savedWifiCount = 0;
  for (int i = 0; i < MAX_SAVED_WIFIS; i++) {
    savedWifis[i].ssid = "";
    savedWifis[i].password = "";
  }

  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, true)) {
    int count = prefs.getInt("wifi_cnt", 0);
    if (count < 0)
      count = 0;
    if (count > MAX_SAVED_WIFIS)
      count = MAX_SAVED_WIFIS;

    for (int i = 0; i < count; i++) {
      String keyS = "w_s_" + String(i);
      String keyP = "w_p_" + String(i);
      String s = prefs.getString(keyS.c_str(), "");
      if (s.length() > 0) {
        savedWifis[savedWifiCount].ssid = s;
        savedWifis[savedWifiCount].password = prefs.getString(keyP.c_str(), "");
        savedWifiCount++;
      }
    }

    // Migrate legacy single Wi-Fi slot if present
    if (savedWifiCount == 0) {
      String legacySsid = prefs.getString("wifi_ssid", "");
      if (legacySsid.length() > 0) {
        savedWifis[0].ssid = legacySsid;
        savedWifis[0].password = prefs.getString("wifi_pass", "");
        savedWifiCount = 1;
      }
    }

    if (prefs.isKey("def_ssid")) {
      defaultSsid = prefs.getString("def_ssid", "");
      defaultPassword = prefs.getString("def_pass", "");
    } else {
      defaultSsid = fallbackDefaultSsid;
      defaultPassword = fallbackDefaultPassword;
    }

    mdnsHost = sanitizeHostname(prefs.getString("mdns_host", mdnsHost));
    tzAuto = prefs.getBool("tz_auto", true);
    gmtOffset_sec = prefs.getLong("gmt_offset", 0);
    wifiConnectTimeoutMs = prefs.getULong("wifi_to_ms", 0);
    wifiSleepDelayMs = prefs.getULong("wifi_slp_ms", 0);
    prefs.end();
  }
}

void NetworkManager::saveWifiList() {
  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putInt("wifi_cnt", savedWifiCount);
    for (int i = 0; i < MAX_SAVED_WIFIS; i++) {
      String keyS = "w_s_" + String(i);
      String keyP = "w_p_" + String(i);
      if (i < savedWifiCount) {
        prefs.putString(keyS.c_str(), savedWifis[i].ssid);
        prefs.putString(keyP.c_str(), savedWifis[i].password);
      } else {
        prefs.remove(keyS.c_str());
        prefs.remove(keyP.c_str());
      }
    }
    prefs.remove("wifi_ssid");
    prefs.remove("wifi_pass");
    prefs.end();
  }
}

bool NetworkManager::isSavedSsid(const String &targetSsid) const {
  for (int i = 0; i < savedWifiCount; i++) {
    if (savedWifis[i].ssid == targetSsid) {
      return true;
    }
  }
  return false;
}

void NetworkManager::startMdns() {
  MDNS.end();
  if (MDNS.begin(mdnsHost.c_str())) {
    MDNS.setInstanceName(mdnsHost);
    MDNS.addService("http", "tcp", 80);
    MDNS.enableArduino(3232, false);
    SERIAL_PRINT("mDNS started: http://");
    SERIAL_PRINT(mdnsHost);
    SERIAL_PRINTLN(".local");
  } else {
    SERIAL_PRINTLN("Failed to start mDNS responder");
  }
}

void NetworkManager::buildCandidatesFromScan(int found) {
  candidateCount = 0;
  bool addedSaved[MAX_SAVED_WIFIS];
  for (int i = 0; i < MAX_SAVED_WIFIS; i++) {
    addedSaved[i] = false;
  }

  // 1. Add saved networks visible in the scan, ordered by strongest RSSI
  if (found > 0 && savedWifiCount > 0) {
    int bestOrder[MAX_SAVED_WIFIS];
    int bestRssi[MAX_SAVED_WIFIS];
    int matchCount = 0;

    for (int i = 0; i < savedWifiCount; i++) {
      int topRssi = -999;
      for (int n = 0; n < found; n++) {
        if (WiFi.SSID(n) == savedWifis[i].ssid && WiFi.RSSI(n) > topRssi) {
          topRssi = WiFi.RSSI(n);
        }
      }
      if (topRssi > -999) {
        bestOrder[matchCount] = i;
        bestRssi[matchCount] = topRssi;
        matchCount++;
      }
    }

    for (int a = 0; a < matchCount; a++) {
      for (int b = a + 1; b < matchCount; b++) {
        if (bestRssi[b] > bestRssi[a]) {
          int tmpIdx = bestOrder[a];
          bestOrder[a] = bestOrder[b];
          bestOrder[b] = tmpIdx;
          int tmpR = bestRssi[a];
          bestRssi[a] = bestRssi[b];
          bestRssi[b] = tmpR;
        }
      }
    }

    for (int m = 0; m < matchCount; m++) {
      int idx = bestOrder[m];
      candidates[candidateCount] = savedWifis[idx];
      candidateIsDefault[candidateCount] = false;
      candidateCount++;
      addedSaved[idx] = true;
    }
  }

  // 2. Also include any saved networks missed by scan (e.g., hidden SSIDs)
  for (int i = 0; i < savedWifiCount; i++) {
    if (!addedSaved[i] && savedWifis[i].ssid.length() > 0) {
      candidates[candidateCount] = savedWifis[i];
      candidateIsDefault[candidateCount] = false;
      candidateCount++;
    }
  }

  // 3. Always append Default Wi-Fi fallback at the end if configured
  if (defaultSsid.length() > 0) {
    candidates[candidateCount].ssid = defaultSsid;
    candidates[candidateCount].password = defaultPassword;
    candidateIsDefault[candidateCount] = true;
    candidateCount++;
  }
}

void NetworkManager::startCandidate(int idx) {
  if (idx < 0 || idx >= candidateCount) {
    connectingCycle = false;
    lastReconnectCycleMs = millis();
    return;
  }
  candidateIndex = idx;
  candidateStartMs = millis();
  connectingCycle = true;
  usingDefaultWifi = candidateIsDefault[idx];
  activeSsid = candidates[idx].ssid;

  WiFi.disconnect(false);
  WiFi.begin(candidates[idx].ssid.c_str(), candidates[idx].password.c_str());

  SERIAL_PRINT(candidateIsDefault[idx] ? "Trying Default Wi-Fi: "
                                       : "Trying saved Wi-Fi: ");
  SERIAL_PRINTLN(candidates[idx].ssid);
}

void NetworkManager::advanceCandidate() {
  wl_status_t st = WiFi.status();
  SERIAL_PRINT("Could not connect to ");
  SERIAL_PRINT(candidates[candidateIndex].ssid);
  SERIAL_PRINT(" (status=");
  SERIAL_PRINT((int)st);
  SERIAL_PRINTLN(")");

  if (candidateIndex + 1 < candidateCount) {
    startCandidate(candidateIndex + 1);
  } else {
    connectingCycle = false;
    usingDefaultWifi = false;
    lastReconnectCycleMs = millis();
    if (!apActive && wifiConnectTimeoutMs == 0) {
      startApFallback();
    } else if (candidateCount > 0) {
      WiFi.begin(candidates[0].ssid.c_str(), candidates[0].password.c_str());
    }
    SERIAL_PRINTLN("All Wi-Fi candidates failed; phone hotspot & retry active.");
  }
}

void NetworkManager::startApFallback() {
  if (apActive) {
    return;
  }
  WiFi.setHostname(mdnsHost.c_str());
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.softAPsetHostname(mdnsHost.c_str());
  WiFi.softAP(AP_FALLBACK_SSID, AP_FALLBACK_PASS);
  dnsServer.start(53, "*", WiFi.softAPIP());
  apActive = true;
  startMdns();
  SERIAL_PRINT("Started Phone Control Hotspot: ");
  SERIAL_PRINT(AP_FALLBACK_SSID);
  SERIAL_PRINT(" @ http://");
  SERIAL_PRINTLN(WiFi.softAPIP().toString());
}

void NetworkManager::stopApFallback() {
  if (!apActive) {
    return;
  }
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apActive = false;
  SERIAL_PRINTLN("Stopped fallback hotspot (STA Wi-Fi connected).");
}

void NetworkManager::connectWiFi() {
  WiFi.persistent(false);
  pendingReconnect = false;
  wifiSleeping = false;
  wifiConnectTimedOut = false;
  wifiAwakeSince = millis();
  wifiConnectedAt = 0;
  activeSsid = "";
  usingDefaultWifi = false;
  waitingForScan = false;
  connectingCycle = false;
  candidateCount = 0;
  candidateIndex = 0;

  if (savedWifiCount == 0 && defaultSsid.length() == 0) {
    startApFallback();
    return;
  }

  WiFi.setHostname(mdnsHost.c_str());
  WiFi.mode(apActive ? WIFI_AP_STA : WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.setAutoReconnect(true);
  WiFi.disconnect(false);
  WiFi.scanDelete();

  // Start async scan so setup() and loop() never freeze USB Serial or LEDs
  int scanRes = WiFi.scanNetworks(true, false, false, 120);
  if (scanRes == WIFI_SCAN_RUNNING) {
    waitingForScan = true;
    candidateStartMs = millis();
    SERIAL_PRINTLN("Scanning nearby 2.4 GHz Wi-Fi networks...");
  } else {
    buildCandidatesFromScan(scanRes);
    WiFi.scanDelete();
    startCandidate(0);
  }
}

void NetworkManager::sleepWiFi() {
  if (wifiSleeping) {
    return;
  }
  pendingReconnect = false;
  waitingForScan = false;
  connectingCycle = false;
  stopApFallback();
  WiFi.scanDelete();
  MDNS.end();
  WiFi.disconnect(false);
  WiFi.mode(WIFI_OFF);
  wifiSleeping = true;
  wasConnected = false;
  SERIAL_PRINTLN("WiFi entered sleep mode (WIFI_OFF) to save power.");
}

void NetworkManager::setup() {
  loadSettings();
  applyTimezoneOffset();
  connectWiFi();
}

void NetworkManager::update() {
  unsigned long currentMillis = millis();

  if (apActive) {
    dnsServer.processNextRequest();
  }

  if (pendingReconnect && (long)(currentMillis - pendingReconnectAt) >= 0) {
    pendingReconnect = false;
    lastNtpAttemptTime = 0;
    connectWiFi();
    return;
  }

  if (wifiSleeping) {
    if (!wifiConnectTimedOut &&
        (currentMillis - lastSyncTime >= syncInterval)) {
      SERIAL_PRINTLN("Waking WiFi for scheduled 24h time sync...");
      connectWiFi();
    }
    return;
  }

  if (waitingForScan) {
    int scanStatus = WiFi.scanComplete();
    if (scanStatus == WIFI_SCAN_RUNNING) {
      if (currentMillis - candidateStartMs >= 5000) {
        buildCandidatesFromScan(0);
        WiFi.scanDelete();
        waitingForScan = false;
        startCandidate(0);
      }
      return;
    }
    buildCandidatesFromScan(scanStatus);
    WiFi.scanDelete();
    waitingForScan = false;
    startCandidate(0);
    return;
  }

  bool connected = isConnected();

  if (connected && !wasConnected) {
    wasConnected = true;
    connectingCycle = false;
    wifiConnectTimedOut = false;
    wifiConnectedAt = currentMillis;
    modemPowerSave = false;
    activeSsid = WiFi.SSID();
    usingDefaultWifi =
        (activeSsid == defaultSsid && defaultSsid.length() > 0 &&
         !isSavedSsid(activeSsid));
    stopApFallback();
    WiFi.setSleep(WIFI_PS_NONE); // Active for NTP & initial connection
    SERIAL_PRINT("Wi-Fi connected (");
    SERIAL_PRINT(activeSsid);
    SERIAL_PRINT("), IP: ");
    SERIAL_PRINTLN(WiFi.localIP().toString());
    startMdns();

    if (tzAuto) {
      fetchTimezoneFromIP();
    } else {
      timezoneSynced = true;
    }
    syncTimeWithNTP();
  } else if (!connected && wasConnected) {
    wasConnected = false;
    SERIAL_PRINTLN("Wi-Fi disconnected; scanning saved/default networks...");
    connectWiFi();
    return;
  }

  if (!connected) {
    if (connectingCycle && candidateCount > 0) {
      unsigned long elapsed = currentMillis - candidateStartMs;
      wl_status_t st = WiFi.status();
      bool hardFail =
          (elapsed >= 1500) &&
          (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL);
      if (hardFail || elapsed >= 6500) {
        advanceCandidate();
      }
    } else if ((savedWifiCount > 0 || defaultSsid.length() > 0) &&
               (!apActive || WiFi.softAPgetStationNum() == 0) &&
               (currentMillis - lastReconnectCycleMs >= 30000)) {
      connectWiFi();
      return;
    }

    if (apActive && wifiSleepDelayMs > 0 && isTimeSynced() &&
        WiFi.softAPgetStationNum() == 0) {
      unsigned long lastApActive =
          (lastWebActivityMs > wifiAwakeSince) ? lastWebActivityMs : wifiAwakeSince;
      if (currentMillis - lastApActive >= wifiSleepDelayMs) {
        sleepWiFi();
        return;
      }
    }

    if (wifiConnectTimeoutMs > 0 && !wifiConnectTimedOut &&
        (currentMillis - wifiAwakeSince >= wifiConnectTimeoutMs)) {
      wifiConnectTimedOut = true;
      SERIAL_PRINTLN(
          "WiFi connect timeout reached. Turning display off and sleeping WiFi.");
      sleepWiFi();
    }
    return;
  }

  if (tzAuto && !timezoneSynced &&
      (currentMillis - lastTzRetryTime >= tzRetryInterval)) {
    if (fetchTimezoneFromIP()) {
      applyTimezoneOffset();
      syncTimeWithNTP();
    }
  }

  if (!isTimeSynced() &&
      (currentMillis - lastNtpAttemptTime >= ntpRetryInterval)) {
    syncTimeWithNTP();
  }

  if (isTimeSynced() && (currentMillis - lastSyncTime >= syncInterval)) {
    if (tzAuto) {
      fetchTimezoneFromIP();
    }
    syncTimeWithNTP();
  }

  // Enter Wi-Fi Modem Sleep when webpage isn't actively being used, and wake
  // back to full speed automatically on the next browser request.
  unsigned long lastActive =
      (lastWebActivityMs > wifiConnectedAt) ? lastWebActivityMs : wifiConnectedAt;
  if (!modemPowerSave && isTimeSynced() &&
      (currentMillis - lastActive >= webIdleModemSleepMs)) {
    WiFi.setSleep(WIFI_PS_MIN_MODEM);
    modemPowerSave = true;
    SERIAL_PRINTLN("Webpage idle; Wi-Fi entered modem sleep (wakes on request).");
  }

  if (wifiSleepDelayMs > 0 && isTimeSynced() && wifiConnectedAt > 0 &&
      (currentMillis - lastActive >= wifiSleepDelayMs)) {
    sleepWiFi();
  }
}

void NetworkManager::setWiFiCredentials(const String &newSsid,
                                        const String &newPassword) {
  if (newSsid.length() == 0) {
    return;
  }

  // Update if SSID already exists, else prepend at slot 0 (most recent priority)
  int existingIdx = -1;
  for (int i = 0; i < savedWifiCount; i++) {
    if (savedWifis[i].ssid == newSsid) {
      existingIdx = i;
      break;
    }
  }

  if (existingIdx >= 0) {
    for (int i = existingIdx; i > 0; i--) {
      savedWifis[i] = savedWifis[i - 1];
    }
    savedWifis[0].ssid = newSsid;
    savedWifis[0].password = newPassword;
  } else {
    int limit = (savedWifiCount < MAX_SAVED_WIFIS) ? savedWifiCount
                                                   : (MAX_SAVED_WIFIS - 1);
    for (int i = limit; i > 0; i--) {
      savedWifis[i] = savedWifis[i - 1];
    }
    savedWifis[0].ssid = newSsid;
    savedWifis[0].password = newPassword;
    if (savedWifiCount < MAX_SAVED_WIFIS) {
      savedWifiCount++;
    }
  }

  saveWifiList();
  loadSettings();

  timezoneSynced = !tzAuto;
  wasConnected = false;
  lastNtpAttemptTime = 0;
  reconnectNow(isConnected() ? 150 : 0);
}

bool NetworkManager::removeWiFiCredentials(const String &targetSsid) {
  int idx = -1;
  for (int i = 0; i < savedWifiCount; i++) {
    if (savedWifis[i].ssid == targetSsid) {
      idx = i;
      break;
    }
  }
  if (idx == -1) {
    return false;
  }

  for (int i = idx; i < savedWifiCount - 1; i++) {
    savedWifis[i] = savedWifis[i + 1];
  }
  savedWifiCount--;
  savedWifis[savedWifiCount].ssid = "";
  savedWifis[savedWifiCount].password = "";

  saveWifiList();
  SERIAL_PRINT("Removed saved Wi-Fi: ");
  SERIAL_PRINTLN(targetSsid);

  if (activeSsid == targetSsid) {
    reconnectNow(isConnected() ? 150 : 0);
  }
  return true;
}

void NetworkManager::clearWiFiCredentials() {
  savedWifiCount = 0;
  saveWifiList();
  SERIAL_PRINTLN("Cleared saved Wi-Fi list from NVS.");
  reconnectNow(isConnected() ? 150 : 0);
}

void NetworkManager::setDefaultWiFi(const String &defSsid,
                                    const String &defPassword) {
  defaultSsid = defSsid;
  defaultPassword = defPassword;

  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putString("def_ssid", defaultSsid);
    prefs.putString("def_pass", defaultPassword);
    prefs.end();
  }

  SERIAL_PRINT("Updated default fallback Wi-Fi: ");
  SERIAL_PRINTLN(defaultSsid);

  if (!isConnected()) {
    reconnectNow(0);
  }
}

void NetworkManager::setMdnsHostname(const String &hostname) {
  mdnsHost = sanitizeHostname(hostname);
  WiFi.setHostname(mdnsHost.c_str());

  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putString("mdns_host", mdnsHost);
    prefs.end();
  }

  if (isConnected()) {
    startMdns();
  }
}

void NetworkManager::reconnectNow(unsigned long delayMs) {
  if (delayMs > 0) {
    pendingReconnect = true;
    pendingReconnectAt = millis() + delayMs;
    return;
  }
  lastNtpAttemptTime = 0;
  connectWiFi();
}

void NetworkManager::setWifiPowerTimers(unsigned long connectTimeoutMs,
                                        unsigned long sleepDelayMs) {
  if (connectTimeoutMs > 0 && connectTimeoutMs < 10000) {
    connectTimeoutMs = 10000;
  }
  if (sleepDelayMs > 0 && sleepDelayMs < 10000) {
    sleepDelayMs = 10000;
  }

  wifiConnectTimeoutMs = connectTimeoutMs;
  wifiSleepDelayMs = sleepDelayMs;

  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putULong("wifi_to_ms", wifiConnectTimeoutMs);
    prefs.putULong("wifi_slp_ms", wifiSleepDelayMs);
    prefs.end();
  }

  if (wifiSleepDelayMs == 0 && wifiSleeping && !wifiConnectTimedOut) {
    connectWiFi();
  }

  SERIAL_PRINT("Updated Wi-Fi timers (connectTimeoutMs=");
  SERIAL_PRINT(wifiConnectTimeoutMs);
  SERIAL_PRINT(", sleepDelayMs=");
  SERIAL_PRINT(wifiSleepDelayMs);
  SERIAL_PRINTLN(")");
}

void NetworkManager::applyTimezoneOffset() {
  long absSec = gmtOffset_sec >= 0 ? gmtOffset_sec : -gmtOffset_sec;
  int hours = absSec / 3600;
  int mins = (absSec % 3600) / 60;
  char tzStr[24];
  char sign = (gmtOffset_sec >= 0) ? '-' : '+';
  snprintf(tzStr, sizeof(tzStr), "UTC%c%d:%02d", sign, hours, mins);
  setenv("TZ", tzStr, 1);
  tzset();
}

void NetworkManager::setTimezoneMode(bool autoTz, long manualOffsetSec) {
  tzAuto = autoTz;
  if (!tzAuto) {
    gmtOffset_sec = manualOffsetSec;
    daylightOffset_sec = 0;
    timezoneSynced = true;
  } else {
    timezoneSynced = false;
  }

  Preferences prefs;
  if (prefs.begin(NVS_NAMESPACE, false)) {
    prefs.putBool("tz_auto", tzAuto);
    prefs.putLong("gmt_offset", gmtOffset_sec);
    prefs.end();
  }

  applyTimezoneOffset();

  if (tzAuto) {
    if (wifiSleeping) {
      connectWiFi();
    }
    if (isConnected()) {
      fetchTimezoneFromIP();
      syncTimeWithNTP();
    }
  } else if (isConnected() && !isTimeSynced()) {
    syncTimeWithNTP();
  }
}

void NetworkManager::setManualEpochTime(long long epochSec, bool hasOffset,
                                        long offsetSec) {
  if (epochSec > 1700000000LL) {
    struct timeval tv;
    tv.tv_sec = (time_t)epochSec;
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);
    lastSyncTime = millis();
  }
  if (hasOffset) {
    tzAuto = false;
    gmtOffset_sec = offsetSec;
    daylightOffset_sec = 0;
    timezoneSynced = true;
    Preferences prefs;
    if (prefs.begin(NVS_NAMESPACE, false)) {
      prefs.putBool("tz_auto", tzAuto);
      prefs.putLong("gmt_offset", gmtOffset_sec);
      prefs.end();
    }
    applyTimezoneOffset();
  }
  SERIAL_PRINT("Synced clock manually from browser/phone (epoch=");
  SERIAL_PRINT((long)epochSec);
  SERIAL_PRINTLN(")");
}

void NetworkManager::syncNow() {
  if (wifiSleeping) {
    connectWiFi();
  }
  if (!isConnected()) {
    SERIAL_PRINTLN("Sync skipped: WiFi not connected");
    return;
  }
  if (tzAuto) {
    fetchTimezoneFromIP();
  }
  syncTimeWithNTP();
}

void NetworkManager::notifyWebActivity() {
  lastWebActivityMs = millis();
  if (wifiSleeping) {
    connectWiFi();
    return;
  }
  if (modemPowerSave && isConnected()) {
    WiFi.setSleep(WIFI_PS_NONE);
    modemPowerSave = false;
    SERIAL_PRINTLN("Webpage active; Wi-Fi woke from modem sleep.");
  }
}

void NetworkManager::wakeWiFi() {
  lastWebActivityMs = millis();
  if (wifiSleeping) {
    wifiConnectTimedOut = false;
    connectWiFi();
  } else if (modemPowerSave && isConnected()) {
    WiFi.setSleep(WIFI_PS_NONE);
    modemPowerSave = false;
  }
}

bool NetworkManager::isConnected() const {
  return !wifiSleeping && WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::isApActive() const { return apActive; }

bool NetworkManager::isWebReady() const {
  return !wifiSleeping && (WiFi.status() == WL_CONNECTED || apActive);
}

bool NetworkManager::isTimeSynced() const { return time(nullptr) > 1700000000; }

bool NetworkManager::isTimezoneAuto() const { return tzAuto; }

bool NetworkManager::isWifiSleeping() const { return wifiSleeping; }

bool NetworkManager::isModemPowerSave() const { return modemPowerSave; }

bool NetworkManager::isWifiConnectTimedOut() const {
  return wifiConnectTimedOut;
}

bool NetworkManager::isUsingDefaultWifi() const { return usingDefaultWifi; }

unsigned long NetworkManager::getWifiConnectTimeoutMs() const {
  return wifiConnectTimeoutMs;
}

unsigned long NetworkManager::getWifiSleepDelayMs() const {
  return wifiSleepDelayMs;
}

long NetworkManager::getGmtOffsetSec() const { return gmtOffset_sec; }

String NetworkManager::getSsid() const {
  if (isConnected() && activeSsid.length() > 0) {
    return activeSsid;
  }
  if (apActive) {
    return AP_FALLBACK_SSID;
  }
  if (savedWifiCount > 0) {
    return savedWifis[0].ssid;
  }
  return defaultSsid;
}

String NetworkManager::getApSsid() const { return AP_FALLBACK_SSID; }

String NetworkManager::getIpAddress() const {
  if (isConnected()) {
    return WiFi.localIP().toString();
  }
  if (apActive) {
    return WiFi.softAPIP().toString();
  }
  return "0.0.0.0";
}

int NetworkManager::getRssi() const {
  if (isConnected()) {
    return WiFi.RSSI();
  }
  return 0;
}

String NetworkManager::getMdnsHostname() const { return mdnsHost; }

String NetworkManager::getDefaultSsid() const { return defaultSsid; }

int NetworkManager::getSavedWifiCount() const { return savedWifiCount; }

String NetworkManager::getSavedWifiSsid(int index) const {
  if (index >= 0 && index < savedWifiCount) {
    return savedWifis[index].ssid;
  }
  return "";
}

bool NetworkManager::fetchTimezoneFromIP() {
  lastTzRetryTime = millis();

  if (!isConnected()) {
    SERIAL_PRINTLN("Cannot fetch timezone: WiFi not connected");
    return false;
  }

  HTTPClient http;
  http.setTimeout(5000);
  http.begin("http://ip-api.com/json/?fields=status,message,timezone,offset");

  int httpResponseCode = http.GET();
  if (httpResponseCode != HTTP_CODE_OK) {
    SERIAL_PRINT("Timezone lookup failed, HTTP code: ");
    SERIAL_PRINTLN(httpResponseCode);
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  if (payload.indexOf("\"status\":\"success\"") == -1) {
    SERIAL_PRINT("Timezone API error: ");
    SERIAL_PRINTLN(payload);
    return false;
  }

  int offsetKeyIdx = payload.indexOf("\"offset\":");
  if (offsetKeyIdx == -1) {
    SERIAL_PRINTLN("Timezone offset missing in API response");
    return false;
  }

  const char *ptr = payload.c_str() + offsetKeyIdx + 9;
  while (*ptr == ' ' || *ptr == '\t') {
    ptr++;
  }

  char *endPtr = nullptr;
  long parsedOffset = strtol(ptr, &endPtr, 10);
  if (endPtr == ptr || parsedOffset < -43200 || parsedOffset > 50400) {
    SERIAL_PRINTLN("Invalid timezone offset in API response");
    return false;
  }

  gmtOffset_sec = parsedOffset;
  daylightOffset_sec = 0;
  timezoneSynced = true;

  SERIAL_PRINT("Detected IP timezone offset (sec): ");
  SERIAL_PRINTLN(gmtOffset_sec);
  return true;
}

void NetworkManager::syncTimeWithNTP() {
  lastNtpAttemptTime = millis();
  configTime(gmtOffset_sec, 0, "pool.ntp.org", "time.google.com",
             "time.cloudflare.com");

  struct tm timeinfo;
  unsigned long waitStart = millis();
  bool synced = false;
  while (millis() - waitStart < 1500) {
    if (getLocalTime(&timeinfo, 50) && isTimeSynced()) {
      synced = true;
      break;
    }
    delay(25);
  }

  applyTimezoneOffset();

  if (!synced) {
    SERIAL_PRINTLN("Waiting for NTP time sync...");
  } else {
    lastSyncTime = millis();
    SERIAL_PRINTLN("NTP time synchronized");
  }
}

struct tm NetworkManager::getLocalTimeStruct() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    return timeinfo;
  }
  memset(&timeinfo, 0, sizeof(struct tm));
  return timeinfo;
}
