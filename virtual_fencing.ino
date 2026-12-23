#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <addons/RTDBHelper.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

// ─────────────────────────────────────────
// CONFIG
// ─────────────────────────────────────────
// Copy secrets.example.h to secrets.h and put your credentials there.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID      "WIFI SSID"
#define WIFI_PASSWORD  "WIFI PASSWORD"
#define API_KEY        "FIREBASE API_KEY"
#define DATABASE_URL   "FIREBASE DATABASE_URL"
#endif

#define COW_ID   "cow001"
#define COW_NAME "Bella"
#define COW_TAG  "#001"

// ─────────────────────────────────────────
// PINS
// ─────────────────────────────────────────
#define GPS_RX_PIN  26
#define GPS_TX_PIN  27
#define BUZZER_PIN  25
#define MOTOR_PIN   32
#define GPS_BAUD    9600

// ─────────────────────────────────────────
// TIMINGS
// ─────────────────────────────────────────
#define GPS_PUSH_MS      3000
#define SETTINGS_LOAD_MS 10000
#define FENCE_REFRESH_MS 60000
#define WIFI_RETRY_MS    30000
#define SIGNUP_RETRY_MS  30000
#define MAX_BEEP_GAP_S   60
#define GPS_STALE_MS     5000

// Speed thresholds for the activity label (km/h)
#define RUNNING_KMPH     3.0
#define MOVING_KMPH      0.5

// ─────────────────────────────────────────
// FIREBASE
// ─────────────────────────────────────────
FirebaseData   fbData;
FirebaseAuth   fbAuth;
FirebaseConfig fbConfig;

// ─────────────────────────────────────────
// GPS
// ─────────────────────────────────────────
TinyGPSPlus    gps;
HardwareSerial gpsSerial(2);

// ─────────────────────────────────────────
// STATE
// ─────────────────────────────────────────
unsigned long lastGPSPush      = 0;
unsigned long lastSettingsLoad = 0;
unsigned long lastFenceLoad    = 0;
unsigned long lastWiFiRetry    = 0;
unsigned long lastSignUp       = 0;
unsigned long beepTimer        = 0;

bool   firebaseReady = false;
bool   signedUp      = false;
bool   cowOutside    = false;
bool   beepPhase     = false;
bool   gpsFixed      = false;
double lastLat       = 0;
double lastLng       = 0;
String lastStatus    = "";
String lastZoneKey   = "";

unsigned long beepOnMs  = 500;
unsigned long beepOffMs = 3000;

// ─────────────────────────────────────────
// FIREBASE PATHS
// ─────────────────────────────────────────
String cowPath      = "/cows/" + String(COW_ID);
String settingsPath = "/settings";
String zonesPath    = "/zones";

// ─────────────────────────────────────────
// POLYGON FENCE
// ─────────────────────────────────────────
#define MAX_FENCE_POINTS 20
double fenceLat[MAX_FENCE_POINTS];
double fenceLng[MAX_FENCE_POINTS];
int    fencePointCount = 0;
bool   fenceLoaded     = false;

// ─────────────────────────────────────────
// FORWARD DECLARATIONS
// ─────────────────────────────────────────
void stopAll();
void connectWiFi();
void signUpFirebase();
void loadSettings();
void loadFence();
void initCow();
void feedGPS();
void pushGPS();
void runBeepPattern();
void setCowBreached();
void setCowSafe();

// ─────────────────────────────────────────
// FIREBASE TOKEN CALLBACK
// ─────────────────────────────────────────
void tokenCB(TokenInfo info) {
  if (info.status == token_status_ready) {
    firebaseReady = true;
    Serial.println("\n[FB] Ready");
  } else if (info.status == token_status_error) {
    Serial.printf("\n[FB] Token error: %s\n", info.error.message.c_str());
  }
}

// ─────────────────────────────────────────
// SETUP
// ─────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n============================");
  Serial.println("  VirtualFence Starting");
  Serial.println("============================");

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MOTOR_PIN,  OUTPUT);
  stopAll();

  gpsSerial.setRxBufferSize(1024);  // must be set before begin()
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("[GPS] UART2 started");

  connectWiFi();

  fbConfig.api_key               = API_KEY;
  fbConfig.database_url          = DATABASE_URL;
  fbConfig.token_status_callback = tokenCB;
  Firebase.begin(&fbConfig, &fbAuth);
  Firebase.reconnectWiFi(true);
  signUpFirebase();

  unsigned long t = millis();
  while (!firebaseReady && millis() - t < 10000) {
    delay(300); Serial.print(".");
  }
  Serial.println();

  if (firebaseReady) {
    loadSettings();
    loadFence();
    initCow();
  }
  Serial.println("[READY]\n");
}

// ─────────────────────────────────────────
// LOOP
// ─────────────────────────────────────────
void loop() {
  feedGPS();

  if (!signedUp && WiFi.status() == WL_CONNECTED &&
      millis() - lastSignUp >= SIGNUP_RETRY_MS) {
    signUpFirebase();
  }

  if (!firebaseReady && Firebase.ready()) {
    firebaseReady = true;
    loadSettings();
    loadFence();
    initCow();
  }

  if (WiFi.status() == WL_CONNECTED &&
      millis() - lastSettingsLoad > SETTINGS_LOAD_MS) {
    lastSettingsLoad = millis();
    loadSettings();
    loadFence();
  }

  if (millis() - lastGPSPush >= GPS_PUSH_MS) {
    lastGPSPush = millis();
    pushGPS();
  }

  runBeepPattern();

  if (WiFi.status() != WL_CONNECTED &&
      millis() - lastWiFiRetry >= WIFI_RETRY_MS) {
    lastWiFiRetry = millis();
    Serial.println("[WiFi] Lost — reconnecting");
    WiFi.reconnect();
  }
}

// ─────────────────────────────────────────
// POINT-IN-POLYGON — Ray casting algorithm
// Returns true if (lat,lng) is INSIDE polygon
// ─────────────────────────────────────────
bool isInsideFence(double lat, double lng) {
  if (fencePointCount < 3) return true;

  bool inside = false;
  int  j      = fencePointCount - 1;

  for (int i = 0; i < fencePointCount; i++) {
    if (((fenceLat[i] > lat) != (fenceLat[j] > lat)) &&
        (lng < (fenceLng[j] - fenceLng[i]) *
               (lat - fenceLat[i]) /
               (fenceLat[j] - fenceLat[i]) + fenceLng[i])) {
      inside = !inside;
    }
    j = i;
  }
  return inside;
}

// ─────────────────────────────────────────
// LOAD FENCE
// ─────────────────────────────────────────
void loadFence() {
  if (!firebaseReady) return;

  Serial.println("[Fence] Loading from Firebase...");

  if (!Firebase.RTDB.getJSON(&fbData, zonesPath.c_str())) {
    if (fbData.httpCode() == FIREBASE_ERROR_PATH_NOT_EXIST) {
      Serial.println("[Fence] No zones found");
      fenceLoaded = false;
    } else {
      Serial.println("[Fence] Request failed — keeping current fence");
    }
    return;
  }

  FirebaseJson    &zonesJson = fbData.jsonObject();
  FirebaseJsonData zoneData;
  size_t zoneCount = zonesJson.iteratorBegin();

  if (zoneCount == 0) {
    Serial.println("[Fence] No zones in database");
    zonesJson.iteratorEnd();
    fenceLoaded = false;
    return;
  }

  String zoneKey, zoneVal;
  int    zoneType;
  zonesJson.iteratorGet(0, zoneType, zoneKey, zoneVal);
  zonesJson.iteratorEnd();

  // Skip if the same zone was loaded recently
  if (fenceLoaded && zoneKey == lastZoneKey &&
      millis() - lastFenceLoad < FENCE_REFRESH_MS) {
    Serial.println("[Fence] Already loaded — skipping");
    return;
  }

  if (zoneCount > 1) {
    Serial.printf("[Fence] %u zones found — only the first is used\n",
                  (unsigned)zoneCount);
  }
  Serial.println("[Fence] Using zone: " + zoneKey);

  // Download into a buffer so a failed request cannot leave a partial fence
  static double newLat[MAX_FENCE_POINTS];
  static double newLng[MAX_FENCE_POINTS];
  int newCount = 0;

  for (int i = 0; i < MAX_FENCE_POINTS; i++) {
    String latPath = zonesPath + "/" + zoneKey + "/path/" + i + "/lat";
    String lngPath = zonesPath + "/" + zoneKey + "/path/" + i + "/lng";

    if (!Firebase.RTDB.getDouble(&fbData, latPath.c_str())) {
      if (fbData.httpCode() != FIREBASE_ERROR_PATH_NOT_EXIST) {
        Serial.println("[Fence] Download failed — keeping current fence");
        return;
      }
      Serial.printf("[Fence] No point at index %d — done\n", i);
      break;
    }
    double lat = fbData.doubleData();

    if (!Firebase.RTDB.getDouble(&fbData, lngPath.c_str())) {
      Serial.printf("[Fence] Point %d has no lng — keeping current fence\n", i);
      return;
    }
    double lng = fbData.doubleData();

    if (lat == 0.0 && lng == 0.0) {
      Serial.printf("[Fence] Point %d: zero coords — skipping\n", i);
      continue;
    }

    newLat[newCount] = lat;
    newLng[newCount] = lng;
    Serial.printf("[Fence] Point %d: %.8f, %.8f\n", newCount, lat, lng);
    newCount++;
  }

  if (newCount == MAX_FENCE_POINTS) {
    Serial.printf("[Fence] Limit of %d points reached — any others are ignored\n",
                  MAX_FENCE_POINTS);
  }

  if (newCount >= 3) {
    memcpy(fenceLat, newLat, sizeof(fenceLat));
    memcpy(fenceLng, newLng, sizeof(fenceLng));
    fencePointCount = newCount;
    fenceLoaded = true;
    lastZoneKey = zoneKey;
    lastFenceLoad = millis();
    Serial.println("[Fence] Loaded " + String(fencePointCount) + " points OK");
  } else {
    fenceLoaded = false;
    Serial.println("[Fence] Not enough points — found: " + String(newCount));
  }
}

// ─────────────────────────────────────────
// BUZZER / MOTOR
// ─────────────────────────────────────────
void stopAll() {
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(MOTOR_PIN,  LOW);
  beepPhase = false;
}

void runBeepPattern() {
  if (!cowOutside) return;
  unsigned long now = millis();
  if (beepPhase) {
    if (now - beepTimer >= beepOnMs) {
      beepPhase = false;
      digitalWrite(BUZZER_PIN, LOW);
      beepTimer = now;
    }
  } else {
    if (now - beepTimer >= beepOffMs) {
      beepPhase = true;
      digitalWrite(BUZZER_PIN, HIGH);
      beepTimer = now;
    }
  }
}

void setCowBreached() {
  cowOutside = true;
  digitalWrite(MOTOR_PIN,  HIGH);
  beepPhase = true;
  digitalWrite(BUZZER_PIN, HIGH);
  beepTimer = millis();
  Serial.println("[BREACH] Motor ON + Buzzer beeping");
}

void setCowSafe() {
  cowOutside = false;
  stopAll();
  Serial.println("[SAFE] Motor OFF + Buzzer OFF");
}

// ─────────────────────────────────────────
// LOAD SETTINGS
// ─────────────────────────────────────────
void loadSettings() {
  if (!firebaseReady) return;
  if (!Firebase.RTDB.getJSON(&fbData, settingsPath.c_str())) {
    Serial.println("[Settings] Using defaults");
    return;
  }
  FirebaseJson    &json = fbData.jsonObject();
  FirebaseJsonData result;

  json.get(result, "buzzerDelay");
  if (result.success) {
    String v = result.stringValue;
    v.replace(" s", ""); v.trim();
    long s = constrain(v.toInt(), 1L, (long)MAX_BEEP_GAP_S);
    beepOffMs = (unsigned long)s * 1000UL;
    Serial.println("[Settings] Beep gap: " + String(beepOffMs) + "ms");
  }
}

// ─────────────────────────────────────────
// WIFI
// ─────────────────────────────────────────
void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Connecting");
  int t = 0;
  while (WiFi.status() != WL_CONNECTED && t < 40) {
    delay(500); Serial.print("."); t++;
  }
  Serial.println(WiFi.status() == WL_CONNECTED ?
    " OK: " + WiFi.localIP().toString() : " FAILED");
}

// ─────────────────────────────────────────
// FIREBASE SIGN-UP (anonymous)
// ─────────────────────────────────────────
void signUpFirebase() {
  lastSignUp = millis();
  signedUp   = Firebase.signUp(&fbConfig, &fbAuth, "", "");
  if (!signedUp) {
    Serial.printf("[FB] Sign-up failed: %s\n",
                  fbConfig.signer.signupError.message.c_str());
  }
}

// ─────────────────────────────────────────
// INIT COW
// ─────────────────────────────────────────
void initCow() {
  if (Firebase.RTDB.getJSON(&fbData, cowPath.c_str())) {
    Serial.println("[FB] Cow exists");
    return;
  }
  if (fbData.httpCode() != FIREBASE_ERROR_PATH_NOT_EXIST) {
    Serial.println("[FB] Could not read cow record — not creating one");
    return;
  }
  FirebaseJson json;
  json.set("name",      COW_NAME);
  json.set("tag",       COW_TAG);
  json.set("latitude",  0.0);
  json.set("longitude", 0.0);
  json.set("battery",   85);
  json.set("signal",    "Strong");
  json.set("status",    "safe");
  json.set("buzzer",    false);
  json.set("motor",     false);
  json.set("activity",  "Unknown");
  json.set("speed",     0.0);
  if (Firebase.RTDB.setJSON(&fbData, cowPath.c_str(), &json)) {
    Serial.println("[FB] Cow created");
  } else {
    Serial.println("[FB] Cow not created: " + fbData.errorReason());
  }
}

// ─────────────────────────────────────────
// FEED GPS
// ─────────────────────────────────────────
void feedGPS() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
  if (gps.location.isValid()) {
    lastLat  = gps.location.lat();
    lastLng  = gps.location.lng();
    gpsFixed = true;
  }
  if (gps.location.age() > GPS_STALE_MS) gpsFixed = false;
}

// ─────────────────────────────────────────
// PUSH GPS + FENCE CHECK
// ─────────────────────────────────────────
void pushGPS() {
  int    rssi = WiFi.RSSI();
  String sig  = rssi > -55 ? "Strong" : rssi > -70 ? "Medium" : "Weak";
  float  spd  = (gpsFixed && gps.speed.isValid()) ? gps.speed.kmph() : 0.0;
  String act  = "Resting";
  if      (spd > RUNNING_KMPH) act = "Running";
  else if (spd > MOVING_KMPH) act = "Moving";
  else if (gpsFixed)  act = "Grazing";

  String newStatus = lastStatus.isEmpty() ? "safe" : lastStatus;

  if (gpsFixed && fenceLoaded) {
    bool inside = isInsideFence(lastLat, lastLng);
    newStatus   = inside ? "safe" : "breach";
    Serial.printf("[GPS] %.6f, %.6f — %s fence\n",
                  lastLat, lastLng, inside ? "INSIDE" : "OUTSIDE");
  } else if (gpsFixed && !fenceLoaded) {
    newStatus = "safe";
    Serial.println("[GPS] Fix OK but no fence loaded");
  } else if (gps.charsProcessed() < 10) {
    Serial.println("[GPS] No data from module — check wiring and baud rate");
  } else {
    Serial.println("[GPS] No fix");
  }

  if (newStatus != lastStatus) {
    lastStatus = newStatus;
    Serial.println("[STATUS] → " + newStatus);
    if (newStatus == "breach") setCowBreached();
    else                       setCowSafe();
  }

  // Alerts above work offline; only the upload needs Firebase
  if (!Firebase.ready()) return;

  FirebaseJson upd;
  upd.set("battery",  85);
  upd.set("signal",   sig);
  upd.set("status",   newStatus);
  upd.set("buzzer",   cowOutside);
  upd.set("motor",    cowOutside);

  if (gpsFixed) {
    upd.set("latitude",  lastLat);
    upd.set("longitude", lastLng);
    upd.set("speed",     spd);
    upd.set("activity",  act);
  } else {
    upd.set("activity", "Searching GPS...");
  }

  if (!Firebase.RTDB.updateNode(&fbData, cowPath.c_str(), &upd)) {
    Serial.println("[FB] Update failed: " + fbData.errorReason());
  }
}
