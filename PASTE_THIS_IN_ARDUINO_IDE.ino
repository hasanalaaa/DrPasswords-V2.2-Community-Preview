// Dr. Passwords V2.2 - LILYGO T-Display-S3 1.9 only Arduino IDE sketch
// Target board: LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789 only
// Note: install required libraries listed in README_ARDUINO_IDE.md before compiling.
// Security: first-run onboarding, no default PIN, local-only portal, CSRF, and device approval by default.

#include <Arduino.h>
#include <vector>
#include <functional>
#include <initializer_list>
#include <algorithm>
#include <Preferences.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
// Arduino IDE TFT_eSPI setup for ESP32-S3 1.9 inch T-Display / ST7789 170x320.
// PlatformIO uses the same values from platformio.ini build flags.
#ifndef USER_SETUP_LOADED
#define USER_SETUP_LOADED 1
#endif
#ifndef USER_SETUP_ID
#define USER_SETUP_ID 206
#endif
#ifndef ST7789_DRIVER
#define ST7789_DRIVER 1
#endif
#ifndef INIT_SEQUENCE_3
#define INIT_SEQUENCE_3 1
#endif
#ifndef CGRAM_OFFSET
#define CGRAM_OFFSET 1
#endif
#ifndef TFT_RGB_ORDER
#define TFT_RGB_ORDER TFT_RGB
#endif
#ifndef TFT_INVERSION_ON
#define TFT_INVERSION_ON 1
#endif
#ifndef TFT_PARALLEL_8_BIT
#define TFT_PARALLEL_8_BIT 1
#endif
#ifndef TFT_WIDTH
#define TFT_WIDTH 170
#endif
#ifndef TFT_HEIGHT
#define TFT_HEIGHT 320
#endif
#ifndef TFT_CS
#define TFT_CS 6
#endif
#ifndef TFT_DC
#define TFT_DC 7
#endif
#ifndef TFT_RST
#define TFT_RST 5
#endif
#ifndef TFT_WR
#define TFT_WR 8
#endif
#ifndef TFT_RD
#define TFT_RD 9
#endif
#ifndef TFT_D0
#define TFT_D0 39
#endif
#ifndef TFT_D1
#define TFT_D1 40
#endif
#ifndef TFT_D2
#define TFT_D2 41
#endif
#ifndef TFT_D3
#define TFT_D3 42
#endif
#ifndef TFT_D4
#define TFT_D4 45
#endif
#ifndef TFT_D5
#define TFT_D5 46
#endif
#ifndef TFT_D6
#define TFT_D6 47
#endif
#ifndef TFT_D7
#define TFT_D7 48
#endif
#ifndef TFT_BL
#define TFT_BL 38
#endif
#ifndef TFT_BACKLIGHT_ON
#define TFT_BACKLIGHT_ON HIGH
#endif

#ifndef ARDUINO_USB_MODE
#define ARDUINO_USB_MODE 0
#endif
#ifndef ARDUINO_USB_CDC_ON_BOOT
#define ARDUINO_USB_CDC_ON_BOOT 1
#endif

#include <TFT_eSPI.h>
#include <ArduinoJson.h>
#include <time.h>
#include "USB.h"
#include "USBHIDKeyboard.h"
#if __has_include(<BleKeyboard.h>)
#include <BleKeyboard.h>
#endif
#include <esp_system.h>
#include <mbedtls/gcm.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#include <cstring>
#include <ctype.h>
#include <stdlib.h>



// ===== BoardProfile.h =====
// Dr. Passwords board target: LILYGO T-Display-S3 1.9 inch
// MCU: ESP32-S3
// Display: ST7789 / ST7789V, 170x320, 8-bit parallel TFT_eSPI Setup206 mapping
// This package is intentionally locked to this board only.

#define DRP_PROFILE_NAME "LILYGO T-Display-S3 1.9"
#define DRP_BOARD_NAME "LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789"

// Physical buttons on the T-Display-S3 family.
#define DRP_BTN_OK_PIN 0
#define DRP_BTN_BACK_PIN 14

// Landscape UI for the 170x320 panel: width 320, height 170.
#define DRP_TFT_ROTATION 1

// Display power/backlight pins. GPIO15 enables display power when running from battery.
#define DRP_BACKLIGHT_PIN 38
#define DRP_BACKLIGHT_POWER_PIN 15

// TFT_eSPI Setup206_LilyGo_T_Display_S3 pin mapping.
#define DRP_TFT_WIDTH 170
#define DRP_TFT_HEIGHT 320
#define DRP_TFT_CS 6
#define DRP_TFT_DC 7
#define DRP_TFT_RST 5
#define DRP_TFT_WR 8
#define DRP_TFT_RD 9
#define DRP_TFT_D0 39
#define DRP_TFT_D1 40
#define DRP_TFT_D2 41
#define DRP_TFT_D3 42
#define DRP_TFT_D4 45
#define DRP_TFT_D5 46
#define DRP_TFT_D6 47
#define DRP_TFT_D7 48
#define DRP_TFT_BL 38


// ===== Config.h =====
#include <Arduino.h>

namespace drp {

static constexpr const char* kFirmwareVersion = "2.2.0-t-display-s3";
static constexpr const char* kPrefsNs = "drp2";
static constexpr const char* kDefaultDeviceName = "Dr. Passwords T-S3";
static constexpr const char* kDefaultApSsid = "Dr. Passwords";
static constexpr const char* kDefaultApPassword = "";
static constexpr const char* kDefaultBleName = "DrPasswords T-S3 BLE";

static constexpr uint8_t kBtnOk = DRP_BTN_OK_PIN;
static constexpr uint8_t kBtnBack = DRP_BTN_BACK_PIN;
static constexpr uint8_t kTftRotation = DRP_TFT_ROTATION;
static constexpr uint8_t kBacklightPin = DRP_BACKLIGHT_PIN;
static constexpr uint8_t kBacklightPowerPin = DRP_BACKLIGHT_POWER_PIN;
static constexpr uint8_t kBacklightChannel = 0;
static constexpr uint16_t kMaxEntries = 96;
static constexpr uint16_t kMaxNameLen = 40;
static constexpr uint16_t kMaxSiteLen = 96;
static constexpr uint16_t kMaxUserLen = 80;
static constexpr uint16_t kMaxPassLen = 128;
static constexpr uint16_t kMaxTotpLen = 128;
static constexpr uint8_t kPinLength = 4;
static constexpr uint32_t kDebounceMs = 35;
static constexpr uint32_t kLongPressMs = 650;
static constexpr uint32_t kUsbReadyDelayMs = 900;
static constexpr uint32_t kPortalAutoStopMs = 10UL * 60UL * 1000UL;
static constexpr uint32_t kPortalSessionMs = 10UL * 60UL * 1000UL;
static constexpr uint32_t kPortalLoginPenaltyMs = 15UL * 1000UL;
static constexpr uint32_t kToastMs = 1600;
static constexpr uint32_t kPinLockPenaltyMs = 3000;
static constexpr uint8_t kMaxPinAttempts = 5;
static constexpr uint8_t kMaxPortalLoginAttempts = 5;
static constexpr uint32_t kKdfIterations = 120000;
static constexpr uint8_t kMinBackupPassphraseLen = 12;
static constexpr uint32_t kMaxCsvImportBytes = 96UL * 1024UL;
static constexpr uint8_t kTotpDigits = 6;
static constexpr uint8_t kTotpPeriodSec = 30;
static constexpr uint8_t kPortalCodeLength = 6;
static constexpr uint8_t kDefaultBrightness = 210;
static constexpr bool kDefaultRequireConfirmSend = true;
static constexpr uint32_t kPortalApprovalWindowMs = 30UL * 1000UL;

static constexpr const char* kNtp1 = "pool.ntp.org";
static constexpr const char* kNtp2 = "time.google.com";
static constexpr long kGmtOffsetSec = 3 * 3600;
static constexpr int kDaylightOffsetSec = 0;

#if __has_include(<BleKeyboard.h>)
#define DRP_HAS_BLE_KEYBOARD 1
#else
#define DRP_HAS_BLE_KEYBOARD 0
#endif

enum class SendMode : uint8_t {
  Username = 0,
  Password = 1,
  UsernameTabPassword = 2,
  PasswordEnter = 3,
  TotpOnly = 4
};

enum class HidMode : uint8_t {
  UsbOnly = 0,
  BleOnly = 1,
  UsbAndBle = 2
};

enum class Screen : uint8_t {
  Boot,
  Onboarding,
  Lock,
  Home,
  Accounts,
  Favorites,
  Actions,
  Totp,
  Settings,
  Portal,
  Message
};

struct VaultEntry {
  char name[kMaxNameLen];
  char site[kMaxSiteLen];
  char username[kMaxUserLen];
  char password[kMaxPassLen];
  char totpSecret[kMaxTotpLen];
  bool favorite;
  uint8_t sendMode;
};

struct DeviceSettings {
  char deviceName[32];
  char apSsid[32];
  char apPassword[32];
  char bleName[32];
  char wifiSsid[32];
  char wifiPassword[64];
  uint8_t theme;
  uint8_t hidMode;
  uint8_t brightness;
  uint16_t autoLockSec;
  bool requireConfirmSend;
  bool portalEnabled;
};

inline void safeCopy(char* dst, const String& src, size_t size) {
  if (!dst || size == 0) return;
  src.substring(0, size - 1).toCharArray(dst, size);
  dst[size - 1] = '\0';
}

inline String repeatChar(char c, size_t count) {
  String out;
  out.reserve(count);
  for (size_t i = 0; i < count; ++i) out += c;
  return out;
}

inline String maskSecret(const char* text, size_t keepLeft = 2, size_t keepRight = 2) {
  String s = text ? String(text) : String();
  if (s.isEmpty()) return String();
  if (s.length() <= keepLeft + keepRight) return repeatChar('*', s.length());
  String out = s.substring(0, keepLeft);
  out += repeatChar('*', s.length() - keepLeft - keepRight);
  out += s.substring(s.length() - keepRight);
  return out;
}


inline bool isWeakPinValue(const String& pin) {
  if (pin.length() != kPinLength) return true;
  bool same = true;
  bool asc = true;
  bool desc = true;
  int first = pin[0] - '0';
  for (size_t i = 0; i < pin.length(); ++i) {
    char c = pin[i];
    if (c < '0' || c > '9') return true;
    if (i > 0) {
      if (c != pin[0]) same = false;
      if ((c - '0') != ((first + static_cast<int>(i)) % 10)) asc = false;
      if ((c - '0') != ((first - static_cast<int>(i) + 10) % 10)) desc = false;
    }
  }
  if (same || asc || desc) return true;
  if (pin == "1234" || pin == "4321" || pin == "0000" || pin == "1111" || pin == "2222" ||
      pin == "3333" || pin == "4444" || pin == "5555" || pin == "6666" || pin == "7777" ||
      pin == "8888" || pin == "9999" || pin == "2580" || pin == "0852") return true;
  if (pin.length() == 4) {
    if (pin[0] == pin[2] && pin[1] == pin[3]) return true;
    if (pin[0] == pin[1] && pin[2] == pin[3]) return true;
  }
  return false;
}

inline String pinPolicyText() {
  return String(kPinLength) + " digits; no repeated or sequential patterns.";
}

inline const char* hidModeLabel(HidMode mode) {
  switch (mode) {
    case HidMode::UsbOnly: return "USB";
    case HidMode::BleOnly: return "BLE";
    case HidMode::UsbAndBle: return "DUAL";
    default: return "?";
  }
}

inline String hostLabel(const char* site) {
  String s = site ? String(site) : String();
  if (s.isEmpty()) return String();
  s.replace("https://", "");
  s.replace("http://", "");
  int slash = s.indexOf('/');
  if (slash >= 0) s = s.substring(0, slash);
  if (s.startsWith("www.")) s.remove(0, 4);
  return s;
}

}  // namespace drp


// ===== Theme.h =====
#include <Arduino.h>
#include <TFT_eSPI.h>

namespace drp {

struct ThemePalette {
  uint16_t bg;
  uint16_t panel;
  uint16_t panelAlt;
  uint16_t text;
  uint16_t muted;
  uint16_t accent;
  uint16_t accent2;
  uint16_t danger;
  uint16_t success;
  uint16_t border;
  uint16_t selection;
};

inline ThemePalette getTheme(uint8_t index) {
  switch (index % 3) {
    case 1:  // Neon cyan
      return {0x0008, 0x08A3, 0x10C5, TFT_WHITE, 0xBDF7, 0x36DF, 0x865F, 0xF965, 0x3FE8, 0x31A6, 0x18E5};
    case 2:  // Warm amber
      return {0x0820, 0x10A2, 0x2104, TFT_WHITE, 0xC638, 0xFDA0, 0xFEA0, 0xF8A5, 0x57E8, 0x4208, 0x2925};
    case 0:
    default:  // Graphite pro
      return {0x0000, 0x0862, 0x10A4, TFT_WHITE, 0xBDF7, 0x7F0F, 0x4E9F, 0xF8A5, 0x3FE8, 0x31A6, 0x18E4};
  }
}

}  // namespace drp


// ===== CryptoUtils.h =====
#include <Arduino.h>
#include <vector>

namespace drp {

bool deriveKeyFromPin(const String& pin, const uint8_t* salt, size_t saltLen, uint32_t iterations, uint8_t outKey[32]);
bool createVerifier(const uint8_t key[32], const uint8_t* salt, size_t saltLen, uint8_t verifier[32]);
bool aesGcmEncrypt(const uint8_t key[32], const uint8_t* plaintext, size_t plaintextLen,
                   std::vector<uint8_t>& ciphertext, uint8_t iv[12], uint8_t tag[16]);
bool aesGcmDecrypt(const uint8_t key[32], const uint8_t* ciphertext, size_t ciphertextLen,
                   const uint8_t iv[12], const uint8_t tag[16], std::vector<uint8_t>& plaintext);
String hexEncode(const uint8_t* data, size_t len);
bool hexDecode(const String& hex, std::vector<uint8_t>& out);
void randomBytes(uint8_t* data, size_t len);
void secureZero(void* data, size_t len);

}  // namespace drp


// ===== VaultManager.h =====
#include <Arduino.h>
#include <Preferences.h>
#include <vector>
#include <ArduinoJson.h>

namespace drp {

class VaultManager {
 public:
  bool begin();
  bool hasPin() const;
  bool createOrReset(const String& pin);
  bool unlock(const String& pin);
  void lock();
  bool isUnlocked() const;
  bool save();

  size_t count() const;
  VaultEntry& entry(size_t index);
  const VaultEntry& entry(size_t index) const;
  bool addOrUpdate(int index, const VaultEntry& value);
  bool remove(size_t index);
  int favoriteCount() const;
  int favoriteIndexAt(int position) const;
  bool importEntries(const std::vector<VaultEntry>& values, bool replaceExisting, size_t& acceptedCount, String& errorOut);

  bool changePin(const String& oldPin, const String& newPin);
  String exportBackup(const String& backupPassphrase);
  bool importBackup(const String& backupPassphrase, const String& payload, String& errorOut);

 private:
  Preferences prefs_;
  bool unlocked_ = false;
  bool pinConfigured_ = false;
  uint8_t key_[32] = {0};
  VaultEntry entries_[kMaxEntries] = {};
  size_t entryCount_ = 0;

  bool loadEncryptedVault();
  bool savePinMetadata(const uint8_t* salt, size_t saltLen, const uint8_t verifier[32]);
  bool loadPinMetadata(std::vector<uint8_t>& salt, std::vector<uint8_t>& verifier) const;
  String serializeVaultJson() const;
  bool deserializeVaultJson(const String& json);
  void clearEntries();
  int findExistingImportMatch(const VaultEntry& value) const;
};

}  // namespace drp


// ===== TotpService.h =====
#include <Arduino.h>

namespace drp {

class TotpService {
 public:
  bool syncTime(const char* ssid, const char* password);
  bool setUnixTime(uint32_t epoch);
  bool isTimeValid() const;
  uint32_t unixTime() const;
  uint8_t secondsRemaining() const;
  bool getCode(const char* base32Secret, char outCode[8]);

 private:
  uint32_t baseEpoch_ = 0;
  uint32_t baseMillis_ = 0;
  bool manualTimeValid_ = false;
};

}  // namespace drp


// ===== HidService.h =====
#include <Arduino.h>
#if DRP_HAS_BLE_KEYBOARD
#include <BleKeyboard.h>
#endif

namespace drp {

class HidService {
 public:
  HidService();
  void begin(const char* bleName);
  void updateBleName(const char* bleName);
  bool bleSupported() const;
  bool bleConnected() const;
  void setMode(HidMode mode);
  HidMode mode() const;
  bool sendText(const String& text, bool pressEnter = false);
  bool sendKey(uint8_t keycode);
  bool sendTab();
  bool sendEntry(const VaultEntry& entry, const char* totpCode = nullptr);

 private:
  USBHIDKeyboard usbKeyboard_;
#if DRP_HAS_BLE_KEYBOARD
  BleKeyboard* bleKeyboard_ = nullptr;
#endif
  HidMode mode_ = HidMode::UsbOnly;
  bool sendUsbText(const String& text, bool pressEnter);
  bool sendBleText(const String& text, bool pressEnter);
};

}  // namespace drp


// ===== ImportParsers.h =====
#include <Arduino.h>
#include <vector>

namespace drp {

enum class CsvImportKind : uint8_t {
  Auto = 0,
  Chrome = 1,
  Apple = 2,
  OnePassword = 3,
  Bitwarden = 4,
  Generic = 5
};

struct CsvImportReport {
  std::vector<VaultEntry> entries;
  size_t parsedRows = 0;
  size_t skippedRows = 0;
  String detectedFormat;
};

bool parseImportedCsv(const String& csvText, CsvImportKind kind, CsvImportReport& report, String& errorOut);
const char* csvImportKindLabel(CsvImportKind kind);

}  // namespace drp


// ===== UiRenderer.h =====
#include <Arduino.h>
#include <TFT_eSPI.h>

namespace drp {

struct UiStatus {
  bool locked = true;
  bool timeValid = false;
  bool portalActive = false;
  bool bleAvailable = false;
  bool bleConnected = false;
  HidMode hidMode = HidMode::UsbOnly;
  uint16_t selectedIndex = 0;
  uint16_t totalItems = 0;
  String toast;
};

class UiRenderer {
 public:
  UiRenderer();
  void begin();
  TFT_eSPI& tft();
  void setTheme(uint8_t themeIndex);
  void boot(const char* deviceName);
  void drawOnboarding(const String& pinBuffer, bool confirmStage, const String& message);
  void drawLockScreen(const String& pinBuffer, uint8_t attemptsLeft, bool penaltyActive);
  void drawHome(const DeviceSettings& settings, const UiStatus& status, const VaultEntry* heroEntry, const char* quickItems[5], uint8_t selected);
  void drawList(const char* title, const UiStatus& status, const VaultEntry* entries, const int* indices, uint16_t visibleCount, uint16_t selected);
  void drawActions(const UiStatus& status, const VaultEntry& entry, uint8_t selected);
  void drawTotp(const UiStatus& status, const VaultEntry& entry, const char* code, uint8_t secondsRemaining);
  void drawSettings(const UiStatus& status, const DeviceSettings& settings, uint8_t selected, bool bleSupported);
  void drawPortal(const UiStatus& status, const DeviceSettings& settings, const String& portalPassword, const String& portalCode, const String& ip);
  void drawMessage(const char* title, const char* body, bool success = true);

 private:
  TFT_eSPI tft_;
  ThemePalette colors_;
  void drawBackdrop();
  void drawToast(const String& text);
  void drawStepDots(uint8_t total, uint8_t active, int y);
  void drawTopBar(const char* title, const UiStatus& status);
  void drawFooter(const char* left, const char* right);
  void fillCard(int x, int y, int w, int h, bool selected = false);
  void drawWrappedText(const String& text, int x, int y, int w, uint8_t size, uint16_t color);
  void drawLabelValue(int x, int y, const char* label, const String& value, uint16_t valueColor, uint16_t bgColor);
  void drawServiceIcon(const VaultEntry& entry, int x, int y, int size, bool selected);
  String serviceKeyForEntry(const VaultEntry& entry);
  const char* serviceGlyphForKey(const String& key);
  uint16_t serviceColorForKey(const String& key);
};

}  // namespace drp


// ===== PortalServer.h =====
#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <functional>
#include <vector>

namespace drp {

class PortalServer {
 public:
  using SaveSettingsCallback = std::function<void(const DeviceSettings&)>;
  using ChangePinCallback = std::function<bool(const String&, const String&)>;
  using SyncTimeCallback = std::function<bool()>;
  using SendActionCallback = std::function<bool(int, uint8_t)>;
  using SetTimeCallback = std::function<bool(uint32_t)>;

  PortalServer(VaultManager& vault, DeviceSettings& settings);
  void begin(const String& portalPassword, const String& portalCode,
             SaveSettingsCallback settingsCb, ChangePinCallback pinCb, SyncTimeCallback syncCb,
             SendActionCallback sendCb, SetTimeCallback setTimeCb);
  void stop();
  void loop();
  bool active() const;
  uint32_t startedAt() const;
  String apIp() const;

 private:
  VaultManager& vault_;
  DeviceSettings& settings_;
  DNSServer dns_;
  WebServer server_;
  bool active_ = false;
  String portalPassword_;
  String portalCode_;
  String sessionToken_;
  String csrfToken_;
  uint32_t startedAt_ = 0;
  uint32_t lastAuthMs_ = 0;
  uint8_t failedLoginCount_ = 0;
  uint32_t loginPenaltyUntil_ = 0;
  bool routesRegistered_ = false;
  std::vector<String> generatedPasswords_;
  SaveSettingsCallback settingsCb_;
  ChangePinCallback pinCb_;
  SyncTimeCallback syncCb_;
  SendActionCallback sendCb_;
  SetTimeCallback setTimeCb_;

  void registerRoutes();
  bool isAuthorized();
  bool checkCsrf();
  bool isWeakPin(const String& pin) const;
  void touchAuth();
  void renderLogin(const String& error = "");
  void renderHome();
  void renderEditForm(int index, const String& error = "");
  void renderGroup(const String& key);
  void renderEntryPage(int index, const String& message = "", bool error = false);
  void renderBackup(const String& message = "", bool error = false, const String& exported = "");
  void renderImportPage(const String& message = "", bool error = false, const String& detected = "", size_t parsed = 0, size_t accepted = 0);
  void renderSettings(const String& message = "", bool error = false);
  void renderHelp();
  void renderShowcase();
  void sendHtml(const String& title, const String& body);
  String pageShell(const String& title, const String& body);
  String csrfInput();
  String htmlEscape(const String& in);
  String randomToken(size_t length = 24);
  String generateStrongPassword(size_t length);
};

}  // namespace drp


// ===== CryptoUtils.cpp =====
#include <esp_system.h>
#include <mbedtls/gcm.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#include <cstring>

namespace drp {

bool deriveKeyFromPin(const String& pin, const uint8_t* salt, size_t saltLen, uint32_t iterations, uint8_t outKey[32]) {
  if (!salt || saltLen == 0 || !outKey) return false;

  const mbedtls_md_info_t* info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if (!info) return false;

  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  int rc = mbedtls_md_setup(&ctx, info, 1);
  if (rc == 0) {
    rc = mbedtls_pkcs5_pbkdf2_hmac(&ctx,
                                   reinterpret_cast<const unsigned char*>(pin.c_str()), pin.length(),
                                   salt, saltLen,
                                   iterations,
                                   32,
                                   outKey);
  }
  mbedtls_md_free(&ctx);
  return rc == 0;
}

bool createVerifier(const uint8_t key[32], const uint8_t* salt, size_t saltLen, uint8_t verifier[32]) {
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  if (mbedtls_sha256_starts_ret(&ctx, 0) != 0) return false;
  mbedtls_sha256_update_ret(&ctx, key, 32);
  mbedtls_sha256_update_ret(&ctx, salt, saltLen);
  const char* marker = "drp2-pin-verifier";
  mbedtls_sha256_update_ret(&ctx, reinterpret_cast<const uint8_t*>(marker), strlen(marker));
  bool ok = mbedtls_sha256_finish_ret(&ctx, verifier) == 0;
  mbedtls_sha256_free(&ctx);
  return ok;
}

bool aesGcmEncrypt(const uint8_t key[32], const uint8_t* plaintext, size_t plaintextLen,
                   std::vector<uint8_t>& ciphertext, uint8_t iv[12], uint8_t tag[16]) {
  ciphertext.assign(plaintextLen, 0);
  randomBytes(iv, 12);
  mbedtls_gcm_context ctx;
  mbedtls_gcm_init(&ctx);
  if (mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, key, 256) != 0) {
    mbedtls_gcm_free(&ctx);
    return false;
  }
  int rc = mbedtls_gcm_crypt_and_tag(&ctx, MBEDTLS_GCM_ENCRYPT, plaintextLen, iv, 12,
                                     nullptr, 0,
                                     plaintext, ciphertext.data(),
                                     16, tag);
  mbedtls_gcm_free(&ctx);
  return rc == 0;
}

bool aesGcmDecrypt(const uint8_t key[32], const uint8_t* ciphertext, size_t ciphertextLen,
                   const uint8_t iv[12], const uint8_t tag[16], std::vector<uint8_t>& plaintext) {
  plaintext.assign(ciphertextLen, 0);
  mbedtls_gcm_context ctx;
  mbedtls_gcm_init(&ctx);
  if (mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, key, 256) != 0) {
    mbedtls_gcm_free(&ctx);
    return false;
  }
  int rc = mbedtls_gcm_auth_decrypt(&ctx, ciphertextLen, iv, 12,
                                    nullptr, 0,
                                    tag, 16,
                                    ciphertext, plaintext.data());
  mbedtls_gcm_free(&ctx);
  return rc == 0;
}

String hexEncode(const uint8_t* data, size_t len) {
  static const char* kHex = "0123456789abcdef";
  String out;
  out.reserve(len * 2);
  for (size_t i = 0; i < len; ++i) {
    out += kHex[(data[i] >> 4) & 0x0F];
    out += kHex[data[i] & 0x0F];
  }
  return out;
}

static int fromHexChar(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool hexDecode(const String& hex, std::vector<uint8_t>& out) {
  if (hex.length() % 2 != 0) return false;
  out.clear();
  out.reserve(hex.length() / 2);
  for (size_t i = 0; i < hex.length(); i += 2) {
    int hi = fromHexChar(hex[i]);
    int lo = fromHexChar(hex[i + 1]);
    if (hi < 0 || lo < 0) return false;
    out.push_back(static_cast<uint8_t>((hi << 4) | lo));
  }
  return true;
}

void randomBytes(uint8_t* data, size_t len) {
  esp_fill_random(data, len);
}

void secureZero(void* data, size_t len) {
  volatile uint8_t* p = reinterpret_cast<volatile uint8_t*>(data);
  while (len--) *p++ = 0;
}

}  // namespace drp


// ===== VaultManager.cpp =====
#include <vector>


namespace drp {

namespace {
bool constantTimeEqual(const uint8_t* a, const uint8_t* b, size_t len) {
  if (!a || !b) return false;
  uint8_t diff = 0;
  for (size_t i = 0; i < len; ++i) diff |= a[i] ^ b[i];
  return diff == 0;
}
}

bool VaultManager::begin() {
  pinConfigured_ = false;
  prefs_.begin(kPrefsNs, false);
  pinConfigured_ = prefs_.isKey("pin_salt") && prefs_.isKey("pin_ver");
  if (!pinConfigured_) clearEntries();
  return true;
}

bool VaultManager::hasPin() const { return pinConfigured_; }

void VaultManager::clearEntries() {
  for (size_t i = 0; i < kMaxEntries; ++i) {
    memset(&entries_[i], 0, sizeof(VaultEntry));
    entries_[i].sendMode = static_cast<uint8_t>(SendMode::UsernameTabPassword);
  }
  entryCount_ = 0;
}

bool VaultManager::savePinMetadata(const uint8_t* salt, size_t saltLen, const uint8_t verifier[32]) {
  return prefs_.putString("pin_salt", hexEncode(salt, saltLen)) > 0 &&
         prefs_.putString("pin_ver", hexEncode(verifier, 32)) > 0;
}

bool VaultManager::loadPinMetadata(std::vector<uint8_t>& salt, std::vector<uint8_t>& verifier) const {
  String saltHex = prefs_.getString("pin_salt", "");
  String verHex = prefs_.getString("pin_ver", "");
  if (saltHex.isEmpty() || verHex.isEmpty()) return false;
  return hexDecode(saltHex, salt) && hexDecode(verHex, verifier);
}

bool VaultManager::createOrReset(const String& pin) {
  clearEntries();
  uint8_t salt[16];
  uint8_t verifier[32];
  bool ok = false;
  randomBytes(salt, sizeof(salt));
  if (deriveKeyFromPin(pin, salt, sizeof(salt), kKdfIterations, key_) &&
      createVerifier(key_, salt, sizeof(salt), verifier)) {
    pinConfigured_ = savePinMetadata(salt, sizeof(salt), verifier);
    unlocked_ = pinConfigured_;
    ok = pinConfigured_ && save();
  }
  secureZero(salt, sizeof(salt));
  secureZero(verifier, sizeof(verifier));
  if (!ok) secureZero(key_, sizeof(key_));
  return ok;
}

bool VaultManager::unlock(const String& pin) {
  std::vector<uint8_t> salt;
  std::vector<uint8_t> verifier;
  if (!loadPinMetadata(salt, verifier) || verifier.size() != 32) return false;

  uint8_t derived[32];
  uint8_t calcVerifier[32];
  if (!deriveKeyFromPin(pin, salt.data(), salt.size(), kKdfIterations, derived)) return false;
  if (!createVerifier(derived, salt.data(), salt.size(), calcVerifier)) {
    secureZero(derived, sizeof(derived));
    return false;
  }
  if (!constantTimeEqual(calcVerifier, verifier.data(), 32)) {
    secureZero(derived, sizeof(derived));
    secureZero(calcVerifier, sizeof(calcVerifier));
    return false;
  }

  memcpy(key_, derived, sizeof(key_));
  secureZero(derived, sizeof(derived));
  secureZero(calcVerifier, sizeof(calcVerifier));
  unlocked_ = true;
  if (!loadEncryptedVault()) {
    lock();
    return false;
  }
  return true;
}

void VaultManager::lock() {
  clearEntries();
  secureZero(key_, sizeof(key_));
  unlocked_ = false;
}

bool VaultManager::isUnlocked() const { return unlocked_; }

size_t VaultManager::count() const { return entryCount_; }
VaultEntry& VaultManager::entry(size_t index) { return entries_[index]; }
const VaultEntry& VaultManager::entry(size_t index) const { return entries_[index]; }

bool VaultManager::addOrUpdate(int index, const VaultEntry& value) {
  if (!unlocked_) return false;
  if (index < 0) {
    if (entryCount_ >= kMaxEntries) return false;
    entries_[entryCount_] = value;
    ++entryCount_;
    return save();
  }
  if (static_cast<size_t>(index) >= entryCount_) return false;
  entries_[index] = value;
  return save();
}

bool VaultManager::remove(size_t index) {
  if (!unlocked_ || index >= entryCount_) return false;
  for (size_t i = index; i + 1 < entryCount_; ++i) entries_[i] = entries_[i + 1];
  if (entryCount_ > 0) {
    memset(&entries_[entryCount_ - 1], 0, sizeof(VaultEntry));
    entries_[entryCount_ - 1].sendMode = static_cast<uint8_t>(SendMode::UsernameTabPassword);
    --entryCount_;
  }
  return save();
}

int VaultManager::favoriteCount() const {
  int c = 0;
  for (size_t i = 0; i < entryCount_; ++i) if (entries_[i].favorite) ++c;
  return c;
}

int VaultManager::favoriteIndexAt(int position) const {
  int c = 0;
  for (size_t i = 0; i < entryCount_; ++i) {
    if (entries_[i].favorite) {
      if (c == position) return static_cast<int>(i);
      ++c;
    }
  }
  return -1;
}

int VaultManager::findExistingImportMatch(const VaultEntry& value) const {
  String site = String(value.site);
  site.toLowerCase();
  String user = String(value.username);
  user.toLowerCase();
  String name = String(value.name);
  name.toLowerCase();

  for (size_t i = 0; i < entryCount_; ++i) {
    String existingSite = String(entries_[i].site);
    existingSite.toLowerCase();
    String existingUser = String(entries_[i].username);
    existingUser.toLowerCase();
    String existingName = String(entries_[i].name);
    existingName.toLowerCase();

    if (!site.isEmpty() && !user.isEmpty() && existingSite == site && existingUser == user) return static_cast<int>(i);
    if (!name.isEmpty() && !user.isEmpty() && existingName == name && existingUser == user) return static_cast<int>(i);
  }
  return -1;
}

bool VaultManager::importEntries(const std::vector<VaultEntry>& values, bool replaceExisting, size_t& acceptedCount, String& errorOut) {
  acceptedCount = 0;
  errorOut = "";
  if (!unlocked_) {
    errorOut = "Unlock vault first.";
    return false;
  }

  if (replaceExisting) clearEntries();

  for (const VaultEntry& value : values) {
    int idx = findExistingImportMatch(value);
    if (idx >= 0) {
      entries_[idx] = value;
      ++acceptedCount;
      continue;
    }
    if (entryCount_ >= kMaxEntries) {
      errorOut = "Vault is full. Increase kMaxEntries or import fewer rows.";
      return false;
    }
    entries_[entryCount_++] = value;
    ++acceptedCount;
  }

  if (!save()) {
    errorOut = "Failed to save imported accounts.";
    return false;
  }
  return true;
}

String VaultManager::serializeVaultJson() const {
  JsonDocument doc;
  doc["version"] = 3;
  JsonArray entries = doc["entries"].to<JsonArray>();
  for (size_t i = 0; i < entryCount_; ++i) {
    JsonObject item = entries.add<JsonObject>();
    item["name"] = entries_[i].name;
    item["site"] = entries_[i].site;
    item["username"] = entries_[i].username;
    item["password"] = entries_[i].password;
    item["totp"] = entries_[i].totpSecret;
    item["favorite"] = entries_[i].favorite;
    item["send_mode"] = entries_[i].sendMode;
  }
  String out;
  serializeJson(doc, out);
  return out;
}

bool VaultManager::deserializeVaultJson(const String& json) {
  JsonDocument doc;
  auto err = deserializeJson(doc, json);
  if (err) return false;
  JsonArray entries = doc["entries"].as<JsonArray>();
  clearEntries();
  for (JsonObject item : entries) {
    if (entryCount_ >= kMaxEntries) break;
    VaultEntry& e = entries_[entryCount_++];
    safeCopy(e.name, item["name"].as<String>(), sizeof(e.name));
    safeCopy(e.site, item["site"].as<String>(), sizeof(e.site));
    safeCopy(e.username, item["username"].as<String>(), sizeof(e.username));
    safeCopy(e.password, item["password"].as<String>(), sizeof(e.password));
    safeCopy(e.totpSecret, item["totp"].as<String>(), sizeof(e.totpSecret));
    e.favorite = item["favorite"] | false;
    e.sendMode = item["send_mode"] | static_cast<uint8_t>(SendMode::UsernameTabPassword);
  }
  return true;
}

bool VaultManager::loadEncryptedVault() {
  clearEntries();
  String cipherHex = prefs_.getString("vault_ct", "");
  if (cipherHex.isEmpty()) return true;

  std::vector<uint8_t> cipher, iv, tag, plain;
  if (!hexDecode(cipherHex, cipher) ||
      !hexDecode(prefs_.getString("vault_iv", ""), iv) ||
      !hexDecode(prefs_.getString("vault_tag", ""), tag)) return false;
  if (iv.size() != 12 || tag.size() != 16) return false;

  if (!aesGcmDecrypt(key_, cipher.data(), cipher.size(), iv.data(), tag.data(), plain)) return false;
  String json;
  json.reserve(plain.size());
  for (uint8_t b : plain) json += static_cast<char>(b);
  return deserializeVaultJson(json);
}

bool VaultManager::save() {
  if (!unlocked_) return false;
  String json = serializeVaultJson();
  std::vector<uint8_t> cipher;
  uint8_t iv[12];
  uint8_t tag[16];
  if (!aesGcmEncrypt(key_, reinterpret_cast<const uint8_t*>(json.c_str()), json.length(), cipher, iv, tag)) return false;
  return prefs_.putString("vault_ct", hexEncode(cipher.data(), cipher.size())) > 0 &&
         prefs_.putString("vault_iv", hexEncode(iv, sizeof(iv))) > 0 &&
         prefs_.putString("vault_tag", hexEncode(tag, sizeof(tag))) > 0;
}

bool VaultManager::changePin(const String& oldPin, const String& newPin) {
  if (!unlock(oldPin)) return false;
  String currentVault = serializeVaultJson();
  uint8_t salt[16];
  uint8_t verifier[32];
  randomBytes(salt, sizeof(salt));
  if (!deriveKeyFromPin(newPin, salt, sizeof(salt), kKdfIterations, key_)) return false;
  if (!createVerifier(key_, salt, sizeof(salt), verifier)) return false;
  if (!savePinMetadata(salt, sizeof(salt), verifier)) return false;
  pinConfigured_ = true;
  unlocked_ = true;
  if (!deserializeVaultJson(currentVault)) return false;
  return save();
}

String VaultManager::exportBackup(const String& backupPassphrase) {
  if (!unlocked_) return "";
  String payload = serializeVaultJson();
  uint8_t salt[16];
  uint8_t key[32];
  uint8_t iv[12];
  uint8_t tag[16];
  randomBytes(salt, sizeof(salt));
  if (!deriveKeyFromPin(backupPassphrase, salt, sizeof(salt), kKdfIterations, key)) return "";
  std::vector<uint8_t> cipher;
  if (!aesGcmEncrypt(key, reinterpret_cast<const uint8_t*>(payload.c_str()), payload.length(), cipher, iv, tag)) {
    secureZero(key, sizeof(key));
    return "";
  }
  secureZero(key, sizeof(key));

  JsonDocument doc;
  doc["format"] = "drp2_backup";
  doc["version"] = 2;
  doc["iterations"] = kKdfIterations;
  doc["salt"] = hexEncode(salt, sizeof(salt));
  doc["iv"] = hexEncode(iv, sizeof(iv));
  doc["tag"] = hexEncode(tag, sizeof(tag));
  doc["ciphertext"] = hexEncode(cipher.data(), cipher.size());
  String out;
  serializeJsonPretty(doc, out);
  return out;
}

bool VaultManager::importBackup(const String& backupPassphrase, const String& payload, String& errorOut) {
  if (!unlocked_) {
    errorOut = "Unlock vault first.";
    return false;
  }
  JsonDocument doc;
  auto err = deserializeJson(doc, payload);
  if (err) {
    errorOut = "Invalid backup JSON.";
    return false;
  }
  if (String(doc["format"].as<const char*>()) != "drp2_backup") {
    errorOut = "Unsupported backup format.";
    return false;
  }
  std::vector<uint8_t> salt, iv, tag, ct, plain;
  if (!hexDecode(doc["salt"].as<String>(), salt) || !hexDecode(doc["iv"].as<String>(), iv) ||
      !hexDecode(doc["tag"].as<String>(), tag) || !hexDecode(doc["ciphertext"].as<String>(), ct)) {
    errorOut = "Invalid backup fields.";
    return false;
  }
  if (salt.empty() || iv.size() != 12 || tag.size() != 16) {
    errorOut = "Corrupt backup parameters.";
    return false;
  }
  uint8_t backupKey[32];
  uint32_t iterations = doc["iterations"] | kKdfIterations;
  if (!deriveKeyFromPin(backupPassphrase, salt.data(), salt.size(), iterations, backupKey)) {
    errorOut = "Backup KDF failed.";
    return false;
  }
  bool ok = aesGcmDecrypt(backupKey, ct.data(), ct.size(), iv.data(), tag.data(), plain);
  secureZero(backupKey, sizeof(backupKey));
  if (!ok) {
    errorOut = "Wrong backup passphrase or corrupted file.";
    return false;
  }
  String json;
  json.reserve(plain.size());
  for (uint8_t b : plain) json += static_cast<char>(b);
  if (!deserializeVaultJson(json)) {
    errorOut = "Backup payload invalid.";
    return false;
  }
  if (!save()) {
    errorOut = "Failed to save imported vault.";
    return false;
  }
  errorOut = "";
  return true;
}

}  // namespace drp


// ===== TotpService.cpp =====
#include <WiFi.h>
#include <time.h>

#include <mbedtls/md.h>


namespace drp {

static int base32Value(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a';
  if (c >= '2' && c <= '7') return c - '2' + 26;
  return -1;
}

static size_t decodeBase32(const char* input, uint8_t* output, size_t maxOutputLen) {
  int buffer = 0;
  int bitsLeft = 0;
  size_t outLen = 0;
  while (*input) {
    char c = *input++;
    if (c == ' ' || c == '=' || c == '-') continue;
    int val = base32Value(c);
    if (val < 0) continue;
    buffer = (buffer << 5) | val;
    bitsLeft += 5;
    if (bitsLeft >= 8) {
      bitsLeft -= 8;
      if (outLen >= maxOutputLen) return 0;
      output[outLen++] = (buffer >> bitsLeft) & 0xFF;
    }
  }
  return outLen;
}

bool TotpService::setUnixTime(uint32_t epoch) {
  if (epoch < 1700000000UL) return false;
  baseEpoch_ = epoch;
  baseMillis_ = millis();
  manualTimeValid_ = true;
  return true;
}

bool TotpService::syncTime(const char* ssid, const char* password) {
  if (!ssid || !ssid[0]) return false;
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  WiFi.begin(ssid, password ? password : "");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(200);
  }
  if (WiFi.status() != WL_CONNECTED) return false;
  configTime(kGmtOffsetSec, kDaylightOffsetSec, kNtp1, kNtp2);
  start = millis();
  struct tm info;
  while (millis() - start < 15000) {
    if (getLocalTime(&info, 200)) {
      time_t now = 0;
      time(&now);
      if (now > 1700000000) setUnixTime(static_cast<uint32_t>(now));
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      return true;
    }
    delay(50);
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  return false;
}

bool TotpService::isTimeValid() const {
  if (manualTimeValid_) return unixTime() > 1700000000UL;
  time_t now = 0;
  time(&now);
  return now > 1700000000;
}

uint32_t TotpService::unixTime() const {
  if (manualTimeValid_) return baseEpoch_ + ((millis() - baseMillis_) / 1000UL);
  time_t now = 0;
  time(&now);
  return static_cast<uint32_t>(now);
}

uint8_t TotpService::secondsRemaining() const {
  uint32_t now = unixTime();
  if (now == 0) return 0;
  uint8_t remaining = kTotpPeriodSec - (now % kTotpPeriodSec);
  return remaining == 0 ? kTotpPeriodSec : remaining;
}

bool TotpService::getCode(const char* base32Secret, char outCode[8]) {
  if (!base32Secret || !base32Secret[0] || !isTimeValid()) return false;

  uint8_t secret[64];
  size_t secretLen = decodeBase32(base32Secret, secret, sizeof(secret));
  if (secretLen == 0) return false;

  uint64_t counter = unixTime() / kTotpPeriodSec;
  uint8_t msg[8];
  for (int i = 7; i >= 0; --i) {
    msg[i] = counter & 0xFF;
    counter >>= 8;
  }

  const mbedtls_md_info_t* md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA1);
  if (!md) return false;
  uint8_t hmac[20];
  if (mbedtls_md_hmac(md, secret, secretLen, msg, sizeof(msg), hmac) != 0) return false;

  int offset = hmac[19] & 0x0F;
  uint32_t binary = ((hmac[offset] & 0x7F) << 24) |
                    ((hmac[offset + 1] & 0xFF) << 16) |
                    ((hmac[offset + 2] & 0xFF) << 8) |
                    (hmac[offset + 3] & 0xFF);
  uint32_t otp = binary % 1000000;
  snprintf(outCode, 8, "%06lu", static_cast<unsigned long>(otp));
  return true;
}

}  // namespace drp


// ===== HidService.cpp =====
namespace drp {

HidService::HidService()
#if DRP_HAS_BLE_KEYBOARD
    : bleKeyboard_(nullptr)
#endif
{
}

void HidService::begin(const char* bleName) {
  usbKeyboard_.begin();
  USB.begin();
#if DRP_HAS_BLE_KEYBOARD
  if (bleKeyboard_) {
    delete bleKeyboard_;
    bleKeyboard_ = nullptr;
  }
  bleKeyboard_ = new BleKeyboard(bleName && bleName[0] ? bleName : "Dr Passwords BLE", "Dr Passwords", 100);
  bleKeyboard_->begin();
#else
  (void)bleName;
#endif
}

void HidService::updateBleName(const char* bleName) {
#if DRP_HAS_BLE_KEYBOARD
  if (bleName && bleName[0]) {
    begin(bleName);
  }
#else
  (void)bleName;
#endif
}

bool HidService::bleSupported() const {
#if DRP_HAS_BLE_KEYBOARD
  return true;
#else
  return false;
#endif
}

bool HidService::bleConnected() const {
#if DRP_HAS_BLE_KEYBOARD
  return bleKeyboard_ && bleKeyboard_->isConnected();
#else
  return false;
#endif
}

void HidService::setMode(HidMode mode) { mode_ = mode; }
HidMode HidService::mode() const { return mode_; }

bool HidService::sendUsbText(const String& text, bool pressEnter) {
  usbKeyboard_.print(text);
  if (pressEnter) usbKeyboard_.write(KEY_RETURN);
  return true;
}

bool HidService::sendBleText(const String& text, bool pressEnter) {
#if DRP_HAS_BLE_KEYBOARD
  if (!bleKeyboard_ || !bleKeyboard_->isConnected()) return false;
  bleKeyboard_->print(text);
  if (pressEnter) bleKeyboard_->write(KEY_RETURN);
  return true;
#else
  (void)text;
  (void)pressEnter;
  return false;
#endif
}

bool HidService::sendText(const String& text, bool pressEnter) {
  bool ok = false;
  if (mode_ == HidMode::UsbOnly || mode_ == HidMode::UsbAndBle) {
    ok |= sendUsbText(text, pressEnter);
  }
  if (mode_ == HidMode::BleOnly || mode_ == HidMode::UsbAndBle) {
    ok |= sendBleText(text, pressEnter);
  }
  return ok;
}

bool HidService::sendKey(uint8_t keycode) {
  bool ok = false;
  if (mode_ == HidMode::UsbOnly || mode_ == HidMode::UsbAndBle) {
    usbKeyboard_.write(keycode);
    ok = true;
  }
#if DRP_HAS_BLE_KEYBOARD
  if ((mode_ == HidMode::BleOnly || mode_ == HidMode::UsbAndBle) && bleKeyboard_ && bleKeyboard_->isConnected()) {
    bleKeyboard_->write(keycode);
    ok = true;
  }
#endif
  return ok;
}

bool HidService::sendTab() { return sendKey(KEY_TAB); }

bool HidService::sendEntry(const VaultEntry& entry, const char* totpCode) {
  SendMode mode = static_cast<SendMode>(entry.sendMode);
  switch (mode) {
    case SendMode::Username:
      return sendText(entry.username, false);
    case SendMode::Password:
      return sendText(entry.password, false);
    case SendMode::UsernameTabPassword:
      if (!sendText(entry.username, false)) return false;
      delay(35);
      if (!sendTab()) return false;
      delay(35);
      return sendText(entry.password, false);
    case SendMode::PasswordEnter:
      return sendText(entry.password, true);
    case SendMode::TotpOnly:
      if (!totpCode || !totpCode[0]) return false;
      return sendText(totpCode, false);
    default:
      return false;
  }
}

}  // namespace drp


// ===== ImportParsers.cpp =====
#include <ctype.h>
#include <vector>

namespace drp {
namespace {

using Row = std::vector<String>;

String trimCopy(String s) {
  s.trim();
  return s;
}

String normalizeHeader(const String& raw) {
  String out;
  out.reserve(raw.length());
  for (size_t i = 0; i < raw.length(); ++i) {
    char c = raw[i];
    if (isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

bool hasAny(const String& header, const std::initializer_list<const char*> patterns) {
  for (const char* p : patterns) {
    if (header == p) return true;
  }
  return false;
}

int findHeader(const Row& header, const std::initializer_list<const char*> patterns) {
  for (size_t i = 0; i < header.size(); ++i) {
    String h = normalizeHeader(header[i]);
    if (hasAny(h, patterns)) return static_cast<int>(i);
  }
  return -1;
}

String extractField(const Row& row, int idx) {
  if (idx < 0 || static_cast<size_t>(idx) >= row.size()) return String();
  return trimCopy(row[idx]);
}

String hostnameFromUrl(String url) {
  url.trim();
  if (url.isEmpty()) return String();
  url.replace("https://", "");
  url.replace("http://", "");
  int slash = url.indexOf('/');
  if (slash >= 0) url = url.substring(0, slash);
  int q = url.indexOf('?');
  if (q >= 0) url = url.substring(0, q);
  int hash = url.indexOf('#');
  if (hash >= 0) url = url.substring(0, hash);
  if (url.startsWith("www.")) url.remove(0, 4);
  return url;
}

int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

String urlDecode(String value) {
  value.replace("+", " ");
  String out;
  out.reserve(value.length());
  for (size_t i = 0; i < value.length(); ++i) {
    char c = value[i];
    if (c == '%' && i + 2 < value.length()) {
      int hi = hexNibble(value[i + 1]);
      int lo = hexNibble(value[i + 2]);
      if (hi >= 0 && lo >= 0) {
        out += static_cast<char>((hi << 4) | lo);
        i += 2;
        continue;
      }
    }
    out += c;
  }
  return out;
}

String queryValue(const String& text, const String& key) {
  int start = text.indexOf(key + "=");
  if (start < 0) return String();
  start += key.length() + 1;
  int end = text.indexOf('&', start);
  String value = end < 0 ? text.substring(start) : text.substring(start, end);
  return urlDecode(value);
}

String normalizeTotpSecret(String raw) {
  raw.trim();
  if (raw.isEmpty()) return String();

  if (raw.startsWith("otpauth://")) {
    raw = queryValue(raw, "secret");
  }

  raw.replace(" ", "");
  raw.replace("-", "");
  raw.replace("\r", "");
  raw.replace("\n", "");
  raw.toUpperCase();

  if (raw.isEmpty()) return String();
  for (size_t i = 0; i < raw.length(); ++i) {
    char c = raw[i];
    bool valid = (c >= 'A' && c <= 'Z') || (c >= '2' && c <= '7') || c == '=';
    if (!valid) return String();
  }
  return raw;
}

char detectDelimiter(const String& text) {
  size_t comma = 0;
  size_t semicolon = 0;
  size_t tab = 0;
  bool inQuotes = false;
  for (size_t i = 0; i < text.length(); ++i) {
    char c = text[i];
    if (c == '"') {
      if (inQuotes && i + 1 < text.length() && text[i + 1] == '"') {
        ++i;
      } else {
        inQuotes = !inQuotes;
      }
      continue;
    }
    if (!inQuotes) {
      if (c == '\n' || c == '\r') break;
      if (c == ',') comma++;
      else if (c == ';') semicolon++;
      else if (c == '\t') tab++;
    }
  }
  if (tab > comma && tab >= semicolon) return '\t';
  if (semicolon > comma) return ';';
  return ',';
}

bool parseCsvRows(const String& text, std::vector<Row>& rows) {
  rows.clear();
  Row row;
  String cell;
  bool inQuotes = false;
  char delimiter = detectDelimiter(text);

  for (size_t i = 0; i < text.length(); ++i) {
    char c = text[i];
    if (inQuotes) {
      if (c == '"') {
        if (i + 1 < text.length() && text[i + 1] == '"') {
          cell += '"';
          ++i;
        } else {
          inQuotes = false;
        }
      } else {
        cell += c;
      }
      continue;
    }

    if (c == '"') {
      inQuotes = true;
    } else if (c == delimiter) {
      row.push_back(cell);
      cell = "";
    } else if (c == '\n') {
      row.push_back(cell);
      cell = "";
      rows.push_back(row);
      row.clear();
    } else if (c == '\r') {
      continue;
    } else {
      cell += c;
    }
  }

  if (inQuotes) return false;
  if (!cell.isEmpty() || !row.empty()) {
    row.push_back(cell);
    rows.push_back(row);
  }
  return !rows.empty();
}

struct HeaderMap {
  int name = -1;
  int site = -1;
  int user = -1;
  int pass = -1;
  int totp = -1;
  int notes = -1;
};

void fillMissing(HeaderMap& m, const Row& header, CsvImportKind kind) {
  if (kind == CsvImportKind::Bitwarden) {
    if (m.name < 0) m.name = findHeader(header, {"name"});
    if (m.site < 0) m.site = findHeader(header, {"loginuri", "loginuris"});
    if (m.user < 0) m.user = findHeader(header, {"loginusername"});
    if (m.pass < 0) m.pass = findHeader(header, {"loginpassword"});
    if (m.totp < 0) m.totp = findHeader(header, {"logintotp", "totp"});
    if (m.notes < 0) m.notes = findHeader(header, {"notes", "note"});
  } else if (kind == CsvImportKind::OnePassword) {
    if (m.name < 0) m.name = findHeader(header, {"title", "name"});
    if (m.site < 0) m.site = findHeader(header, {"website", "url", "loginurl"});
    if (m.user < 0) m.user = findHeader(header, {"username", "email"});
    if (m.pass < 0) m.pass = findHeader(header, {"password"});
    if (m.totp < 0) m.totp = findHeader(header, {"onetimepassword", "totp", "otpauth"});
    if (m.notes < 0) m.notes = findHeader(header, {"notes", "note"});
  } else if (kind == CsvImportKind::Apple) {
    if (m.name < 0) m.name = findHeader(header, {"title", "name"});
    if (m.site < 0) m.site = findHeader(header, {"url", "website"});
    if (m.user < 0) m.user = findHeader(header, {"username", "accountusername", "email"});
    if (m.pass < 0) m.pass = findHeader(header, {"password"});
    if (m.totp < 0) m.totp = findHeader(header, {"otpauth", "otpauthuri", "onetimepassword", "verificationcode"});
    if (m.notes < 0) m.notes = findHeader(header, {"notes", "note"});
  } else if (kind == CsvImportKind::Chrome || kind == CsvImportKind::Generic) {
    if (m.name < 0) m.name = findHeader(header, {"name", "title"});
    if (m.site < 0) m.site = findHeader(header, {"url", "website", "site"});
    if (m.user < 0) m.user = findHeader(header, {"username", "user", "email"});
    if (m.pass < 0) m.pass = findHeader(header, {"password", "pass"});
    if (m.totp < 0) m.totp = findHeader(header, {"totp", "otpauth", "otpauthuri"});
    if (m.notes < 0) m.notes = findHeader(header, {"notes", "note"});
  }
}

HeaderMap mapHeaders(const Row& header, CsvImportKind kind) {
  HeaderMap m;
  for (size_t i = 0; i < header.size(); ++i) {
    String h = normalizeHeader(header[i]);
    if (m.name < 0 && hasAny(h, {"name", "title", "itemname", "account", "accountname", "loginname"})) m.name = i;
    else if (m.site < 0 && hasAny(h, {"url", "website", "websiteurl", "loginuri", "loginuris", "uri", "site", "loginurl"})) m.site = i;
    else if (m.user < 0 && hasAny(h, {"username", "user", "loginusername", "email", "accountusername"})) m.user = i;
    else if (m.pass < 0 && hasAny(h, {"password", "pass", "loginpassword", "accountpassword"})) m.pass = i;
    else if (m.totp < 0 && hasAny(h, {"totp", "logintotp", "otpauth", "otpauthuri", "onetimepassword", "verificationcode", "onetimecode"})) m.totp = i;
    else if (m.notes < 0 && hasAny(h, {"note", "notes", "memo"})) m.notes = i;
  }
  fillMissing(m, header, kind);
  return m;
}

String detectFormat(const Row& header, CsvImportKind selectedKind) {
  if (selectedKind != CsvImportKind::Auto) return String(csvImportKindLabel(selectedKind));

  bool hasLoginUri = false;
  bool hasLoginUser = false;
  bool hasLoginPass = false;
  bool hasOtpAuth = false;
  bool hasTitle = false;
  bool hasUrl = false;
  bool hasName = false;

  for (const String& raw : header) {
    String h = normalizeHeader(raw);
    if (h == "loginuri" || h == "loginuris") hasLoginUri = true;
    if (h == "loginusername") hasLoginUser = true;
    if (h == "loginpassword") hasLoginPass = true;
    if (h == "otpauth" || h == "otpauthuri" || h == "logintotp") hasOtpAuth = true;
    if (h == "title") hasTitle = true;
    if (h == "url") hasUrl = true;
    if (h == "name") hasName = true;
  }

  if (hasLoginUri && hasLoginUser && hasLoginPass) return "Bitwarden";
  if (hasTitle && hasOtpAuth) return "1Password / Apple style";
  if (hasName && hasUrl) return "Chrome/Google style";
  if (hasUrl) return "Generic URL/username/password";
  return "Generic CSV";
}

String chooseName(const String& name, const String& site, const String& user, size_t rowIndex) {
  String trimmedName = trimCopy(name);
  if (!trimmedName.isEmpty()) return trimmedName;
  String host = hostnameFromUrl(site);
  if (!host.isEmpty()) return host;
  if (!user.isEmpty()) return user;
  return "Imported " + String(rowIndex + 1);
}

uint8_t chooseMode(const String& user, const String& pass, const String& totp) {
  if (!user.isEmpty() && !pass.isEmpty()) return static_cast<uint8_t>(SendMode::UsernameTabPassword);
  if (!pass.isEmpty()) return static_cast<uint8_t>(SendMode::Password);
  if (!totp.isEmpty()) return static_cast<uint8_t>(SendMode::TotpOnly);
  return static_cast<uint8_t>(SendMode::Username);
}

bool appendEntry(const Row& row, const HeaderMap& map, CsvImportReport& report) {
  String name = extractField(row, map.name);
  String site = extractField(row, map.site);
  String user = extractField(row, map.user);
  String pass = extractField(row, map.pass);
  String totp = normalizeTotpSecret(extractField(row, map.totp));
  if (totp.isEmpty() && map.notes >= 0) {
    String notes = extractField(row, map.notes);
    int pos = notes.indexOf("otpauth://");
    if (pos >= 0) totp = normalizeTotpSecret(notes.substring(pos));
  }

  if (name.isEmpty() && site.isEmpty() && user.isEmpty() && pass.isEmpty() && totp.isEmpty()) {
    report.skippedRows++;
    return true;
  }
  if (user.isEmpty() && pass.isEmpty() && totp.isEmpty()) {
    report.skippedRows++;
    return true;
  }

  VaultEntry entry = {};
  safeCopy(entry.name, chooseName(name, site, user, report.parsedRows).substring(0, kMaxNameLen - 1), sizeof(entry.name));
  safeCopy(entry.site, hostnameFromUrl(site), sizeof(entry.site));
  safeCopy(entry.username, user, sizeof(entry.username));
  safeCopy(entry.password, pass, sizeof(entry.password));
  safeCopy(entry.totpSecret, totp, sizeof(entry.totpSecret));
  entry.favorite = false;
  entry.sendMode = chooseMode(user, pass, totp);
  report.entries.push_back(entry);
  report.parsedRows++;
  return true;
}

}  // namespace

const char* csvImportKindLabel(CsvImportKind kind) {
  switch (kind) {
    case CsvImportKind::Auto: return "Auto";
    case CsvImportKind::Chrome: return "Chrome / Google";
    case CsvImportKind::Apple: return "Apple Passwords";
    case CsvImportKind::OnePassword: return "1Password";
    case CsvImportKind::Bitwarden: return "Bitwarden";
    case CsvImportKind::Generic: return "Generic CSV";
    default: return "Auto";
  }
}

bool parseImportedCsv(const String& csvText, CsvImportKind kind, CsvImportReport& report, String& errorOut) {
  report = CsvImportReport{};
  String text = csvText;
  text.trim();
  if (text.isEmpty()) {
    errorOut = "CSV text is empty.";
    return false;
  }
  if (text.length() > kMaxCsvImportBytes) {
    errorOut = "CSV is too large for this device. Split the export and import fewer rows.";
    return false;
  }
  if (text.startsWith("\xEF\xBB\xBF")) text.remove(0, 3);

  std::vector<Row> rows;
  if (!parseCsvRows(text, rows)) {
    errorOut = "Failed to parse CSV. Check quotes and commas.";
    return false;
  }
  if (rows.empty()) {
    errorOut = "CSV file does not contain data.";
    return false;
  }

  size_t startRow = 1;
  const Row& header = rows.front();
  HeaderMap headerMap = mapHeaders(header, kind);
  report.detectedFormat = detectFormat(header, kind);

  bool recognizedHeader = headerMap.user >= 0 || headerMap.pass >= 0 || headerMap.totp >= 0;
  if (!recognizedHeader && kind == CsvImportKind::Generic && header.size() >= 3) {
    headerMap.site = 0;
    headerMap.user = 1;
    headerMap.pass = 2;
    headerMap.name = header.size() >= 4 ? 3 : -1;
    startRow = 0;
    report.detectedFormat = "Headerless Generic CSV";
  }

  if (!recognizedHeader && startRow != 0) {
    errorOut = "Could not detect username/password/TOTP columns in the CSV header.";
    return false;
  }
  if (rows.size() <= startRow) {
    errorOut = "CSV file does not contain data rows.";
    return false;
  }

  for (size_t i = startRow; i < rows.size(); ++i) {
    if (report.entries.size() >= kMaxEntries) {
      errorOut = "Import reached the device account limit. Split the CSV or raise kMaxEntries.";
      return false;
    }
    appendEntry(rows[i], headerMap, report);
  }

  if (report.entries.empty()) {
    errorOut = "No usable rows were found in the CSV.";
    return false;
  }
  errorOut = "";
  return true;
}

}  // namespace drp


// ===== UiRenderer.cpp =====
#include <ctype.h>

namespace drp {

namespace {
uint16_t blend565(uint16_t a, uint16_t b, uint8_t amount) {
  uint8_t ar = ((a >> 11) & 0x1F) << 3;
  uint8_t ag = ((a >> 5) & 0x3F) << 2;
  uint8_t ab = (a & 0x1F) << 3;
  uint8_t br = ((b >> 11) & 0x1F) << 3;
  uint8_t bg = ((b >> 5) & 0x3F) << 2;
  uint8_t bb = (b & 0x1F) << 3;
  uint8_t rr = ar + (((int)br - ar) * amount) / 255;
  uint8_t rg = ag + (((int)bg - ag) * amount) / 255;
  uint8_t rb = ab + (((int)bb - ab) * amount) / 255;
  return ((rr & 0xF8) << 8) | ((rg & 0xFC) << 3) | (rb >> 3);
}

String fitText(const String& in, size_t maxLen) {
  if (in.length() <= maxLen) return in;
  if (maxLen < 4) return in.substring(0, maxLen);
  return in.substring(0, maxLen - 3) + "...";
}

String totpDisplay(const char* code) {
  String raw = code ? String(code) : String();
  if (raw.length() == 6) return raw.substring(0, 3) + " " + raw.substring(3);
  return raw;
}
}  // namespace

UiRenderer::UiRenderer() : colors_(getTheme(0)) {}

void UiRenderer::begin() {
  tft_.init();
  tft_.setRotation(kTftRotation);
  tft_.setTextWrap(false, false);
  drawBackdrop();
}

TFT_eSPI& UiRenderer::tft() { return tft_; }

void UiRenderer::setTheme(uint8_t themeIndex) { colors_ = getTheme(themeIndex); }

void UiRenderer::drawBackdrop() {
  int w = tft_.width();
  int h = tft_.height();
  for (int y = 0; y < h; ++y) {
    uint8_t amount = (y * 96) / (h > 1 ? (h - 1) : 1);
    tft_.drawFastHLine(0, y, w, blend565(colors_.bg, colors_.panelAlt, amount));
  }
  tft_.fillCircle(w - 16, 16, 22, blend565(colors_.accent2, colors_.bg, 72));
  tft_.fillCircle(18, h - 14, 18, blend565(colors_.accent, colors_.bg, 70));
}

void UiRenderer::drawToast(const String& text) {
  if (text.isEmpty()) return;
  String msg = fitText(text, 40);
  int bubbleW = min(tft_.width() - 30, int(msg.length()) * 6 + 22);
  int x = (tft_.width() - bubbleW) / 2;
  int y = tft_.height() - 43;
  tft_.fillRoundRect(x, y, bubbleW, 17, 8, colors_.panelAlt);
  tft_.drawRoundRect(x, y, bubbleW, 17, 8, colors_.accent);
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.text, colors_.panelAlt);
  tft_.setCursor(x + 10, y + 5);
  tft_.print(msg);
}

void UiRenderer::drawStepDots(uint8_t total, uint8_t active, int y) {
  int spacing = 14;
  int startX = (tft_.width() - ((total - 1) * spacing + 8)) / 2;
  for (uint8_t i = 0; i < total; ++i) {
    int x = startX + i * spacing;
    if (i == active) {
      tft_.fillCircle(x, y, 4, colors_.accent);
      tft_.drawCircle(x, y, 5, colors_.text);
    } else {
      tft_.fillCircle(x, y, 3, colors_.border);
    }
  }
}

void UiRenderer::drawTopBar(const char* title, const UiStatus& status) {
  int w = tft_.width();
  tft_.fillRoundRect(8, 5, w - 16, 18, 9, colors_.panelAlt);
  tft_.drawRoundRect(8, 5, w - 16, 18, 9, colors_.border);
  tft_.fillRoundRect(12, 8, 4, 12, 2, status.locked ? colors_.danger : colors_.accent);
  tft_.setTextColor(colors_.text, colors_.panelAlt);
  tft_.setTextSize(1);
  tft_.setCursor(22, 10);
  tft_.print(fitText(String(title), 18));

  int x = w - 12;
  auto badge = [&](const char* label, uint16_t bg, uint16_t fg) {
    int bw = strlen(label) * 6 + 10;
    x -= bw;
    if (x < 114) return;
    tft_.fillRoundRect(x, 8, bw, 12, 5, bg);
    tft_.setTextColor(fg, bg);
    tft_.setCursor(x + 5, 10);
    tft_.print(label);
    x -= 4;
  };

  if (status.portalActive) badge("NET", colors_.accent2, TFT_BLACK);
  if (status.bleAvailable) badge(status.bleConnected ? "BLE" : "BT", status.bleConnected ? colors_.success : colors_.panel, colors_.text);
  switch (status.hidMode) {
    case HidMode::UsbOnly: badge("USB", colors_.accent, TFT_BLACK); break;
    case HidMode::BleOnly: badge("BLE", colors_.accent, TFT_BLACK); break;
    case HidMode::UsbAndBle: badge("DUAL", colors_.accent, TFT_BLACK); break;
  }
  badge(status.timeValid ? "TIME" : "NO-T", status.timeValid ? colors_.success : colors_.danger, TFT_BLACK);
}

void UiRenderer::drawFooter(const char* left, const char* right) {
  int y = tft_.height() - 19;
  tft_.fillRoundRect(8, y, tft_.width() - 16, 15, 7, colors_.panelAlt);
  tft_.drawRoundRect(8, y, tft_.width() - 16, 15, 7, colors_.border);
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.muted, colors_.panelAlt);
  tft_.setCursor(14, y + 4);
  tft_.print(fitText(String(left), 20));
  int rw = min(tft_.width() - 32, int(strlen(right)) * 6);
  tft_.setCursor(tft_.width() - rw - 14, y + 4);
  tft_.print(fitText(String(right), 22));
}

void UiRenderer::fillCard(int x, int y, int w, int h, bool selected) {
  uint16_t fill = selected ? blend565(colors_.selection, colors_.accent2, 28) : colors_.panel;
  uint16_t border = selected ? colors_.accent : colors_.border;
  tft_.fillRoundRect(x, y, w, h, 12, fill);
  tft_.drawRoundRect(x, y, w, h, 12, border);
  tft_.drawFastHLine(x + 10, y + 7, w > 20 ? w - 20 : w, blend565(fill, TFT_WHITE, 24));
  if (selected) {
    tft_.fillRoundRect(x + 3, y + 3, 5, h - 6, 3, colors_.accent);
    tft_.fillCircle(x + w - 11, y + 10, 3, colors_.accent2);
  }
}

void UiRenderer::drawWrappedText(const String& text, int x, int y, int w, uint8_t size, uint16_t color) {
  tft_.setTextSize(size);
  tft_.setTextColor(color, colors_.panel);
  String line;
  int cursorY = y;
  for (size_t i = 0; i < text.length(); ++i) {
    line += text[i];
    if (text[i] == ' ' || i == text.length() - 1) {
      if ((int)line.length() * 6 * size > w) {
        int split = line.lastIndexOf(' ');
        String out = split > 0 ? line.substring(0, split) : line;
        tft_.setCursor(x, cursorY);
        tft_.print(out);
        cursorY += 8 * size + 2;
        line = split > 0 ? line.substring(split + 1) : String();
      }
    }
  }
  if (!line.isEmpty()) {
    tft_.setCursor(x, cursorY);
    tft_.print(line);
  }
}

void UiRenderer::drawLabelValue(int x, int y, const char* label, const String& value, uint16_t valueColor, uint16_t bgColor) {
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.muted, bgColor);
  tft_.setCursor(x, y);
  tft_.print(label);
  tft_.setTextColor(valueColor, bgColor);
  tft_.setCursor(x + 72, y);
  tft_.print(value);
}

void UiRenderer::boot(const char* deviceName) {
  drawBackdrop();
  int w = tft_.width();
  int h = tft_.height();
  fillCard(14, 14, w - 28, h - 28, true);
  tft_.fillCircle(44, 46, 20, colors_.accent);
  tft_.drawCircle(44, 46, 23, colors_.accent2);
  tft_.setTextColor(TFT_BLACK, colors_.accent);
  tft_.setTextSize(2);
  tft_.setCursor(32, 39);
  tft_.print("DP");
  tft_.setTextColor(colors_.accent, colors_.selection);
  tft_.setTextSize(1);
  tft_.setCursor(74, 29);
  tft_.print("DR. PASSWORDS");
  tft_.setTextColor(colors_.text, colors_.selection);
  tft_.setTextSize(2);
  tft_.setCursor(74, 46);
  tft_.print(fitText(deviceName ? String(deviceName) : String("Device"), 18));
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setCursor(28, 84);
  tft_.print("Enterprise-grade local vault");
  tft_.drawRoundRect(28, 104, w - 56, 10, 5, colors_.border);
  tft_.fillRoundRect(30, 106, w - 110, 6, 3, colors_.accent);
  tft_.fillRoundRect(w - 76, 106, 20, 6, 3, colors_.accent2);
  tft_.setCursor(28, 126);
  tft_.print("FW ");
  tft_.print(kFirmwareVersion);
  tft_.print(" | ");
  tft_.print(DRP_PROFILE_NAME);
}


String UiRenderer::serviceKeyForEntry(const VaultEntry& entry) {
  String source = hostLabel(entry.site);
  if (source.isEmpty() && entry.name[0]) source = String(entry.name);
  if (source.isEmpty() && entry.username[0]) {
    String u = entry.username;
    int at = u.indexOf('@');
    source = at >= 0 ? u.substring(at + 1) : u;
  }
  source.toLowerCase();
  source.replace("https://", "");
  source.replace("http://", "");
  if (source.startsWith("www.")) source.remove(0, 4);

  if (source.indexOf("google") >= 0 || source.indexOf("gmail") >= 0 || source.indexOf("youtube") >= 0) return "google";
  if (source.indexOf("apple") >= 0 || source.indexOf("icloud") >= 0) return "apple";
  if (source.indexOf("microsoft") >= 0 || source.indexOf("outlook") >= 0 || source.indexOf("hotmail") >= 0 || source.indexOf("live.com") >= 0 || source.indexOf("office") >= 0 || source.indexOf("xbox") >= 0) return "microsoft";
  if (source.indexOf("facebook") >= 0 || source.indexOf("fb.com") >= 0) return "facebook";
  if (source.indexOf("instagram") >= 0) return "instagram";
  if (source == "x.com" || source.indexOf("twitter") >= 0) return "x";
  if (source.indexOf("github") >= 0) return "github";
  if (source.indexOf("gitlab") >= 0) return "gitlab";
  if (source.indexOf("telegram") >= 0 || source.indexOf("t.me") >= 0) return "telegram";
  if (source.indexOf("discord") >= 0) return "discord";
  if (source.indexOf("amazon") >= 0 || source.indexOf("aws") >= 0) return "amazon";
  if (source.indexOf("paypal") >= 0) return "paypal";
  if (source.indexOf("netflix") >= 0) return "netflix";
  if (source.indexOf("spotify") >= 0) return "spotify";
  if (source.indexOf("linkedin") >= 0) return "linkedin";
  if (source.indexOf("reddit") >= 0) return "reddit";
  if (source.indexOf("tiktok") >= 0) return "tiktok";
  if (source.indexOf("dropbox") >= 0) return "dropbox";
  if (source.indexOf("slack") >= 0) return "slack";
  if (source.indexOf("notion") >= 0) return "notion";
  if (source.indexOf("figma") >= 0) return "figma";
  if (source.indexOf("openai") >= 0 || source.indexOf("chatgpt") >= 0) return "openai";
  if (source.indexOf("cloudflare") >= 0) return "cloudflare";
  if (source.indexOf("bitwarden") >= 0) return "bitwarden";
  if (source.indexOf("1password") >= 0) return "1password";

  int slash = source.indexOf('/');
  if (slash >= 0) source = source.substring(0, slash);
  int dotCount = 0;
  for (size_t i = 0; i < source.length(); ++i) if (source[i] == '.') dotCount++;
  if (dotCount > 0) {
    int lastDot = source.lastIndexOf('.');
    int prevDot = lastDot > 0 ? source.lastIndexOf('.', lastDot - 1) : -1;
    String tld2 = prevDot >= 0 ? source.substring(prevDot + 1, lastDot) : "";
    if (prevDot >= 0 && source.substring(lastDot + 1).length() == 2 &&
        (tld2 == "co" || tld2 == "com" || tld2 == "org" || tld2 == "net" || tld2 == "gov" || tld2 == "ac")) {
      int p2 = prevDot > 0 ? source.lastIndexOf('.', prevDot - 1) : -1;
      source = source.substring(p2 + 1, prevDot);
    } else {
      source = source.substring(prevDot + 1, lastDot);
    }
  }
  String key;
  for (size_t i = 0; i < source.length(); ++i) {
    char c = source[i];
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) key += c;
  }
  if (key.isEmpty()) key = "account";
  return key;
}

const char* UiRenderer::serviceGlyphForKey(const String& key) {
  if (key == "google") return "G";
  if (key == "apple") return "A";
  if (key == "microsoft") return "MS";
  if (key == "facebook") return "f";
  if (key == "instagram") return "IG";
  if (key == "x") return "X";
  if (key == "github") return "GH";
  if (key == "gitlab") return "GL";
  if (key == "telegram") return "TG";
  if (key == "discord") return "DS";
  if (key == "amazon") return "a";
  if (key == "paypal") return "PP";
  if (key == "netflix") return "N";
  if (key == "spotify") return "S";
  if (key == "linkedin") return "in";
  if (key == "reddit") return "rd";
  if (key == "tiktok") return "TT";
  if (key == "dropbox") return "DB";
  if (key == "slack") return "SL";
  if (key == "notion") return "N";
  if (key == "figma") return "F";
  if (key == "openai") return "AI";
  if (key == "cloudflare") return "CF";
  if (key == "bitwarden") return "BW";
  if (key == "1password") return "1P";
  return "?";
}

uint16_t UiRenderer::serviceColorForKey(const String& key) {
  if (key == "google") return tft_.color565(66, 133, 244);
  if (key == "apple") return tft_.color565(20, 20, 24);
  if (key == "microsoft") return tft_.color565(0, 164, 239);
  if (key == "facebook") return tft_.color565(24, 119, 242);
  if (key == "instagram") return tft_.color565(225, 48, 108);
  if (key == "x") return tft_.color565(10, 10, 10);
  if (key == "github") return tft_.color565(36, 41, 47);
  if (key == "gitlab") return tft_.color565(252, 109, 38);
  if (key == "telegram") return tft_.color565(42, 171, 238);
  if (key == "discord") return tft_.color565(88, 101, 242);
  if (key == "amazon") return tft_.color565(255, 153, 0);
  if (key == "paypal") return tft_.color565(0, 69, 124);
  if (key == "netflix") return tft_.color565(229, 9, 20);
  if (key == "spotify") return tft_.color565(30, 215, 96);
  if (key == "linkedin") return tft_.color565(10, 102, 194);
  if (key == "reddit") return tft_.color565(255, 69, 0);
  if (key == "tiktok") return tft_.color565(0, 242, 234);
  if (key == "dropbox") return tft_.color565(0, 97, 255);
  if (key == "slack") return tft_.color565(74, 21, 75);
  if (key == "notion") return tft_.color565(245, 245, 245);
  if (key == "figma") return tft_.color565(162, 89, 255);
  if (key == "openai") return tft_.color565(16, 163, 127);
  if (key == "cloudflare") return tft_.color565(243, 128, 32);
  if (key == "bitwarden") return tft_.color565(23, 92, 219);
  if (key == "1password") return tft_.color565(0, 122, 255);
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < key.length(); ++i) {
    h ^= static_cast<uint8_t>(key[i]);
    h *= 16777619u;
  }
  const uint8_t palette[][3] = {{88,213,255},{126,231,135},{251,191,36},{167,139,250},{251,113,133},{52,211,153},{249,115,22}};
  uint8_t idx = h % (sizeof(palette) / sizeof(palette[0]));
  return tft_.color565(palette[idx][0], palette[idx][1], palette[idx][2]);
}

void UiRenderer::drawServiceIcon(const VaultEntry& entry, int x, int y, int size, bool selected) {
  String key = serviceKeyForEntry(entry);
  uint16_t bg = serviceColorForKey(key);
  const char* glyph = serviceGlyphForKey(key);
  if (glyph[0] == '?' && entry.name[0]) {
    static char fallback[3];
    fallback[0] = toupper(entry.name[0]);
    fallback[1] = '\0';
    glyph = fallback;
  }
  tft_.fillRoundRect(x, y, size, size, size / 4, bg);
  tft_.drawRoundRect(x, y, size, size, size / 4, selected ? colors_.accent : colors_.border);
  uint16_t fg = (key == "notion" || key == "amazon" || key == "spotify" || key == "tiktok") ? TFT_BLACK : TFT_WHITE;
  tft_.setTextColor(fg, bg);
  int len = strlen(glyph);
  uint8_t textSize = (len == 1 && size >= 26) ? 2 : 1;
  tft_.setTextSize(textSize);
  int tw = len * 6 * textSize;
  int th = 8 * textSize;
  tft_.setCursor(x + (size - tw) / 2, y + (size - th) / 2 + 1);
  tft_.print(glyph);
}


void UiRenderer::drawOnboarding(const String& pinBuffer, bool confirmStage, const String& message) {
  drawBackdrop();
  UiStatus dummy;
  dummy.locked = true;
  dummy.timeValid = true;
  drawTopBar("FIRST SETUP", dummy);
  fillCard(14, 32, tft_.width() - 28, 110, true);
  tft_.setTextColor(colors_.accent, colors_.selection);
  tft_.setTextSize(1);
  tft_.setCursor(28, 42);
  tft_.print(confirmStage ? "STEP 2 OF 2" : "STEP 1 OF 2");
  tft_.setTextColor(colors_.text, colors_.selection);
  tft_.setTextSize(2);
  tft_.setCursor(28, 56);
  tft_.print(confirmStage ? "Confirm PIN" : "Create secure PIN");
  tft_.setTextSize(4);
  tft_.setCursor(28, 76);
  for (uint8_t i = 0; i < kPinLength; ++i) {
    tft_.print(i < pinBuffer.length() ? '*' : '_');
    tft_.print(' ');
  }
  tft_.setTextSize(1);
  tft_.setTextColor(message.length() ? colors_.accent2 : colors_.muted, colors_.selection);
  tft_.setCursor(28, 102);
  tft_.print(fitText(message.length() ? message : String(confirmStage ? "Re-enter the same PIN to finish." : "Avoid repeated or sequential digits."), 42));
  drawStepDots(2, confirmStage ? 1 : 0, 122);
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setCursor(28, 132);
  tft_.print("No default PIN. Portal opens after setup.");
  drawFooter("OK:+ / hold continue", "BACK:next / hold clear");
}


void UiRenderer::drawLockScreen(const String& pinBuffer, uint8_t attemptsLeft, bool penaltyActive) {
  drawBackdrop();
  UiStatus dummy;
  dummy.locked = true;
  dummy.timeValid = true;
  drawTopBar("LOCKED", dummy);
  fillCard(16, 34, tft_.width() - 32, 100, true);
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setTextSize(1);
  tft_.setCursor(30, 44);
  tft_.print("Vault protection");
  tft_.setTextColor(colors_.text, colors_.selection);
  tft_.setTextSize(2);
  tft_.setCursor(30, 57);
  tft_.print("Enter PIN");
  tft_.setTextSize(4);
  tft_.setCursor(30, 76);
  for (uint8_t i = 0; i < kPinLength; ++i) {
    tft_.print(i < pinBuffer.length() ? '*' : '_');
    tft_.print(' ');
  }
  tft_.setTextSize(1);
  tft_.setTextColor(penaltyActive ? colors_.danger : colors_.muted, colors_.selection);
  tft_.setCursor(30, 108);
  tft_.print(penaltyActive ? "Retry paused after wrong PINs" : "OK changes digit | BACK adds next digit");
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setCursor(30, 122);
  tft_.print("Attempts left: ");
  tft_.print(attemptsLeft);
  drawFooter("OK:+ / hold unlock", "BACK:next / hold clear");
}

void UiRenderer::drawHome(const DeviceSettings& settings, const UiStatus& status, const VaultEntry* heroEntry, const char* quickItems[5], uint8_t selected) {
  static const char* tags[] = {"FAV", "ALL", "OTP", "CFG", "NET"};
  drawBackdrop();
  drawTopBar(settings.deviceName, status);
  fillCard(10, 30, tft_.width() - 20, 48, false);
  int textX = 22;
  if (heroEntry) {
    drawServiceIcon(*heroEntry, 18, 39, 28, false);
    textX = 56;
  }
  tft_.setTextColor(colors_.muted, colors_.panel);
  tft_.setTextSize(1);
  tft_.setCursor(textX, 39);
  tft_.print(heroEntry ? "Ready to launch favorite" : "Vault is ready");
  tft_.setTextColor(colors_.text, colors_.panel);
  tft_.setTextSize(2);
  tft_.setCursor(textX, 51);
  tft_.print(heroEntry ? fitText(String(heroEntry->name), 18) : "Add via portal");
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.muted, colors_.panel);
  tft_.setCursor(textX, 66);
  if (heroEntry) {
    String site = hostLabel(heroEntry->site);
    if (!site.isEmpty()) {
      tft_.print(fitText(site, 15));
      tft_.print("  ");
    }
    tft_.print(fitText(maskSecret(heroEntry->username), 16));
  } else {
    tft_.print("Open portal or import CSV");
  }
  tft_.fillRoundRect(tft_.width() - 54, 40, 34, 14, 7, colors_.panelAlt);
  tft_.drawRoundRect(tft_.width() - 54, 40, 34, 14, 7, colors_.border);
  tft_.setCursor(tft_.width() - 46, 44);
  tft_.setTextColor(colors_.accent, colors_.panelAlt);
  tft_.print(String(selected + 1) + "/5");
  int y = 82;
  for (uint8_t i = 0; i < 5; ++i) {
    bool isSel = i == selected;
    fillCard(10, y + i * 13, tft_.width() - 20, 12, isSel);
    tft_.fillRoundRect(20, y + 2 + i * 13, 28, 8, 4, isSel ? colors_.accent : colors_.panelAlt);
    tft_.setTextColor(isSel ? TFT_BLACK : colors_.muted, isSel ? colors_.accent : colors_.panelAlt);
    tft_.setTextSize(1);
    tft_.setCursor(24, y + 4 + i * 13);
    tft_.print(tags[i]);
    tft_.setTextColor(isSel ? colors_.accent : colors_.text, isSel ? colors_.selection : colors_.panel);
    tft_.setCursor(56, y + 4 + i * 13);
    tft_.print(fitText(String(quickItems[i]), 24));
  }
  drawFooter("OK:next / hold open", "BACK:prev / hold lock");
  drawToast(status.toast);
}

void UiRenderer::drawList(const char* title, const UiStatus& status, const VaultEntry* entries, const int* indices, uint16_t visibleCount, uint16_t selected) {
  drawBackdrop();
  drawTopBar(title, status);
  if (visibleCount == 0 || !entries) {
    fillCard(18, 44, tft_.width() - 36, 74, false);
    tft_.setTextColor(colors_.accent, colors_.panel);
    tft_.setTextSize(2);
    tft_.setCursor(34, 66);
    tft_.print("No accounts");
    tft_.setTextColor(colors_.muted, colors_.panel);
    tft_.setTextSize(1);
    tft_.setCursor(34, 90);
    tft_.print("Use portal or CSV import");
    drawFooter("Use portal to add", "BACK hold:home");
    drawToast(status.toast);
    return;
  }
  tft_.fillRoundRect(tft_.width() - 56, 27, 40, 14, 7, colors_.panelAlt);
  tft_.drawRoundRect(tft_.width() - 56, 27, 40, 14, 7, colors_.border);
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.accent, colors_.panelAlt);
  tft_.setCursor(tft_.width() - 48, 31);
  tft_.print(String(selected + 1) + "/" + String(visibleCount));
  uint16_t start = 0;
  if (selected > 3) start = selected - 3;
  for (uint16_t i = 0; i < 4 && (start + i) < visibleCount; ++i) {
    int idx = indices[start + i];
    bool isSel = (start + i) == selected;
    fillCard(10, 44 + i * 25, tft_.width() - 20, 22, isSel);
    drawServiceIcon(entries[idx], 18, 46 + i * 25, 18, isSel);
    tft_.setTextColor(isSel ? colors_.accent : colors_.text, isSel ? colors_.selection : colors_.panel);
    tft_.setTextSize(1);
    tft_.setCursor(44, 49 + i * 25);
    tft_.print(fitText(String(entries[idx].name), 24));
    tft_.setTextColor(colors_.muted, isSel ? colors_.selection : colors_.panel);
    tft_.setCursor(44, 59 + i * 25);
    String meta = hostLabel(entries[idx].site);
    if (!meta.isEmpty()) meta += "  ";
    meta += maskSecret(entries[idx].username);
    tft_.print(fitText(meta, 33));
    if (entries[idx].favorite) {
      tft_.setCursor(tft_.width() - 47, 49 + i * 25);
      tft_.setTextColor(colors_.accent2, isSel ? colors_.selection : colors_.panel);
      tft_.print("*");
    }
    if (entries[idx].totpSecret[0]) {
      tft_.setCursor(tft_.width() - 33, 49 + i * 25);
      tft_.setTextColor(colors_.success, isSel ? colors_.selection : colors_.panel);
      tft_.print("2FA");
    }
  }
  drawFooter("OK:next / hold open", "BACK:prev / hold home");
  drawToast(status.toast);
}

void UiRenderer::drawActions(const UiStatus& status, const VaultEntry& entry, uint8_t selected) {
  static const char* items[] = {"Send username", "Send password", "Send both", "Show / Send TOTP", "Toggle favorite"};
  static const char* tags[] = {"USR", "PWD", "BOTH", "OTP", "FAV"};
  drawBackdrop();
  drawTopBar("ACTIONS", status);
  fillCard(10, 30, tft_.width() - 20, 34, false);
  drawServiceIcon(entry, 18, 36, 22, false);
  tft_.setTextColor(colors_.muted, colors_.panel);
  tft_.setTextSize(1);
  tft_.setCursor(50, 38);
  tft_.print(fitText(hostLabel(entry.site), 20));
  tft_.setTextColor(colors_.text, colors_.panel);
  tft_.setTextSize(2);
  tft_.setCursor(50, 48);
  tft_.print(fitText(String(entry.name), 20));
  for (uint8_t i = 0; i < 5; ++i) {
    bool isSel = i == selected;
    fillCard(10, 70 + i * 14, tft_.width() - 20, 13, isSel);
    tft_.fillRoundRect(20, 73 + i * 14, 34, 7, 4, isSel ? colors_.accent : colors_.panelAlt);
    tft_.setTextColor(isSel ? TFT_BLACK : colors_.muted, isSel ? colors_.accent : colors_.panelAlt);
    tft_.setCursor(24, 74 + i * 14);
    tft_.print(tags[i]);
    tft_.setTextColor(isSel ? colors_.accent : colors_.text, isSel ? colors_.selection : colors_.panel);
    tft_.setCursor(60, 74 + i * 14);
    tft_.print(fitText(String(items[i]), 24));
  }
  drawFooter("OK:next / hold run", "BACK:prev / hold back");
  drawToast(status.toast);
}

void UiRenderer::drawTotp(const UiStatus& status, const VaultEntry& entry, const char* code, uint8_t secondsRemaining) {
  drawBackdrop();
  drawTopBar("TOTP", status);
  fillCard(16, 34, tft_.width() - 32, 94, true);
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setTextSize(1);
  tft_.setCursor(30, 44);
  tft_.print(fitText(String(entry.name), 28));
  tft_.setTextColor(colors_.text, colors_.selection);
  tft_.setTextSize(4);
  tft_.setCursor(30, 66);
  tft_.print(totpDisplay(code && code[0] ? code : "------"));
  int barWidth = tft_.width() - 110;
  tft_.drawRoundRect(30, 106, barWidth + 4, 10, 5, colors_.border);
  int fill = map(secondsRemaining, 0, kTotpPeriodSec, 0, barWidth);
  if (fill > 0) tft_.fillRoundRect(32, 108, fill, 6, 3, secondsRemaining > 7 ? colors_.accent : colors_.danger);
  tft_.setTextSize(1);
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setCursor(tft_.width() - 66, 108);
  tft_.print(secondsRemaining);
  tft_.print(" sec");
  tft_.setCursor(30, 120);
  tft_.print("Hold OK to type this code");
  drawFooter("OK hold:send code", "BACK hold:back");
  drawToast(status.toast);
}

void UiRenderer::drawSettings(const UiStatus& status, const DeviceSettings& settings, uint8_t selected, bool bleSupported) {
  static const char* labels[] = {"Start secure portal", "Sync time now", "Toggle theme", "Cycle HID mode", "Lock now"};
  drawBackdrop();
  drawTopBar("SETTINGS", status);
  fillCard(10, 30, tft_.width() - 20, 42, false);
  drawLabelValue(22, 39, "Theme", String(settings.theme + 1), colors_.text, colors_.panel);
  drawLabelValue(22, 53, "Light", String(settings.brightness), colors_.text, colors_.panel);
  drawLabelValue(156, 39, "HID", String(hidModeLabel(static_cast<HidMode>(settings.hidMode))), colors_.text, colors_.panel);
  drawLabelValue(156, 53, "BLE", bleSupported ? String("ready") : String("off"), colors_.text, colors_.panel);
  for (uint8_t i = 0; i < 5; ++i) {
    bool isSel = i == selected;
    fillCard(10, 78 + i * 14, tft_.width() - 20, 13, isSel);
    tft_.setTextColor(isSel ? colors_.accent : colors_.text, isSel ? colors_.selection : colors_.panel);
    tft_.setCursor(22, 82 + i * 14);
    tft_.print(fitText(String(labels[i]), 29));
  }
  drawFooter("OK:next / hold apply", "BACK:prev / hold home");
  drawToast(status.toast);
}

void UiRenderer::drawPortal(const UiStatus& status, const DeviceSettings& settings, const String& portalPassword, const String& portalCode, const String& ip) {
  drawBackdrop();
  drawTopBar("PORTAL READY", status);
  fillCard(12, 30, tft_.width() - 24, 112, true);
  tft_.setTextColor(colors_.accent, colors_.selection);
  tft_.setTextSize(1);
  tft_.setCursor(24, 40);
  tft_.print("SECURE LOCAL ACCESS");
  tft_.setTextColor(colors_.text, colors_.selection);
  tft_.setTextSize(2);
  tft_.setCursor(24, 54);
  tft_.print(fitText(String(settings.apSsid), 20));
  drawLabelValue(24, 80, "AP pass", fitText(portalPassword, 18), colors_.text, colors_.selection);
  drawLabelValue(24, 94, "Code", portalCode, colors_.accent, colors_.selection);
  drawLabelValue(24, 108, "Open", fitText(ip, 18), colors_.text, colors_.selection);
  tft_.setTextColor(colors_.muted, colors_.selection);
  tft_.setTextSize(1);
  tft_.setCursor(24, 124);
  tft_.print("Auto-closes after timeout. Browser uses local code.");
  drawFooter("OK hold:type AP pass", "BACK hold:close portal");
  drawToast(status.toast);
}

void UiRenderer::drawMessage(const char* title, const char* body, bool success) {
  drawBackdrop();
  fillCard(22, 34, tft_.width() - 44, 96, true);
  tft_.fillCircle(42, 53, 10, success ? colors_.success : colors_.danger);
  tft_.setTextColor(TFT_BLACK, success ? colors_.success : colors_.danger);
  tft_.setTextSize(1);
  tft_.setCursor(39, 50);
  tft_.print(success ? "!" : "X");
  tft_.setTextColor(success ? colors_.success : colors_.danger, colors_.selection);
  tft_.setTextSize(2);
  tft_.setCursor(60, 46);
  tft_.print(fitText(String(title), 18));
  tft_.setTextColor(colors_.text, colors_.selection);
  tft_.setTextSize(1);
  drawWrappedText(String(body), 34, 74, tft_.width() - 68, 1, colors_.text);
  drawFooter("Hold OK or BACK", "Follow device prompt");
}

}  // namespace drp


// ===== PortalServer.cpp =====
#include <WiFi.h>
#include <ctype.h>

namespace drp {
namespace {

struct ProviderGroup {
  String key;
  String label;
  std::vector<int> indices;
};

const char* sendModeName(uint8_t mode) {
  switch (static_cast<SendMode>(mode)) {
    case SendMode::Username: return "Username";
    case SendMode::Password: return "Password";
    case SendMode::UsernameTabPassword: return "User + TAB + Pass";
    case SendMode::PasswordEnter: return "Password + Enter";
    case SendMode::TotpOnly: return "TOTP only";
    default: return "Unknown";
  }
}

const char* themeName(uint8_t theme) {
  switch (theme % 3) {
    case 1: return "Cyan";
    case 2: return "Amber";
    default: return "Graphite";
  }
}

String hostFromInput(const String& raw) {
  String s = raw;
  s.trim();
  s.toLowerCase();
  s.replace("https://", "");
  s.replace("http://", "");
  if (s.startsWith("www.")) s.remove(0, 4);
  int at = s.indexOf('@');
  if (at >= 0) s = s.substring(at + 1);
  int slash = s.indexOf('/');
  if (slash >= 0) s = s.substring(0, slash);
  int q = s.indexOf('?');
  if (q >= 0) s = s.substring(0, q);
  int hash = s.indexOf('#');
  if (hash >= 0) s = s.substring(0, hash);
  return s;
}

String titleCase(const String& input) {
  String out;
  bool makeUpper = true;
  for (size_t i = 0; i < input.length(); ++i) {
    char c = input[i];
    if (isalnum(static_cast<unsigned char>(c))) {
      out += makeUpper ? static_cast<char>(toupper(static_cast<unsigned char>(c)))
                       : static_cast<char>(tolower(static_cast<unsigned char>(c)));
      makeUpper = false;
    } else {
      if (!out.endsWith(" ")) out += ' ';
      makeUpper = true;
    }
  }
  out.trim();
  return out;
}


struct BrandSpec {
  const char* key;
  const char* label;
  const char* mark;
  const char* bg;
  const char* fg;
};

static const BrandSpec kBrandSpecs[] = {
  {"google", "Google", "G", "linear-gradient(135deg,#4285f4,#34a853 38%,#fbbc05 68%,#ea4335)", "#ffffff"},
  {"apple", "Apple", "A", "#111318", "#ffffff"},
  {"microsoft", "Microsoft", "MS", "linear-gradient(135deg,#f25022,#7fba00 36%,#00a4ef 67%,#ffb900)", "#ffffff"},
  {"facebook", "Facebook", "f", "#1877f2", "#ffffff"},
  {"instagram", "Instagram", "IG", "linear-gradient(135deg,#833ab4,#fd1d1d,#fcb045)", "#ffffff"},
  {"x", "X", "X", "#050505", "#ffffff"},
  {"github", "GitHub", "GH", "#24292f", "#ffffff"},
  {"gitlab", "GitLab", "GL", "#fc6d26", "#ffffff"},
  {"telegram", "Telegram", "TG", "#2aabee", "#ffffff"},
  {"discord", "Discord", "DS", "#5865f2", "#ffffff"},
  {"amazon", "Amazon", "a", "#ff9900", "#111827"},
  {"paypal", "PayPal", "PP", "#00457c", "#ffffff"},
  {"netflix", "Netflix", "N", "#e50914", "#ffffff"},
  {"spotify", "Spotify", "S", "#1db954", "#05120a"},
  {"linkedin", "LinkedIn", "in", "#0a66c2", "#ffffff"},
  {"reddit", "Reddit", "rd", "#ff4500", "#ffffff"},
  {"tiktok", "TikTok", "TT", "#00f2ea", "#050505"},
  {"dropbox", "Dropbox", "DB", "#0061ff", "#ffffff"},
  {"slack", "Slack", "SL", "#4a154b", "#ffffff"},
  {"notion", "Notion", "N", "#f5f5f5", "#111111"},
  {"figma", "Figma", "F", "#a259ff", "#ffffff"},
  {"openai", "OpenAI", "AI", "#10a37f", "#ffffff"},
  {"cloudflare", "Cloudflare", "CF", "#f38020", "#111827"},
  {"bitwarden", "Bitwarden", "BW", "#175ddc", "#ffffff"},
  {"1password", "1Password", "1P", "#007aff", "#ffffff"}
};

const BrandSpec* brandByKey(const String& key) {
  for (const auto& b : kBrandSpecs) {
    if (key == b.key) return &b;
  }
  return nullptr;
}

String canonicalBrandKeyFromText(String text) {
  text.toLowerCase();
  text.replace("https://", "");
  text.replace("http://", "");
  if (text.startsWith("www.")) text.remove(0, 4);
  if (text.indexOf("google") >= 0 || text.indexOf("gmail") >= 0 || text.indexOf("youtube") >= 0) return "google";
  if (text.indexOf("apple") >= 0 || text.indexOf("icloud") >= 0) return "apple";
  if (text.indexOf("microsoft") >= 0 || text.indexOf("outlook") >= 0 || text.indexOf("hotmail") >= 0 || text.indexOf("live.com") >= 0 || text.indexOf("office") >= 0 || text.indexOf("xbox") >= 0 || text.indexOf("login.live") >= 0) return "microsoft";
  if (text.indexOf("facebook") >= 0 || text.indexOf("fb.com") >= 0) return "facebook";
  if (text.indexOf("instagram") >= 0) return "instagram";
  if (text == "x.com" || text.indexOf("twitter") >= 0) return "x";
  if (text.indexOf("github") >= 0) return "github";
  if (text.indexOf("gitlab") >= 0) return "gitlab";
  if (text.indexOf("telegram") >= 0 || text.indexOf("t.me") >= 0) return "telegram";
  if (text.indexOf("discord") >= 0) return "discord";
  if (text.indexOf("amazon") >= 0 || text.indexOf("aws.amazon") >= 0 || text.indexOf("aws") >= 0) return "amazon";
  if (text.indexOf("paypal") >= 0) return "paypal";
  if (text.indexOf("netflix") >= 0) return "netflix";
  if (text.indexOf("spotify") >= 0) return "spotify";
  if (text.indexOf("linkedin") >= 0) return "linkedin";
  if (text.indexOf("reddit") >= 0) return "reddit";
  if (text.indexOf("tiktok") >= 0) return "tiktok";
  if (text.indexOf("dropbox") >= 0) return "dropbox";
  if (text.indexOf("slack") >= 0) return "slack";
  if (text.indexOf("notion") >= 0) return "notion";
  if (text.indexOf("figma") >= 0) return "figma";
  if (text.indexOf("openai") >= 0 || text.indexOf("chatgpt") >= 0) return "openai";
  if (text.indexOf("cloudflare") >= 0) return "cloudflare";
  if (text.indexOf("bitwarden") >= 0) return "bitwarden";
  if (text.indexOf("1password") >= 0) return "1password";
  return "";
}

String providerLabelFor(const VaultEntry& e) {
  String host = hostFromInput(e.site);
  String brandKey = canonicalBrandKeyFromText(host);
  const BrandSpec* brand = brandByKey(brandKey);
  if (brand) return String(brand->label);

  if (e.name[0]) {
    String nameText = String(e.name);
    brandKey = canonicalBrandKeyFromText(nameText);
    brand = brandByKey(brandKey);
    if (brand) return String(brand->label);
  }

  if (e.username[0]) {
    String u = e.username;
    int at = u.indexOf('@');
    if (at > 0) {
      brandKey = canonicalBrandKeyFromText(u.substring(at + 1));
      brand = brandByKey(brandKey);
      if (brand) return String(brand->label);
    }
  }

  if (!host.isEmpty()) {
    std::vector<String> parts;
    int start = 0;
    while (start < host.length()) {
      int dot = host.indexOf('.', start);
      if (dot < 0) dot = host.length();
      String part = host.substring(start, dot);
      if (!part.isEmpty()) parts.push_back(part);
      start = dot + 1;
    }
    if (!parts.empty()) {
      int idx = static_cast<int>(parts.size()) - 2;
      if (parts.size() >= 3) {
        String last = parts.back();
        String prev = parts[parts.size() - 2];
        if (last.length() == 2 && (prev == "co" || prev == "com" || prev == "org" || prev == "net" || prev == "gov" || prev == "ac")) {
          idx = static_cast<int>(parts.size()) - 3;
        }
      }
      if (idx < 0) idx = 0;
      String label = parts[idx];
      if (label == "accounts" && parts.size() >= 2) label = parts[idx + 1];
      if (!label.isEmpty()) return titleCase(label);
    }
  }
  if (e.name[0]) return titleCase(String(e.name));
  if (e.username[0]) {
    String u = e.username;
    int at = u.indexOf('@');
    if (at > 0) u = u.substring(0, at);
    return titleCase(u);
  }
  return String("Account");
}

String providerKeyFor(const VaultEntry& e) {
  String brandKey = canonicalBrandKeyFromText(hostFromInput(e.site));
  if (!brandKey.isEmpty()) return brandKey;
  if (e.name[0]) {
    brandKey = canonicalBrandKeyFromText(String(e.name));
    if (!brandKey.isEmpty()) return brandKey;
  }
  if (e.username[0]) {
    String u = e.username;
    int at = u.indexOf('@');
    if (at > 0) {
      brandKey = canonicalBrandKeyFromText(u.substring(at + 1));
      if (!brandKey.isEmpty()) return brandKey;
    }
  }

  String label = providerLabelFor(e);
  label.toLowerCase();
  String out;
  for (size_t i = 0; i < label.length(); ++i) {
    char c = label[i];
    if (isalnum(static_cast<unsigned char>(c))) out += c;
  }
  if (out.isEmpty()) out = "account";
  return out;
}

String initialsForLabel(const String& label) {
  String trimmed = label;
  trimmed.trim();
  if (trimmed.isEmpty()) return "?";
  String out;
  bool take = true;
  for (size_t i = 0; i < trimmed.length(); ++i) {
    char c = trimmed[i];
    if (isalnum(static_cast<unsigned char>(c)) && take) {
      out += static_cast<char>(toupper(static_cast<unsigned char>(c)));
      if (out.length() >= 2) break;
      take = false;
    } else if (!isalnum(static_cast<unsigned char>(c))) {
      take = true;
    }
  }
  if (out.isEmpty()) out = String(static_cast<char>(toupper(static_cast<unsigned char>(trimmed[0]))));
  return out;
}

String colorForKey(const String& key) {
  static const char* palette[] = {
    "#58d5ff", "#7ee787", "#fbbf24", "#a78bfa", "#fb7185", "#34d399", "#60a5fa", "#f97316", "#22c55e", "#e879f9"
  };
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < key.length(); ++i) {
    h ^= static_cast<uint8_t>(key[i]);
    h *= 16777619u;
  }
  return palette[h % (sizeof(palette) / sizeof(palette[0]))];
}

String iconHtml(const String& label, const String& key, bool grouped) {
  const BrandSpec* brand = brandByKey(key);
  String mark = brand ? String(brand->mark) : initialsForLabel(label);
  String bg = brand ? String(brand->bg) : String("linear-gradient(135deg,") + colorForKey(key) + ",#ffffff)";
  String fg = brand ? String(brand->fg) : String("#061018");
  String html = "<div class='icon brand-icon";
  if (grouped) html += " stacked";
  html += "' style='--ic:" + bg + ";--fg:" + fg + "'><span>" + mark + "</span></div>";
  return html;
}

std::vector<ProviderGroup> buildGroups(VaultManager& vault) {
  std::vector<ProviderGroup> groups;
  for (size_t i = 0; i < vault.count(); ++i) {
    const VaultEntry& e = vault.entry(i);
    String key = providerKeyFor(e);
    bool found = false;
    for (auto& g : groups) {
      if (g.key == key) {
        g.indices.push_back(static_cast<int>(i));
        found = true;
        break;
      }
    }
    if (!found) {
      ProviderGroup g;
      g.key = key;
      g.label = providerLabelFor(e);
      g.indices.push_back(static_cast<int>(i));
      groups.push_back(g);
    }
  }
  return groups;
}

}  // namespace

PortalServer::PortalServer(VaultManager& vault, DeviceSettings& settings)
    : vault_(vault), settings_(settings), server_(80) {}

String PortalServer::randomToken(size_t length) {
  static const char chars[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
  String out;
  out.reserve(length);
  for (size_t i = 0; i < length; ++i) out += chars[esp_random() % (sizeof(chars) - 1)];
  return out;
}

String PortalServer::htmlEscape(const String& in) {
  String s = in;
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("\"", "&quot;");
  s.replace("'", "&#39;");
  return s;
}

String PortalServer::csrfInput() {
  return "<input type='hidden' name='_csrf' value='" + htmlEscape(csrfToken_) + "'>";
}

bool PortalServer::checkCsrf() {
  if (csrfToken_.isEmpty()) return false;
  String token = server_.arg("_csrf");
  token.trim();
  return token == csrfToken_;
}

bool PortalServer::isWeakPin(const String& pin) const {
  return isWeakPinValue(pin);
}

String PortalServer::generateStrongPassword(size_t length) {
  const char* upper = "ABCDEFGHJKLMNPQRSTUVWXYZ";
  const char* lower = "abcdefghijkmnopqrstuvwxyz";
  const char* digits = "23456789";
  const char* symbols = "!@#$%^&*-_+=?";
  const char* all = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789!@#$%^&*-_+=?";
  if (length < 12) length = 12;
  if (length > 64) length = 64;
  auto pick = [](const char* chars) -> char {
    size_t n = strlen(chars);
    return chars[esp_random() % n];
  };
  for (uint8_t attempt = 0; attempt < 64; ++attempt) {
    String out;
    out.reserve(length);
    out += pick(upper);
    out += pick(lower);
    out += pick(digits);
    out += pick(digits);
    out += pick(symbols);
    while (out.length() < length) out += pick(all);
    for (int i = static_cast<int>(out.length()) - 1; i > 0; --i) {
      int j = esp_random() % (i + 1);
      char a = out[i];
      out.setCharAt(i, out[j]);
      out.setCharAt(j, a);
    }
    bool duplicate = false;
    for (const auto& prev : generatedPasswords_) {
      if (prev == out) {
        duplicate = true;
        break;
      }
    }
    if (!duplicate) {
      for (size_t i = 0; i < vault_.count(); ++i) {
        if (String(vault_.entry(i).password) == out) {
          duplicate = true;
          break;
        }
      }
    }
    if (!duplicate) {
      generatedPasswords_.push_back(out);
      if (generatedPasswords_.size() > 64) generatedPasswords_.erase(generatedPasswords_.begin());
      return out;
    }
  }
  return randomToken(length);
}

void PortalServer::sendHtml(const String& title, const String& body) {
  server_.sendHeader("Cache-Control", "no-store, no-cache, max-age=0, must-revalidate");
  server_.sendHeader("Pragma", "no-cache");
  server_.sendHeader("X-Frame-Options", "DENY");
  server_.sendHeader("X-Content-Type-Options", "nosniff");
  server_.sendHeader("Referrer-Policy", "no-referrer");
  server_.sendHeader("Cross-Origin-Resource-Policy", "same-origin");
  server_.sendHeader("Permissions-Policy", "camera=(), microphone=(), geolocation=()");
  server_.send(200, "text/html", pageShell(title, body));
}

String PortalServer::pageShell(const String& title, const String& body) {
  String html;
  html.reserve(body.length() + 15000);
  html += "<!doctype html><html lang='en'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<meta http-equiv='Cache-Control' content='no-store'><meta name='csrf-token' content='" + htmlEscape(csrfToken_) + "'>";
  html += "<meta http-equiv='Content-Security-Policy' content=\"default-src 'self'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; script-src 'self' 'unsafe-inline'; connect-src 'self'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'\">";
  html += "<title>" + htmlEscape(title) + "</title>";
  html += R"DRP(<style>
:root{--bg:#050811;--bg2:#08111f;--panel:rgba(15,23,42,.86);--panel2:rgba(30,41,59,.76);--line:rgba(148,163,184,.16);--text:#f8fafc;--muted:#99a8bd;--accent:#7ee787;--accent2:#58d5ff;--danger:#fb7185;--warn:#fbbf24;--shadow:0 22px 70px rgba(0,0,0,.42);}
*{box-sizing:border-box} body{margin:0;min-height:100vh;font-family:ui-sans-serif,system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",Arial,sans-serif;background:radial-gradient(circle at 20% 0%,rgba(88,213,255,.22),transparent 35%),radial-gradient(circle at 90% 10%,rgba(126,231,135,.14),transparent 35%),linear-gradient(135deg,var(--bg),var(--bg2));color:var(--text);padding:18px;}
a{color:inherit}.wrap{max-width:1120px;margin:0 auto}.appbar{display:flex;align-items:center;justify-content:space-between;gap:16px;margin:0 0 18px 0;padding:12px 14px;border:1px solid var(--line);border-radius:24px;background:linear-gradient(180deg,rgba(8,13,24,.84),rgba(8,13,24,.68));box-shadow:var(--shadow);backdrop-filter:blur(14px)}.brand{display:flex;align-items:center;gap:12px;text-decoration:none}.brand-block{display:flex;align-items:center;gap:12px;flex-wrap:wrap}.brand-mark,.icon{width:48px;height:48px;border-radius:16px;display:flex;align-items:center;justify-content:center;font-weight:900;letter-spacing:.06em;background:var(--ic,linear-gradient(135deg,#7ee787,#58d5ff));color:var(--fg,#061018);box-shadow:inset 0 -12px 22px rgba(0,0,0,.13),0 10px 26px rgba(0,0,0,.22)}.brand-mark{--ic:linear-gradient(135deg,#7ee787,#58d5ff);--fg:#061018;position:relative;overflow:hidden}.brand-mark:before{content:'';position:absolute;inset:0;background:radial-gradient(circle at 30% 25%,rgba(255,255,255,.28),transparent 35%)}.brand-mark span{position:relative;z-index:1}.brand-icon span{filter:drop-shadow(0 1px 1px rgba(0,0,0,.22))}.brand b{display:block;font-size:16px}.brand span{display:block;color:var(--muted);font-size:12px}.appbar-meta{display:flex;flex-wrap:wrap;gap:8px}.chip{display:inline-flex;align-items:center;gap:7px;padding:8px 12px;border-radius:999px;background:rgba(15,23,42,.9);border:1px solid var(--line);color:#dce6f3;font-size:12px;font-weight:800;letter-spacing:.02em}.chip strong{color:#fff}.nav{display:flex;gap:8px;flex-wrap:wrap;justify-content:flex-end}.nav a,.btn{display:inline-flex;align-items:center;justify-content:center;gap:8px;min-height:42px;background:rgba(30,41,59,.9);color:#fff;padding:10px 14px;border-radius:14px;text-decoration:none;border:1px solid var(--line);cursor:pointer;font-weight:800;letter-spacing:.01em}.nav a:hover,.btn:hover,.tile:hover{border-color:rgba(126,231,135,.55);transform:translateY(-1px)}.btn-primary{background:linear-gradient(135deg,#7ee787,#58d5ff);color:#041016}.btn-danger{background:linear-gradient(135deg,#fb7185,#f97316);color:#190607}.btn-accent{background:linear-gradient(135deg,#58d5ff,#a78bfa);color:#031118}.btn-ghost{background:rgba(15,23,42,.96);color:#f8fafc}.btn-block{width:100%}.hero,.card{background:linear-gradient(180deg,rgba(15,23,42,.92),rgba(15,23,42,.72));border:1px solid var(--line);border-radius:28px;padding:24px;margin-bottom:18px;box-shadow:var(--shadow);backdrop-filter:blur(14px)}.hero{display:grid;grid-template-columns:minmax(0,1.35fr) minmax(260px,.65fr);gap:18px;align-items:stretch}.hero h1,.card h1{font-size:clamp(28px,5vw,48px);line-height:1.02;margin:8px 0 12px}.card h2{margin:0 0 10px}.eyebrow{margin:0;color:var(--accent);font-size:12px;font-weight:900;letter-spacing:.16em;text-transform:uppercase}.muted{color:var(--muted)}.good{color:var(--accent)}.bad{color:var(--danger)}.small{font-size:13px}.hero-panel{border-radius:24px;border:1px solid var(--line);background:linear-gradient(180deg,rgba(8,13,24,.74),rgba(8,13,24,.56));padding:18px}.hero-panel .stat + .stat{margin-top:10px}.topstats{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:12px;margin-bottom:18px}.stat{background:rgba(8,13,24,.56);border:1px solid var(--line);border-radius:20px;padding:16px;min-width:0}.stat b{font-size:24px;display:block;margin-top:5px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:14px}.account-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:14px}.tile{display:flex;align-items:center;gap:14px;padding:16px;border-radius:22px;border:1px solid var(--line);background:rgba(8,13,24,.58);color:#fff;text-decoration:none;transition:.18s ease}.tile-main{min-width:0;flex:1}.tile-main b{display:block;margin-bottom:5px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.icon.stacked{position:relative}.icon.stacked:after{content:'+';position:absolute;right:-7px;bottom:-7px;width:22px;height:22px;border-radius:999px;background:#fff;color:#091019;font-size:13px;display:flex;align-items:center;justify-content:center;border:3px solid #091019}.count{min-width:38px;height:38px;border-radius:999px;background:rgba(30,41,59,.95);display:flex;align-items:center;justify-content:center;font-weight:900}.chev{font-size:30px;color:#8da0b6}.account-preview{display:flex;align-items:center;gap:14px;margin-bottom:16px}.action-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:12px}.inline-form{display:inline}.pill{display:inline-flex;align-items:center;gap:6px;padding:7px 11px;border-radius:999px;background:rgba(88,213,255,.12);border:1px solid rgba(88,213,255,.22);color:#bdefff;font-size:12px;font-weight:800;margin:0 6px 8px 0}.alert{padding:13px 15px;border-radius:16px;margin:14px 0;border:1px solid var(--line)}.alert.good{background:rgba(126,231,135,.09)}.alert.bad{background:rgba(251,113,133,.10)}label{display:block;font-weight:800;font-size:13px;margin:4px 0 7px}input,select,textarea{width:100%;box-sizing:border-box;padding:13px 14px;border-radius:15px;border:1px solid var(--line);background:rgba(3,7,18,.72);color:#fff;margin:0 0 14px 0;outline:none}input:focus,select:focus,textarea:focus{border-color:rgba(126,231,135,.65);box-shadow:0 0 0 4px rgba(126,231,135,.1)}textarea{min-height:220px;font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}.secret-row{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:10px;align-items:start}.checkline{display:flex;align-items:center;gap:10px;margin:4px 0 14px}.checkline input{width:auto;margin:0}.login-shell{max-width:760px;margin:8vh auto}.login-card{display:grid;grid-template-columns:1fr 1fr;gap:18px}.qrbox{border:1px dashed rgba(148,163,184,.28);border-radius:22px;padding:18px;background:rgba(8,13,24,.52)}.mono{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}.footer-note{color:var(--muted);font-size:12px;margin-top:18px}details{margin:14px 0}summary{cursor:pointer;color:#bdefff;margin-bottom:10px;font-weight:900}ul{margin-top:8px}.brand-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:14px}.brand-card{padding:18px;border-radius:22px;border:1px solid var(--line);background:rgba(8,13,24,.56)}@media(max-width:760px){body{padding:12px}.appbar{align-items:flex-start}.brand-block{align-items:flex-start}.appbar-meta{width:100%}.hero,.login-card{grid-template-columns:1fr}.nav{width:100%}.nav a{flex:1}.card,.hero{padding:18px;border-radius:22px}}
</style><script>
const drpGeneratedPasswords=new Set();
const DRP_MAX_CSV_BYTES=98304;
function drpCsrf(){const m=document.querySelector('meta[name="csrf-token"]');return m?m.content:'';}
function loadLocalFileToField(fileInput,targetId){const f=fileInput.files&&fileInput.files[0];if(!f)return;if(f.size>DRP_MAX_CSV_BYTES){alert('CSV is too large for this device. Split it into smaller files.');fileInput.value='';return;}const r=new FileReader();r.onload=function(){document.getElementById(targetId).value=r.result||'';};r.readAsText(f);}
function setRangeText(rangeId,labelId){const r=document.getElementById(rangeId),l=document.getElementById(labelId);if(r&&l)l.textContent=r.value+' chars';}
function toggleSecret(id){const el=document.getElementById(id);if(el)el.type=el.type==='password'?'text':'password';}
function drpHost(v){v=(v||'').trim().toLowerCase().replace('https://','').replace('http://','');if(v.startsWith('www.'))v=v.slice(4);const at=v.indexOf('@');if(at>=0)v=v.slice(at+1);const slash=v.indexOf('/');if(slash>=0)v=v.slice(0,slash);return v;}
const drpBrands={google:['Google','G','linear-gradient(135deg,#4285f4,#34a853 38%,#fbbc05 68%,#ea4335)','#fff'],apple:['Apple','A','#111318','#fff'],microsoft:['Microsoft','MS','linear-gradient(135deg,#f25022,#7fba00 36%,#00a4ef 67%,#ffb900)','#fff'],facebook:['Facebook','f','#1877f2','#fff'],instagram:['Instagram','IG','linear-gradient(135deg,#833ab4,#fd1d1d,#fcb045)','#fff'],x:['X','X','#050505','#fff'],github:['GitHub','GH','#24292f','#fff'],gitlab:['GitLab','GL','#fc6d26','#fff'],telegram:['Telegram','TG','#2aabee','#fff'],discord:['Discord','DS','#5865f2','#fff'],amazon:['Amazon','a','#ff9900','#111827'],paypal:['PayPal','PP','#00457c','#fff'],netflix:['Netflix','N','#e50914','#fff'],spotify:['Spotify','S','#1db954','#05120a'],linkedin:['LinkedIn','in','#0a66c2','#fff'],reddit:['Reddit','rd','#ff4500','#fff'],tiktok:['TikTok','TT','#00f2ea','#050505'],dropbox:['Dropbox','DB','#0061ff','#fff'],slack:['Slack','SL','#4a154b','#fff'],notion:['Notion','N','#f5f5f5','#111'],figma:['Figma','F','#a259ff','#fff'],openai:['OpenAI','AI','#10a37f','#fff'],cloudflare:['Cloudflare','CF','#f38020','#111827'],bitwarden:['Bitwarden','BW','#175ddc','#fff'],'1password':['1Password','1P','#007aff','#fff']};
function drpBrandKey(v){v=drpHost(v);if(v.includes('google')||v.includes('gmail')||v.includes('youtube'))return'google';if(v.includes('apple')||v.includes('icloud'))return'apple';if(v.includes('microsoft')||v.includes('outlook')||v.includes('hotmail')||v.includes('live.com')||v.includes('office')||v.includes('xbox'))return'microsoft';if(v.includes('facebook')||v.includes('fb.com'))return'facebook';if(v.includes('instagram'))return'instagram';if(v==='x.com'||v.includes('twitter'))return'x';if(v.includes('github'))return'github';if(v.includes('gitlab'))return'gitlab';if(v.includes('telegram')||v.includes('t.me'))return'telegram';if(v.includes('discord'))return'discord';if(v.includes('amazon')||v.includes('aws'))return'amazon';if(v.includes('paypal'))return'paypal';if(v.includes('netflix'))return'netflix';if(v.includes('spotify'))return'spotify';if(v.includes('linkedin'))return'linkedin';if(v.includes('reddit'))return'reddit';if(v.includes('tiktok'))return'tiktok';if(v.includes('dropbox'))return'dropbox';if(v.includes('slack'))return'slack';if(v.includes('notion'))return'notion';if(v.includes('figma'))return'figma';if(v.includes('openai')||v.includes('chatgpt'))return'openai';if(v.includes('cloudflare'))return'cloudflare';if(v.includes('bitwarden'))return'bitwarden';if(v.includes('1password'))return'1password';return'';}
function drpProviderLabel(v){const key=drpBrandKey(v);if(key&&drpBrands[key])return drpBrands[key][0];v=drpHost(v);if(!v)return 'Service';const parts=v.split('.').filter(Boolean);let idx=Math.max(0,parts.length-2);if(parts.length>=3){const last=parts[parts.length-1],prev=parts[parts.length-2];if(last.length===2&&['co','com','org','net','gov','ac'].includes(prev))idx=Math.max(0,parts.length-3);}let label=parts[idx]||v;if(label==='accounts'&&parts[idx+1])label=parts[idx+1];return label.charAt(0).toUpperCase()+label.slice(1);}
function drpInitials(v){const words=(v||'').split(/[^A-Za-z0-9]+/).filter(Boolean);if(!words.length)return'?';if(words.length===1)return words[0].slice(0,2).toUpperCase();return(words[0][0]+words[1][0]).toUpperCase();}
function drpColor(v){const palette=['#58d5ff','#7ee787','#fbbf24','#a78bfa','#fb7185','#34d399','#60a5fa','#f97316','#22c55e','#e879f9'];let h=2166136261;for(let i=0;i<v.length;i++){h^=v.charCodeAt(i);h=Math.imul(h,16777619);}return palette[Math.abs(h)%palette.length];}
function drpIconHtml(label,key){const b=drpBrands[key];const mark=b?b[1]:drpInitials(label);const bg=b?b[2]:'linear-gradient(135deg,'+drpColor(label.toLowerCase())+',#fff)';const fg=b?b[3]:'#061018';return '<div class="icon brand-icon" style="--ic:'+bg+';--fg:'+fg+'"><span>'+mark+'</span></div>';}
function updateServicePreview(){const site=document.getElementById('site_field');const name=document.getElementById('name_field');const title=document.getElementById('service_title');const wrap=document.getElementById('service_icon_wrap');if(!site||!title||!wrap)return;const key=drpBrandKey(site.value);const label=drpProviderLabel(site.value);title.textContent=label;wrap.innerHTML=drpIconHtml(label,key);if(name&&!window.__drpNameTouched&&!name.value.trim())name.value=label+' Account';}
async function syncBrowserTime(){const epoch=Math.floor(Date.now()/1000);const body='_csrf='+encodeURIComponent(drpCsrf())+'&epoch='+encodeURIComponent(epoch);const res=await fetch('/set_time',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body,credentials:'same-origin'});const txt=(await res.text()).trim();alert(txt||'Done');}
async function fillRandomPassword(targetId,lengthId,labelId){const range=document.getElementById(lengthId);let len=parseInt(range?range.value:'20',10);if(!len||len<12)len=12;if(len>64)len=64;if(range)range.value=len;setRangeText(lengthId,labelId);const res=await fetch('/generate_password?len='+len+'&_csrf='+encodeURIComponent(drpCsrf()),{credentials:'same-origin'});const text=(await res.text()).trim();if(!res.ok||!text){alert('Password generation failed');return;}if(drpGeneratedPasswords.has(text)){return fillRandomPassword(targetId,lengthId,labelId);}drpGeneratedPasswords.add(text);const target=document.getElementById(targetId);target.value=text;target.type='text';}
</script></head><body><div class='wrap'>)DRP";
  if (active_ && isAuthorized()) {
    html += "<div class='appbar'><div class='brand-block'><a class='brand' href='/'><div class='brand-mark'><span>DP</span></div><div><b>Dr. Passwords</b><span>Enterprise local secure portal</span></div></a><div class='appbar-meta'><span class='chip'>Board <strong>LILYGO T-Display-S3</strong></span><span class='chip'>CSV <strong>Ready</strong></span><span class='chip'>Typing <strong>";
    html += settings_.requireConfirmSend ? "Approved" : "Direct";
    html += "</strong></span></div></div>";
    html += "<div class='nav'><a href='/'>Dashboard</a><a href='/edit'>Add</a><a href='/imports'>Import CSV</a><a href='/backup'>Backup</a><a href='/settings'>Settings</a><a href='/showcase'>Showcase</a><a href='/help'>Help</a><a href='/logout'>Logout</a></div></div>";
  }
  html += body;
  html += "</div></body></html>";
  return html;
}

bool PortalServer::isAuthorized() {
  if (!active_) return false;
  if (lastAuthMs_ == 0 || millis() - lastAuthMs_ > kPortalSessionMs) return false;
  if (!server_.hasHeader("Cookie")) return false;
  return server_.header("Cookie").indexOf("SID=" + sessionToken_) >= 0;
}

void PortalServer::touchAuth() { lastAuthMs_ = millis(); }

void PortalServer::renderLogin(const String& error) {
  String body;
  body += "<div class='login-shell'><div class='login-card hero'>";
  body += "<div><p class='eyebrow'>Secure local access</p><h1>Unlock the vault portal</h1><p class='muted'>This page is served directly from your Dr. Passwords device. Enter the one-time portal code shown on the display. No cloud account, no external logo lookup, no internet required.</p><div class='appbar-meta' style='margin:14px 0 0 0'><span class='chip'>Local-only</span><span class='chip'>No cloud sync</span><span class='chip'>CSV import ready</span></div>";
  if (!error.isEmpty()) body += "<div class='alert bad'>" + htmlEscape(error) + "</div>";
  body += "<form method='POST' action='/login'>" + csrfInput() + "<label>Portal code from device screen</label><input class='mono' name='code' inputmode='numeric' pattern='[0-9]*' maxlength='6' autocomplete='one-time-code' placeholder='123456'><button class='btn btn-primary btn-block' type='submit'>Unlock portal</button></form>";
  body += "<p class='footer-note'>Security tip: close the portal from the device when you finish. Typing actions require device approval by default.</p></div>";
  body += "<div class='qrbox'><p class='eyebrow'>Connection checklist</p><h2 style='margin:8px 0 16px 0'>Fast and secure access</h2><div class='stat'><span class='muted'>1. Wi-Fi network</span><b>" + htmlEscape(settings_.apSsid) + "</b></div>";
  body += "<div class='stat'><span class='muted'>2. AP password</span><b>Shown only on device</b></div>";
  body += "<div class='stat'><span class='muted'>3. Browser address</span><b>192.168.4.1</b></div>";
  body += "<div class='stat'><span class='muted'>4. Portal code</span><b>Shown on device</b></div>";
  body += "<p class='footer-note'>The AP password refreshes on every reboot and this page is not cached by the browser.</p></div>";
  body += "</div></div>";
  sendHtml("Portal Login", body);
}

void PortalServer::renderHome() {
  size_t favorites = 0;
  size_t totp = 0;
  for (size_t i = 0; i < vault_.count(); ++i) {
    const VaultEntry& e = vault_.entry(i);
    if (e.favorite) ++favorites;
    if (e.totpSecret[0]) ++totp;
  }
  std::vector<ProviderGroup> groups = buildGroups(vault_);
  size_t coverage = vault_.count() ? ((totp * 100U) / vault_.count()) : 0;

  String body;
  body += "<section class='hero'><div><p class='eyebrow'>Command center</p><h1>Enterprise vault dashboard</h1><p class='muted'>Manage accounts locally, group services automatically, import CSV exports, and type credentials through the device only when you choose.</p><div class='nav'><a class='btn btn-primary' href='/edit'>Add account</a><a class='btn btn-accent' href='/imports'>Import CSV</a><a class='btn btn-ghost' href='/backup'>Encrypted backup</a><a class='btn btn-ghost' href='/showcase'>Showcase</a><a class='btn btn-ghost' href='/help'>How to use</a></div></div>";
  body += "<div class='hero-panel'><div class='stat'><span class='muted'>Portal SSID</span><b>" + htmlEscape(settings_.apSsid) + "</b></div><div class='stat'><span class='muted'>Session</span><b>Local only</b></div><div class='stat'><span class='muted'>Portal typing</span><b>" + String(settings_.requireConfirmSend ? "Device approval" : "Direct") + "</b></div><div class='stat'><span class='muted'>2FA coverage</span><b>" + String(coverage) + "%</b></div></div></section>";
  body += "<div class='topstats'>";
  body += "<div class='stat'><span class='muted'>Accounts</span><b>" + String(vault_.count()) + "</b></div>";
  body += "<div class='stat'><span class='muted'>Groups</span><b>" + String(groups.size()) + "</b></div>";
  body += "<div class='stat'><span class='muted'>Favorites</span><b>" + String(favorites) + "</b></div>";
  body += "<div class='stat'><span class='muted'>TOTP entries</span><b>" + String(totp) + "</b></div>";
  body += "</div>";
  body += "<div class='card'><div style='display:flex;flex-wrap:wrap;align-items:end;justify-content:space-between;gap:14px;margin-bottom:12px'><div><h2 style='margin:0'>Accounts</h2><p class='muted small' style='margin:6px 0 0 0'>Services are grouped by site or app. Multiple accounts for one provider stay inside the same group.</p></div><div style='min-width:min(340px,100%);flex:1;max-width:380px'><label style='margin:0 0 6px 0'>Quick search</label><input id='vault_search' type='search' placeholder='Search service, site, or username' autocomplete='off' spellcheck='false'></div></div><div class='account-grid' id='vault_grid'>";
  for (const auto& g : groups) {
    if (g.indices.size() > 1) {
      String searchText = g.label + " " + g.key + " accounts";
      searchText.toLowerCase();
      body += "<a class='tile vault-tile' data-search='" + htmlEscape(searchText) + "' href='/group?k=" + htmlEscape(g.key) + "'>";
      body += iconHtml(g.label, g.key, true);
      body += "<div class='tile-main'><b>" + htmlEscape(g.label) + " Accounts</b><span class='muted'>" + String(g.indices.size()) + " accounts inside</span></div>";
      body += "<div class='count'>" + String(g.indices.size()) + "</div></a>";
    } else if (!g.indices.empty()) {
      const VaultEntry& e = vault_.entry(g.indices[0]);
      String display = e.name[0] ? String(e.name) : (g.label + " Account");
      String searchText = display + " " + e.username + " " + e.site + " " + g.label + " " + g.key;
      searchText.toLowerCase();
      body += "<a class='tile vault-tile' data-search='" + htmlEscape(searchText) + "' href='/entry?i=" + String(g.indices[0]) + "'>";
      body += iconHtml(g.label, g.key, false);
      body += "<div class='tile-main'><b>" + htmlEscape(display) + "</b><span class='muted'>" + htmlEscape(maskSecret(e.username)) + (e.totpSecret[0] ? " - TOTP" : "") + (e.favorite ? " - Favorite" : "") + "</span></div>";
      body += "<div class='chev'>&rsaquo;</div></a>";
    }
  }
  if (groups.empty()) body += "<div class='alert good'><b>Start here:</b> add one account manually or import a CSV. The device keeps everything encrypted and local.</div><p><a class='btn btn-primary' href='/edit'>Add first account</a> <a class='btn btn-accent' href='/imports'>Import CSV</a> <a class='btn btn-ghost' href='/help'>Read quick guide</a></p>";
  body += "</div><p id='vault_empty' class='muted small' style='display:none;margin-top:14px'>No matching services found.</p></div>";
  body += "<div class='card'><h2>Vault quality</h2><div class='grid'><div class='stat'><span class='muted'>Approval mode</span><b>" + String(settings_.requireConfirmSend ? "Protected" : "Fast access") + "</b><p class='muted small'>Typing from the portal " + String(settings_.requireConfirmSend ? "requires device approval." : "runs immediately from the browser.") + "</p></div><div class='stat'><span class='muted'>Recovery readiness</span><b>" + String(vault_.count() ? "Recommended" : "Pending") + "</b><p class='muted small'>Use Encrypted backup after major changes.</p></div><div class='stat'><span class='muted'>2FA coverage</span><b>" + String(totp) + " / " + String(vault_.count()) + "</b><p class='muted small'>Entries with stored TOTP secrets.</p></div></div></div>";
  body += "<div class='card'><h2>Brand and release identity</h2><div class='brand-grid'><div class='brand-card'><p class='eyebrow'>Design language</p><h3 style='margin:6px 0 8px 0'>Professional, calm, local-first</h3><p class='muted small'>The device and portal now follow one visual identity: premium cards, high-contrast data blocks, and simplified actions.</p></div><div class='brand-card'><p class='eyebrow'>User experience</p><h3 style='margin:6px 0 8px 0'>Two-button clarity</h3><p class='muted small'>Short press to move, hold to confirm. The portal mirrors the same philosophy with fewer, clearer actions.</p></div><div class='brand-card'><p class='eyebrow'>Security posture</p><h3 style='margin:6px 0 8px 0'>Strong by default</h3><p class='muted small'>Approval-first typing, encrypted storage, local-only access, and no dependence on external logo or cloud services.</p></div></div></div>";
  body += "<script>(function(){var input=document.getElementById('vault_search');if(!input)return;var tiles=[].slice.call(document.querySelectorAll('.vault-tile'));var empty=document.getElementById('vault_empty');function run(){var q=(input.value||'').toLowerCase().trim();var shown=0;tiles.forEach(function(tile){var ok=!q||((tile.getAttribute('data-search')||'').toLowerCase().indexOf(q)>=0);tile.style.display=ok?'':'none';if(ok)shown++;});if(empty)empty.style.display=(shown===0)?'block':'none';}input.addEventListener('input',run);run();})();</script>";
  sendHtml("Vault Home", body);
}

void PortalServer::renderEditForm(int index, const String& error) {
  bool edit = index >= 0 && static_cast<size_t>(index) < vault_.count();
  VaultEntry tmp = {};
  tmp.sendMode = static_cast<uint8_t>(SendMode::UsernameTabPassword);
  if (edit) tmp = vault_.entry(index);
  String provider = providerLabelFor(tmp);
  String key = providerKeyFor(tmp);
  if (provider == "Account") provider = "Service";
  String body;
  body += "<div class='card'><p class='eyebrow'>" + String(edit ? "Update entry" : "New entry") + "</p><h1>" + String(edit ? "Edit account" : "Add account") + "</h1>";
  body += "<p class='muted'>Type the site or app, then add the username and password. Icons are generated locally; no external logo lookup is used.</p>";
  if (!error.isEmpty()) body += "<div class='alert bad'>" + htmlEscape(error) + "</div>";
  body += "<form method='POST' action='/save' autocomplete='off'>" + csrfInput();
  if (edit) body += "<input type='hidden' name='i' value='" + String(index) + "'>";
  body += "<div class='account-preview'><div id='service_icon_wrap'>" + iconHtml(provider, key, false) + "</div><div><b id='service_title'>" + htmlEscape(provider) + "</b><div class='muted small'>Local preview and automatic grouping.</div></div></div>";
  body += "<div class='grid'>";
  body += "<div><label>Site or app</label><input id='site_field' name='site' value='" + htmlEscape(tmp.site) + "' placeholder='google.com or Google' oninput='updateServicePreview()' spellcheck='false'></div>";
  body += "<div><label>Account label</label><input id='name_field' name='name' value='" + htmlEscape(tmp.name) + "' placeholder='Work, Personal, Family' oninput='window.__drpNameTouched=true'></div>";
  body += "<div><label>Username or email</label><input name='user' value='" + htmlEscape(tmp.username) + "' spellcheck='false' autocomplete='off'></div>";
  body += "<div><label>Password" + String(edit ? " (leave blank to keep current)" : "") + "</label><div class='secret-row'><input id='password_field' name='pass' type='password' value='' spellcheck='false' autocomplete='new-password' placeholder='" + String(edit ? "Stored password unchanged" : "Password") + "'><button class='btn btn-ghost' type='button' onclick=\"toggleSecret('password_field')\">Show</button></div>";
  body += "<label>Password length: <span id='pass_len_label'>20 chars</span></label><input id='pass_len' type='range' min='12' max='64' value='20' oninput=\"setRangeText('pass_len','pass_len_label')\"><button class='btn btn-ghost' type='button' onclick=\"fillRandomPassword('password_field','pass_len','pass_len_label')\">Generate strong password</button><p class='small muted'>Generated passwords are random and checked against this session and stored vault values.</p></div>";
  body += "</div>";
  body += "<details><summary>Advanced options</summary><div class='grid'>";
  body += "<div><label>TOTP Base32 secret or otpauth:// URI" + String(edit ? " (leave blank to keep current)" : "") + "</label><input id='totp_field' name='totp' type='password' value='' placeholder='Optional' autocomplete='off' spellcheck='false'><label class='checkline'><input type='checkbox' name='clear_totp' value='1'>Clear stored TOTP secret</label></div>";
  body += "<div><label>Default send mode</label><select name='send_mode'>";
  for (int i = 0; i <= 4; ++i) body += "<option value='" + String(i) + "'" + String(tmp.sendMode == i ? " selected" : "") + ">" + String(sendModeName(i)) + "</option>";
  body += "</select><label class='checkline'><input type='checkbox' name='fav' value='1'" + String(tmp.favorite ? " checked" : "") + ">Mark as favorite</label></div>";
  body += "</div></details><button class='btn btn-primary' type='submit'>Save account</button></form></div>";
  body += "<script>window.__drpNameTouched=" + String(tmp.name[0] ? "true" : "false") + ";updateServicePreview();setRangeText('pass_len','pass_len_label');</script>";
  sendHtml("Edit Account", body);
}

void PortalServer::renderGroup(const String& key) {
  std::vector<ProviderGroup> groups = buildGroups(vault_);
  for (const auto& g : groups) {
    if (g.key != key) continue;
    String body;
    body += "<div class='hero'><div><div class='account-preview'>" + iconHtml(g.label, g.key, true) + "<div><p class='eyebrow'>Grouped service</p><h1>" + htmlEscape(g.label) + " Accounts</h1><p class='muted'>Choose the account you want to use.</p></div></div></div><div class='hero-panel'><div class='stat'><span class='muted'>Accounts inside</span><b>" + String(g.indices.size()) + "</b></div></div></div>";
    body += "<div class='card'><div class='account-grid'>";
    for (int idx : g.indices) {
      const VaultEntry& e = vault_.entry(idx);
      String display = e.name[0] ? String(e.name) : (g.label + " Account");
      body += "<a class='tile' href='/entry?i=" + String(idx) + "'>" + iconHtml(g.label, g.key, false) + "<div class='tile-main'><b>" + htmlEscape(display) + "</b><span class='muted'>" + htmlEscape(maskSecret(e.username)) + (e.totpSecret[0] ? " - TOTP" : "") + (e.favorite ? " - Favorite" : "") + "</span></div><div class='chev'>&rsaquo;</div></a>";
    }
    body += "</div></div>";
    sendHtml(g.label + " Accounts", body);
    return;
  }
  renderHome();
}

void PortalServer::renderEntryPage(int index, const String& message, bool error) {
  if (index < 0 || static_cast<size_t>(index) >= vault_.count()) {
    renderHome();
    return;
  }
  const VaultEntry& e = vault_.entry(index);
  String provider = providerLabelFor(e);
  String key = providerKeyFor(e);
  String display = e.name[0] ? String(e.name) : (provider + " Account");
  String body;
  body += "<section class='hero'><div><div class='account-preview'>" + iconHtml(provider, key, false) + "<div><p class='eyebrow'>Account detail</p><h1>" + htmlEscape(display) + "</h1><p class='muted'>" + htmlEscape(hostLabel(e.site)) + "</p></div></div>";
  if (!message.isEmpty()) body += "<div class='alert " + String(error ? "bad" : "good") + "'>" + htmlEscape(message) + "</div>";
  body += "<div class='nav'><a class='btn btn-accent' href='/edit?i=" + String(index) + "'>Edit</a><a class='btn btn-ghost' href='/'>Back</a>";
  body += "<form class='inline-form' method='POST' action='/delete' onsubmit=\"return confirm('Delete this account from the vault?')\">" + csrfInput() + "<input type='hidden' name='i' value='" + String(index) + "'><button class='btn btn-danger' type='submit'>Delete</button></form></div></div>";
  body += "<div class='hero-panel'><div class='stat'><span class='muted'>Protection</span><b>Encrypted</b></div><div class='stat'><span class='muted'>Favorite</span><b>" + String(e.favorite ? "Yes" : "No") + "</b></div></div></section>";
  body += "<div class='topstats'>";
  body += "<div class='stat'><span class='muted'>Username</span><b style='font-size:16px'>" + htmlEscape(maskSecret(e.username)) + "</b></div>";
  body += "<div class='stat'><span class='muted'>Password</span><b style='font-size:16px'>" + String(e.password[0] ? "Stored" : "Empty") + "</b></div>";
  body += "<div class='stat'><span class='muted'>TOTP</span><b style='font-size:16px'>" + String(e.totpSecret[0] ? "Ready" : "Not set") + "</b></div>";
  body += "<div class='stat'><span class='muted'>Send mode</span><b style='font-size:16px'>" + String(sendModeName(e.sendMode)) + "</b></div></div>";
  body += "<div class='card'><h2>Quick actions</h2><div class='action-grid'>";
  body += "<form method='POST' action='/type'>" + csrfInput() + "<input type='hidden' name='i' value='" + String(index) + "'><input type='hidden' name='action' value='0'><button class='btn btn-accent btn-block' type='submit'>Type username</button></form>";
  body += "<form method='POST' action='/type'>" + csrfInput() + "<input type='hidden' name='i' value='" + String(index) + "'><input type='hidden' name='action' value='1'><button class='btn btn-accent btn-block' type='submit'>Type password</button></form>";
  body += "<form method='POST' action='/type'>" + csrfInput() + "<input type='hidden' name='i' value='" + String(index) + "'><input type='hidden' name='action' value='2'><button class='btn btn-primary btn-block' type='submit'>Type both</button></form>";
  if (e.totpSecret[0]) body += "<form method='POST' action='/type'>" + csrfInput() + "<input type='hidden' name='i' value='" + String(index) + "'><input type='hidden' name='action' value='3'><button class='btn btn-ghost btn-block' type='submit'>Type TOTP</button></form>";
  body += "</div><p class='muted small'>Actions are sent through the active USB/BLE HID mode. Keep the cursor in the correct field before pressing a type button.</p>";
  if (settings_.requireConfirmSend) body += "<p class='pill'>Device approval required for portal typing</p>";
  body += "</div>";
  sendHtml(display, body);
}

void PortalServer::renderBackup(const String& message, bool error, const String& exported) {
  String body;
  body += "<div class='hero'><div><p class='eyebrow'>Portable recovery</p><h1>Encrypted backup</h1><p class='muted'>Export creates an AES-GCM encrypted JSON blob. Store it offline and keep the passphrase separate.</p></div><div class='hero-panel'><div class='stat'><span class='muted'>Minimum passphrase</span><b>" + String(kMinBackupPassphraseLen) + "+ chars</b></div></div></div>";
  body += "<div class='card'>";
  if (!message.isEmpty()) body += "<div class='alert " + String(error ? "bad" : "good") + "'>" + htmlEscape(message) + "</div>";
  body += "<form method='POST' action='/export'>" + csrfInput() + "<div class='grid'><div><label>Backup passphrase</label><input name='passphrase' type='password' minlength='" + String(kMinBackupPassphraseLen) + "' autocomplete='new-password'></div><div><label>Confirm passphrase</label><input name='passphrase_confirm' type='password' minlength='" + String(kMinBackupPassphraseLen) + "' autocomplete='new-password'></div></div><button class='btn btn-primary' type='submit'>Generate backup</button><p class='muted small'>Use a long phrase. Without it, the backup cannot be recovered.</p></form>";
  if (!exported.isEmpty()) {
    body += "<label>Backup payload</label><textarea readonly>" + htmlEscape(exported) + "</textarea>";
  }
  body += "</div><div class='card'><h2>Restore backup</h2><form method='POST' action='/import'>" + csrfInput() + "<label>Backup passphrase</label><input name='passphrase' type='password' autocomplete='current-password'>";
  body += "<label>Backup JSON</label><textarea name='payload' placeholder='Paste backup JSON here'></textarea><button class='btn btn-accent' type='submit'>Import backup</button></form></div>";
  sendHtml("Backup", body);
}

void PortalServer::renderImportPage(const String& message, bool error, const String& detected, size_t parsed, size_t accepted) {
  String body;
  body += "<div class='hero'><div><p class='eyebrow'>CSV migration</p><h1>Password import</h1><p class='muted'>Import Chrome / Google, Apple Passwords, 1Password, Bitwarden, or generic CSV files. Comma, semicolon, and tab-separated exports are accepted. The file is read by your browser and posted only to this local device.</p></div><div class='hero-panel'><div class='stat'><span class='muted'>Max import size</span><b>" + String(kMaxCsvImportBytes / 1024UL) + " KB</b></div><div class='stat'><span class='muted'>Vault limit</span><b>" + String(kMaxEntries) + " entries</b></div></div></div>";
  body += "<div class='card'>";
  if (!message.isEmpty()) body += "<div class='alert " + String(error ? "bad" : "good") + "'>" + htmlEscape(message) + "</div>";
  if (!detected.isEmpty()) {
    body += "<p><span class='pill'>Detected: " + htmlEscape(detected) + "</span><span class='pill'>Parsed rows: " + String(parsed) + "</span><span class='pill'>Imported: " + String(accepted) + "</span></p>";
  }
  body += "<form method='POST' action='/imports'>" + csrfInput() + "<div class='grid'>";
  body += "<div><label>Import format</label><select name='format'>";
  for (int i = 0; i <= 5; ++i) body += "<option value='" + String(i) + "'>" + String(csvImportKindLabel(static_cast<CsvImportKind>(i))) + "</option>";
  body += "</select></div>";
  body += "<div><label>Behavior</label><select name='replace_existing'><option value='0'>Merge / update matching rows</option><option value='1'>Replace vault contents first</option></select></div></div>";
  body += "<label>Load CSV file from this device</label><input type='file' accept='.csv,text/csv,.txt' onchange=\"loadLocalFileToField(this,'csv_payload')\">";
  body += "<label>CSV text</label><textarea id='csv_payload' name='csv' placeholder='Paste exported CSV here or use the file picker above'></textarea>";
  body += "<button class='btn btn-primary' type='submit'>Import passwords</button></form></div>";
  body += "<div class='card'><h2>Supported export notes</h2><ul><li>Chrome / Google Password Manager CSV using url, username, password columns.</li><li>Apple Passwords CSV exports with title/url/username/password and optional OTPAuth.</li><li>1Password CSV with title, website, username, password, one-time password, and notes fields.</li><li>Bitwarden CSV with login_uri, login_username, login_password, and optional login_totp fields.</li><li>Semicolon and tab-separated CSV-style files are auto-detected.</li></ul><p class='muted small'>After importing, delete the plaintext CSV from the phone or computer you used.</p></div>";
  sendHtml("Import CSV", body);
}

void PortalServer::renderSettings(const String& message, bool error) {
  String body;
  body += "<div class='hero'><div><p class='eyebrow'>Device control</p><h1>Settings</h1><p class='muted'>Tune the display, HID mode, auto-lock, and security settings. The portal AP password still refreshes at every reboot.</p></div><div class='hero-panel'><div class='stat'><span class='muted'>Firmware</span><b>" + String(kFirmwareVersion) + "</b></div><div class='stat'><span class='muted'>Auto-lock</span><b>" + String(settings_.autoLockSec) + "s</b></div></div></div>";
  body += "<div class='card'>";
  if (!message.isEmpty()) body += "<div class='alert " + String(error ? "bad" : "good") + "'>" + htmlEscape(message) + "</div>";
  body += "<form method='POST' action='/settings' autocomplete='off'>" + csrfInput();
  body += "<div class='grid'>";
  body += "<div><label>Device name</label><input name='device_name' value='" + htmlEscape(settings_.deviceName) + "'></div>";
  body += "<div><label>Portal SSID</label><input value='Dr. Passwords' readonly></div>";
  body += "<div><label>Portal Wi-Fi password</label><input value='Auto-generated on every reboot' readonly></div>";
  body += "<div><label>BLE name</label><input name='ble_name' value='" + htmlEscape(settings_.bleName) + "'></div>";
  body += "<div><label>Auto-lock (seconds)</label><input name='auto_lock' inputmode='numeric' value='" + String(settings_.autoLockSec) + "'></div>";
  body += "<div><label>Brightness (16-255)</label><input name='brightness' inputmode='numeric' value='" + String(settings_.brightness) + "'></div>";
  body += "<div><label>Theme</label><select name='theme'>";
  for (int i = 0; i < 3; ++i) body += "<option value='" + String(i) + "'" + String(settings_.theme == i ? " selected" : "") + ">" + themeName(i) + "</option>";
  body += "</select></div>";
  body += "<div><label>HID Mode</label><select name='hid_mode'><option value='0'" + String(settings_.hidMode == 0 ? " selected" : "") + ">USB only</option><option value='1'" + String(settings_.hidMode == 1 ? " selected" : "") + ">Bluetooth only</option><option value='2'" + String(settings_.hidMode == 2 ? " selected" : "") + ">USB + Bluetooth</option></select></div></div>";
  body += "<label class='checkline'><input type='checkbox' name='confirm_send' value='1'" + String(settings_.requireConfirmSend ? " checked" : "") + ">Require device approval before portal typing actions <span class='muted small'>(recommended)</span></label>";
  body += "<button class='btn btn-primary' type='submit'>Save settings</button></form></div>";
  body += "<div class='card'><h2>Time for TOTP</h2><p class='muted'>This sends the current browser time directly to the device over the local portal and enables TOTP without internet.</p><button class='btn btn-accent' type='button' onclick='syncBrowserTime()'>Use browser time now</button></div>";
  body += "<div class='card'><h2>Security</h2><form method='POST' action='/change_pin' autocomplete='off'>" + csrfInput() + "<div class='grid'>";
  body += "<div><label>Current PIN</label><input name='old_pin' type='password' inputmode='numeric' maxlength='" + String(kPinLength) + "'></div><div><label>New PIN</label><input name='new_pin' type='password' inputmode='numeric' maxlength='" + String(kPinLength) + "'></div><div><label>Confirm new PIN</label><input name='new_pin_confirm' type='password' inputmode='numeric' maxlength='" + String(kPinLength) + "'></div></div><button class='btn btn-accent' type='submit'>Change PIN</button><p class='muted small'>Weak PINs such as repeated, mirrored, or sequential numbers are rejected.</p></form></div>";
  sendHtml("Settings", body);
}


void PortalServer::renderShowcase() {
  String body;
  body += "<section class='hero'><div><p class='eyebrow'>Commercial showroom</p><h1>Dr. Passwords for LILYGO T-Display-S3</h1><p class='muted'>A local-first password vault experience designed for a tiny professional device: encrypted storage, CSV migration, TOTP, USB/BLE typing, and approval-first portal actions.</p><div class='nav'><a class='btn btn-primary' href='/edit'>Add account</a><a class='btn btn-accent' href='/imports'>Import CSV</a><a class='btn btn-ghost' href='/'>Open dashboard</a></div></div>";
  body += "<div class='hero-panel'><div class='stat'><span class='muted'>Target board</span><b style='font-size:16px'>T-Display-S3 1.9</b></div><div class='stat'><span class='muted'>Display</span><b style='font-size:16px'>ST7789 170x320</b></div><div class='stat'><span class='muted'>Security model</span><b style='font-size:16px'>Local + approval</b></div></div></section>";
  body += "<div class='card'><h2>Product experience</h2><div class='grid'><div class='stat'><span class='muted'>1. First boot</span><b>Create PIN</b><p class='muted small'>No default 1234. Users create a stronger PIN before the vault is usable.</p></div><div class='stat'><span class='muted'>2. Add data</span><b>Portal or CSV</b><p class='muted small'>Add one account manually or migrate from Chrome, Apple, Bitwarden, 1Password, or generic CSV.</p></div><div class='stat'><span class='muted'>3. Use safely</span><b>Hold OK</b><p class='muted small'>Portal typing requires device-side confirmation by default.</p></div></div></div>";
  body += "<div class='card'><h2>Visual system</h2><div class='brand-grid'><div class='brand-card'><p class='eyebrow'>Device UI</p><h3 style='margin:6px 0 8px 0'>Premium dark cards</h3><p class='muted small'>Compact cards, clear highlights, status badges, and two-button guidance stay readable on the 1.9 inch screen.</p></div><div class='brand-card'><p class='eyebrow'>Portal UI</p><h3 style='margin:6px 0 8px 0'>Glass dashboard</h3><p class='muted small'>The local portal uses a polished dark interface with grouped services, quick search, and simple action buttons.</p></div><div class='brand-card'><p class='eyebrow'>Icons</p><h3 style='margin:6px 0 8px 0'>Offline brand style</h3><p class='muted small'>Service marks are generated locally from names and domains; no internet logo lookup is needed.</p></div></div></div>";
  body += "<div class='card'><h2>Release positioning</h2><div class='grid'><div class='stat'><span class='muted'>For community</span><b>Reviewable source</b><p class='muted small'>Open files, clear docs, and a hardware-specific target make the build easier to review.</p></div><div class='stat'><span class='muted'>For buyers</span><b>Simple workflow</b><p class='muted small'>Setup PIN, add accounts, hold to type. No confusing cloud account flow.</p></div><div class='stat'><span class='muted'>For maintainers</span><b>Board locked</b><p class='muted small'>This edition is intentionally scoped to the LILYGO T-Display-S3 1.9 inch hardware profile.</p></div></div></div>";
  body += "<div class='card'><h2>Recommended final checks</h2><ul><li>Build with PlatformIO for the T-Display-S3 target.</li><li>Flash to real hardware and test both buttons.</li><li>Test USB HID, BLE HID, portal login, CSV import, backup, restore, and TOTP time sync.</li><li>Confirm the screen orientation, brightness, and backlight behavior on battery and USB.</li></ul></div>";
  sendHtml("Showcase", body);
}


void PortalServer::renderHelp() {
  String body;
  body += "<div class='hero'><div><p class='eyebrow'>Quick guide</p><h1>Use Dr. Passwords safely</h1><p class='muted'>The interface is designed around two buttons and a local-only portal. Keep it simple: choose, hold, approve.</p></div><div class='hero-panel'><div class='stat'><span class='muted'>Security default</span><b>Approval required</b></div><div class='stat'><span class='muted'>Storage</span><b>Encrypted vault</b></div></div></div>";
  body += "<div class='card'><h2>Device buttons</h2><div class='grid'>";
  body += "<div class='stat'><span class='muted'>Short OK / upper button</span><b>Move down</b><p class='muted small'>On PIN screens it cycles the current digit.</p></div>";
  body += "<div class='stat'><span class='muted'>Short BACK / lower button</span><b>Move up</b><p class='muted small'>On PIN screens it moves to the next digit.</p></div>";
  body += "<div class='stat'><span class='muted'>Hold OK</span><b>Open / run</b><p class='muted small'>Runs the selected action or approves portal typing.</p></div>";
  body += "<div class='stat'><span class='muted'>Hold BACK</span><b>Back / lock</b><p class='muted small'>Returns home, closes portal, or locks the vault.</p></div>";
  body += "</div></div>";
  body += "<div class='card'><h2>First setup</h2><ol><li>On first boot the device asks you to create a PIN. There is no default 1234 PIN anymore.</li><li>Weak PIN patterns such as 0000, 1111, 1234, 4321, 1212, or 1122 are rejected.</li><li>After setup, open Secure Portal from the device to add accounts or import CSV.</li></ol></div>";
  body += "<div class='card'><h2>Adding accounts</h2><ol><li>Use Add account for one login, or Import CSV for Chrome/Google, Apple Passwords, 1Password, Bitwarden, or Generic CSV.</li><li>Icons are generated locally from the site name using an offline brand pack. No internet logo lookup is used.</li><li>For TOTP, paste a Base32 secret or an otpauth:// URI.</li></ol></div>";
  body += "<div class='card'><h2>Typing passwords safely</h2><ol><li>Open the target login page on your computer or phone.</li><li>Put the cursor in the username or password field.</li><li>Choose Type username, Type password, Type both, or Type TOTP in the portal.</li><li>Hold OK on the device to approve. This prevents browser-only clicks from typing secrets without the device owner.</li></ol><p class='pill'>Tip: keep Require device approval enabled for community and commercial releases.</p></div>";
  body += "<div class='card'><h2>Backup and recovery</h2><p class='muted'>Backups are encrypted. Use a long passphrase, store the backup file offline, and never keep the plaintext CSV export after importing.</p><div class='nav'><a class='btn btn-primary' href='/backup'>Open backup</a><a class='btn btn-accent' href='/imports'>Import CSV</a><a class='btn btn-ghost' href='/settings'>Settings</a></div></div>";
  body += "<div class='card'><h2>Professional design principles</h2><div class='grid'><div class='stat'><span class='muted'>Clarity</span><b>Few actions</b><p class='muted small'>Only the most important actions are kept on the first screen.</p></div><div class='stat'><span class='muted'>Consistency</span><b>Same logic everywhere</b><p class='muted small'>Device and portal both use the same mental model: choose, hold, approve.</p></div><div class='stat'><span class='muted'>Confidence</span><b>Visible safety</b><p class='muted small'>Important security states are visible without opening extra pages.</p></div></div></div>";
  sendHtml("Help", body);
}


void PortalServer::registerRoutes() {
  server_.on("/", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderHome();
  });

  server_.on("/login", HTTP_GET, [this]() {
    renderLogin();
  });

  server_.on("/hotspot-detect.html", HTTP_GET, [this]() {
    renderLogin();
  });

  server_.on("/generate_204", HTTP_GET, [this]() {
    renderLogin();
  });

  server_.on("/connecttest.txt", HTTP_GET, [this]() {
    renderLogin();
  });

  server_.on("/ncsi.txt", HTTP_GET, [this]() {
    renderLogin();
  });

  server_.on("/favicon.ico", HTTP_GET, [this]() {
    server_.send(204, "image/x-icon", "");
  });

  server_.on("/login", HTTP_POST, [this]() {
    if (millis() < loginPenaltyUntil_) return renderLogin("Too many wrong portal codes. Wait a moment and try again.");
    if (!checkCsrf()) return renderLogin("Security token expired. Refresh the login page and try again.");
    String code = server_.arg("code");
    code.trim();
    if (code != portalCode_) {
      if (++failedLoginCount_ >= kMaxPortalLoginAttempts) {
        failedLoginCount_ = 0;
        loginPenaltyUntil_ = millis() + kPortalLoginPenaltyMs;
        return renderLogin("Too many wrong portal codes. Portal login is paused briefly.");
      }
      return renderLogin("Wrong portal code.");
    }
    failedLoginCount_ = 0;
    loginPenaltyUntil_ = 0;
    touchAuth();
    sessionToken_ = randomToken();
    csrfToken_ = randomToken();
    server_.sendHeader("Set-Cookie", "SID=" + sessionToken_ + "; Path=/; Max-Age=" + String(kPortalSessionMs / 1000UL) + "; HttpOnly; SameSite=Strict");
    server_.sendHeader("Location", "/");
    server_.send(302, "text/plain", "OK");
  });

  server_.on("/logout", HTTP_GET, [this]() {
    lastAuthMs_ = 0;
    sessionToken_ = randomToken();
    csrfToken_ = randomToken();
    server_.sendHeader("Set-Cookie", "SID=deleted; Path=/; expires=Thu, 01 Jan 1970 00:00:00 GMT; HttpOnly; SameSite=Strict");
    renderLogin("Logged out.");
  });

  server_.on("/edit", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    int i = server_.hasArg("i") ? server_.arg("i").toInt() : -1;
    renderEditForm(i);
  });

  server_.on("/group", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderGroup(server_.arg("k"));
  });

  server_.on("/entry", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    int i = server_.hasArg("i") ? server_.arg("i").toInt() : -1;
    renderEntryPage(i);
  });

  server_.on("/showcase", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderShowcase();
  });

  server_.on("/help", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderHelp();
  });

  server_.on("/save", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderHome();
    touchAuth();
    int idx = server_.hasArg("i") ? server_.arg("i").toInt() : -1;
    bool edit = idx >= 0 && static_cast<size_t>(idx) < vault_.count();
    VaultEntry e = {};
    e.sendMode = static_cast<uint8_t>(SendMode::UsernameTabPassword);
    if (edit) e = vault_.entry(idx);
    safeCopy(e.site, server_.arg("site"), sizeof(e.site));
    safeCopy(e.name, server_.arg("name"), sizeof(e.name));
    safeCopy(e.username, server_.arg("user"), sizeof(e.username));
    String passArg = server_.arg("pass");
    if (!edit || passArg.length() > 0) safeCopy(e.password, passArg, sizeof(e.password));
    String totpArg = server_.arg("totp");
    if (server_.arg("clear_totp") == "1") e.totpSecret[0] = '\0';
    else if (!edit || totpArg.length() > 0) safeCopy(e.totpSecret, totpArg, sizeof(e.totpSecret));
    e.favorite = server_.arg("fav") == "1";
    int sendMode = server_.arg("send_mode").toInt();
    if (sendMode < 0 || sendMode > 4) sendMode = static_cast<int>(SendMode::UsernameTabPassword);
    e.sendMode = static_cast<uint8_t>(sendMode);
    String site = String(e.site);
    site.trim();
    if (!site.length()) return renderEditForm(idx, "Site or app is required.");
    if (!e.username[0] && !e.password[0] && !e.totpSecret[0]) return renderEditForm(idx, "Add at least a username, password, or TOTP secret.");
    if (!e.name[0]) {
      String autoName = providerLabelFor(e) + " Account";
      safeCopy(e.name, autoName, sizeof(e.name));
    }
    if (!vault_.addOrUpdate(idx, e)) return renderEditForm(idx, "Failed to save account.");
    server_.sendHeader("Location", edit ? ("/entry?i=" + String(idx)) : "/");
    server_.send(302, "text/plain", "Saved");
  });

  server_.on("/delete", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderHome();
    touchAuth();
    int i = server_.arg("i").toInt();
    vault_.remove(i);
    server_.sendHeader("Location", "/");
    server_.send(302, "text/plain", "Deleted");
  });

  server_.on("/delete", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderHome();
  });

  server_.on("/generate_password", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) {
      server_.send(403, "text/plain", "");
      return;
    }
    touchAuth();
    size_t length = server_.hasArg("len") ? static_cast<size_t>(server_.arg("len").toInt()) : 20;
    String generated = generateStrongPassword(length);
    if (generated.isEmpty()) {
      server_.send(500, "text/plain", "");
      return;
    }
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "text/plain", generated);
  });

  server_.on("/type", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderHome();
    touchAuth();
    int i = server_.hasArg("i") ? server_.arg("i").toInt() : -1;
    uint8_t action = server_.hasArg("action") ? static_cast<uint8_t>(server_.arg("action").toInt()) : 2;
    bool approval = settings_.requireConfirmSend;
    bool ok = sendCb_ ? sendCb_(i, action) : false;
    String msg = ok ? (approval ? "Action queued. Hold OK on the device to approve it." : "Action sent to the device.") : "Failed to send action.";
    renderEntryPage(i, msg, !ok);
  });

  server_.on("/imports", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderImportPage();
  });

  server_.on("/imports", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderImportPage("Security token expired. Refresh and try again.", true);
    touchAuth();
    CsvImportReport report;
    String parseError;
    CsvImportKind kind = static_cast<CsvImportKind>(server_.arg("format").toInt());
    if (!parseImportedCsv(server_.arg("csv"), kind, report, parseError)) {
      return renderImportPage(parseError, true);
    }
    size_t accepted = 0;
    String importError;
    if (!vault_.importEntries(report.entries, server_.arg("replace_existing") == "1", accepted, importError)) {
      return renderImportPage(importError, true, report.detectedFormat, report.parsedRows, accepted);
    }
    renderImportPage("Passwords imported successfully.", false, report.detectedFormat, report.parsedRows, accepted);
  });

  server_.on("/backup", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderBackup();
  });

  server_.on("/export", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderBackup("Security token expired. Refresh and try again.", true);
    touchAuth();
    String passphrase = server_.arg("passphrase");
    if (passphrase.length() < kMinBackupPassphraseLen) return renderBackup("Use at least " + String(kMinBackupPassphraseLen) + " characters for backup passphrase.", true);
    if (passphrase != server_.arg("passphrase_confirm")) return renderBackup("Backup passphrase confirmation does not match.", true);
    String payload = vault_.exportBackup(passphrase);
    if (payload.isEmpty()) return renderBackup("Backup generation failed.", true);
    renderBackup("Backup generated successfully.", false, payload);
  });

  server_.on("/import", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderBackup("Security token expired. Refresh and try again.", true);
    touchAuth();
    String restorePassphrase = server_.arg("passphrase");
    if (restorePassphrase.length() < kMinBackupPassphraseLen) return renderBackup("Use the backup passphrase used during export.", true);
    String error;
    if (!vault_.importBackup(restorePassphrase, server_.arg("payload"), error)) {
      return renderBackup(error, true);
    }
    renderBackup("Backup imported successfully.", false);
  });

  server_.on("/settings", HTTP_GET, [this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderSettings();
  });

  server_.on("/settings", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderSettings("Security token expired. Refresh and try again.", true);
    touchAuth();
    safeCopy(settings_.deviceName, server_.arg("device_name"), sizeof(settings_.deviceName));
    safeCopy(settings_.apSsid, kDefaultApSsid, sizeof(settings_.apSsid));
    settings_.apPassword[0] = '\0';
    safeCopy(settings_.bleName, server_.arg("ble_name"), sizeof(settings_.bleName));
    settings_.autoLockSec = max(15, server_.arg("auto_lock").toInt());
    settings_.brightness = constrain(server_.arg("brightness").toInt(), 16, 255);
    settings_.theme = constrain(server_.arg("theme").toInt(), 0, 2);
    settings_.hidMode = constrain(server_.arg("hid_mode").toInt(), 0, 2);
    settings_.requireConfirmSend = server_.arg("confirm_send") == "1";
    if (settingsCb_) settingsCb_(settings_);
    renderSettings("Settings saved. The portal SSID stays fixed and the Wi-Fi password refreshes on the next reboot.", false);
  });

  server_.on("/change_pin", HTTP_POST, [this]() {
    if (!isAuthorized()) return renderLogin();
    if (!checkCsrf()) return renderSettings("Security token expired. Refresh and try again.", true);
    touchAuth();
    String oldPin = server_.arg("old_pin");
    String newPin = server_.arg("new_pin");
    String newPinConfirm = server_.arg("new_pin_confirm");
    if (newPin.length() != kPinLength) return renderSettings("PIN must be " + String(kPinLength) + " digits.", true);
    if (newPin != newPinConfirm) return renderSettings("New PIN confirmation does not match.", true);
    if (isWeakPin(newPin)) return renderSettings("Choose a stronger PIN. Repeated, mirrored, or sequential digits are not allowed.", true);
    if (!pinCb_ || !pinCb_(oldPin, newPin)) return renderSettings("PIN change failed.", true);
    renderSettings("PIN changed successfully.", false);
  });

  server_.on("/set_time", HTTP_POST, [this]() {
    if (!isAuthorized()) {
      server_.send(401, "text/plain", "Login required.");
      return;
    }
    if (!checkCsrf()) {
      server_.send(403, "text/plain", "Security token expired.");
      return;
    }
    touchAuth();
    uint32_t epoch = static_cast<uint32_t>(server_.arg("epoch").toInt());
    bool ok = setTimeCb_ ? setTimeCb_(epoch) : false;
    server_.send(200, "text/plain", ok ? "Device time updated for TOTP." : "Time update failed.");
  });

  server_.onNotFound([this]() {
    if (!isAuthorized()) return renderLogin();
    touchAuth();
    renderHome();
  });
}

void PortalServer::begin(const String& portalPassword, const String& portalCode,
                         SaveSettingsCallback settingsCb, ChangePinCallback pinCb, SyncTimeCallback syncCb,
                         SendActionCallback sendCb, SetTimeCallback setTimeCb) {
  stop();
  settingsCb_ = settingsCb;
  pinCb_ = pinCb;
  syncCb_ = syncCb;
  sendCb_ = sendCb;
  setTimeCb_ = setTimeCb;
  portalPassword_ = portalPassword;
  portalCode_ = portalCode;
  sessionToken_ = randomToken();
  csrfToken_ = randomToken();
  failedLoginCount_ = 0;
  loginPenaltyUntil_ = 0;
  generatedPasswords_.clear();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(settings_.apSsid[0] ? settings_.apSsid : kDefaultApSsid, portalPassword_.c_str());
  dns_.start(53, "*", WiFi.softAPIP());
  if (!routesRegistered_) {
    static const char* headers[] = {"Cookie"};
    server_.collectHeaders(headers, 1);
    registerRoutes();
    routesRegistered_ = true;
  }
  server_.begin();
  active_ = true;
  startedAt_ = millis();
  lastAuthMs_ = 0;
}

void PortalServer::stop() {
  if (!active_) return;
  dns_.stop();
  server_.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  active_ = false;
  lastAuthMs_ = 0;
  sessionToken_ = "";
  csrfToken_ = "";
  generatedPasswords_.clear();
}

void PortalServer::loop() {
  if (!active_) return;
  dns_.processNextRequest();
  server_.handleClient();
  if (millis() - startedAt_ > kPortalAutoStopMs) stop();
}

bool PortalServer::active() const { return active_; }
uint32_t PortalServer::startedAt() const { return startedAt_; }
String PortalServer::apIp() const { return WiFi.softAPIP().toString(); }

}  // namespace drp


// ===== main.cpp =====
#include <Arduino.h>
#include <Preferences.h>


using namespace drp;

namespace {

Preferences gPrefs;
VaultManager gVault;
UiRenderer gUi;
TotpService gTotp;
HidService gHid;
DeviceSettings gSettings = {};
PortalServer* gPortal = nullptr;

Screen gScreen = Screen::Boot;
Screen gPreviousListScreen = Screen::Accounts;
uint8_t gHomeIndex = 0;
uint16_t gListIndex = 0;
uint8_t gActionIndex = 0;
uint8_t gSettingsIndex = 0;
int gCurrentEntryIndex = -1;
String gPinBuffer;
String gOnboardPin;
bool gOnboardConfirmStage = false;
String gOnboardMessage;
uint8_t gPinAttemptsLeft = kMaxPinAttempts;
uint32_t gPinPenaltyUntil = 0;
uint32_t gLastInteractionMs = 0;
String gPortalPassword;
String gBootApPassword;
String gPortalCode;
uint32_t gToastUntil = 0;
String gToast;
char gTotpCode[8] = "";
bool gPendingPortalAction = false;
int gPendingPortalIndex = -1;
uint8_t gPendingPortalActionType = 0;
uint32_t gPendingPortalUntil = 0;

struct ButtonState {
  uint8_t pin;
  bool lastStable = HIGH;
  bool stable = HIGH;
  bool pressed = false;
  bool longFired = false;
  uint32_t lastChange = 0;
  uint32_t pressStart = 0;
};

ButtonState gBtnOk{ kBtnOk };
ButtonState gBtnBack{ kBtnBack };

const char* kHomeItems[5] = {"Favorites", "All Accounts", "Quick TOTP", "Settings", "Secure Portal"};

String randomString(size_t len) {
  static const char chars[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
  String out;
  out.reserve(len);
  for (size_t i = 0; i < len; ++i) out += chars[esp_random() % (sizeof(chars) - 1)];
  return out;
}

String randomDigits(size_t len) {
  String out;
  out.reserve(len);
  for (size_t i = 0; i < len; ++i) out += char('0' + (esp_random() % 10));
  return out;
}

String generateBootPortalPassword() {
  String last = gPrefs.getString("last_ap_boot", "");
  String candidate;
  for (uint8_t attempt = 0; attempt < 20; ++attempt) {
    candidate = randomDigits(16);
    if (candidate != last) break;
  }
  if (candidate.length() != 16) candidate = randomDigits(16);
  gPrefs.putString("last_ap_boot", candidate);
  return candidate;
}

void showToast(const String& text, uint32_t ms = kToastMs) {
  gToast = text;
  gToastUntil = millis() + ms;
}

void applyBrightness(uint8_t brightness) {
  brightness = constrain(brightness, static_cast<uint8_t>(16), static_cast<uint8_t>(255));
  pinMode(kBacklightPowerPin, OUTPUT);
  digitalWrite(kBacklightPowerPin, HIGH);
  ledcSetup(kBacklightChannel, 5000, 8);
  ledcAttachPin(kBacklightPin, kBacklightChannel);
  ledcWrite(kBacklightChannel, brightness);
}

void loadSettings() {
  gPrefs.begin(kPrefsNs, false);
  safeCopy(gSettings.deviceName, gPrefs.getString("device_name", kDefaultDeviceName), sizeof(gSettings.deviceName));
  safeCopy(gSettings.apSsid, kDefaultApSsid, sizeof(gSettings.apSsid));
  gSettings.apPassword[0] = '\0';
  safeCopy(gSettings.bleName, gPrefs.getString("ble_name", kDefaultBleName), sizeof(gSettings.bleName));
  safeCopy(gSettings.wifiSsid, gPrefs.getString("wifi_ssid", ""), sizeof(gSettings.wifiSsid));
  safeCopy(gSettings.wifiPassword, gPrefs.getString("wifi_pass", ""), sizeof(gSettings.wifiPassword));
  gSettings.theme = gPrefs.getUChar("theme", 0);
  gSettings.hidMode = gPrefs.getUChar("hid_mode", 0);
  gSettings.brightness = gPrefs.getUChar("brightness", kDefaultBrightness);
  gSettings.autoLockSec = gPrefs.getUShort("auto_lock", 90);
  gSettings.requireConfirmSend = gPrefs.getBool("confirm_send", kDefaultRequireConfirmSend);
  gSettings.portalEnabled = true;

}

void saveSettings(const DeviceSettings& requested) {
  DeviceSettings s = requested;
  if (!s.deviceName[0]) safeCopy(s.deviceName, kDefaultDeviceName, sizeof(s.deviceName));
  safeCopy(s.apSsid, kDefaultApSsid, sizeof(s.apSsid));
  s.apPassword[0] = '\0';
  if (!s.bleName[0]) safeCopy(s.bleName, kDefaultBleName, sizeof(s.bleName));
  s.brightness = constrain(s.brightness, static_cast<uint8_t>(16), static_cast<uint8_t>(255));
  s.theme %= 3;
  s.hidMode %= 3;
  if (s.autoLockSec < 15) s.autoLockSec = 15;

  gSettings = s;
  gPrefs.putString("device_name", gSettings.deviceName);
  gPrefs.putString("ap_ssid", kDefaultApSsid);
  gPrefs.putString("ap_pass", "");
  gPrefs.putString("ble_name", gSettings.bleName);
  gPrefs.putString("wifi_ssid", gSettings.wifiSsid);
  gPrefs.putString("wifi_pass", gSettings.wifiPassword);
  gPrefs.putUChar("theme", gSettings.theme);
  gPrefs.putUChar("hid_mode", gSettings.hidMode);
  gPrefs.putUChar("brightness", gSettings.brightness);
  gPrefs.putUShort("auto_lock", gSettings.autoLockSec);
  gPrefs.putBool("confirm_send", gSettings.requireConfirmSend);

  gUi.setTheme(gSettings.theme);
  gHid.setMode(static_cast<HidMode>(gSettings.hidMode));
  gHid.updateBleName(gSettings.bleName);
  applyBrightness(gSettings.brightness);
}

UiStatus makeStatus() {
  UiStatus st;
  st.locked = !gVault.isUnlocked();
  st.timeValid = gTotp.isTimeValid();
  st.portalActive = gPortal && gPortal->active();
  st.bleAvailable = gHid.bleSupported();
  st.bleConnected = gHid.bleConnected();
  st.hidMode = static_cast<HidMode>(gSettings.hidMode);
  if (millis() < gToastUntil) st.toast = gToast;
  return st;
}

const VaultEntry* heroFavorite() {
  int idx = gVault.favoriteIndexAt(0);
  if (idx >= 0) return &gVault.entry(idx);
  return nullptr;
}

void clearPendingPortalAction() {
  gPendingPortalAction = false;
  gPendingPortalIndex = -1;
  gPendingPortalActionType = 0;
  gPendingPortalUntil = 0;
}

void lockDevice() {
  clearPendingPortalAction();
  if (gPortal) gPortal->stop();
  gVault.lock();
  gScreen = Screen::Lock;
  gPinBuffer = "";
  gCurrentEntryIndex = -1;
  memset(gTotpCode, 0, sizeof(gTotpCode));
}

bool syncTimeNow() {
  return gTotp.syncTime(gSettings.wifiSsid, gSettings.wifiPassword);
}

void renderCurrentScreen();

const char* portalActionLabel(uint8_t action) {
  switch (action) {
    case 0: return "username";
    case 1: return "password";
    case 2: return "credentials";
    case 3: return "TOTP";
    default: return "secret";
  }
}

bool executePortalSendAction(int idx, uint8_t action) {
  if (idx < 0 || static_cast<size_t>(idx) >= gVault.count()) return false;
  VaultEntry e = gVault.entry(idx);
  bool ok = false;
  if (action == 0) {
    e.sendMode = static_cast<uint8_t>(SendMode::Username);
    ok = gHid.sendEntry(e);
    showToast(ok ? "Username sent" : "Send failed");
  } else if (action == 1) {
    e.sendMode = static_cast<uint8_t>(SendMode::Password);
    ok = gHid.sendEntry(e);
    showToast(ok ? "Password sent" : "Send failed");
  } else if (action == 2) {
    e.sendMode = static_cast<uint8_t>(SendMode::UsernameTabPassword);
    ok = gHid.sendEntry(e);
    showToast(ok ? "Credentials sent" : "Send failed");
  } else if (action == 3) {
    char code[8] = "";
    if (e.totpSecret[0] && gTotp.getCode(e.totpSecret, code)) {
      ok = gHid.sendText(code, false);
      showToast(ok ? "TOTP sent" : "TOTP send failed");
    } else {
      showToast("No valid TOTP", 1800);
    }
  }
  return ok;
}

bool portalSendAction(int idx, uint8_t action) {
  if (idx < 0 || static_cast<size_t>(idx) >= gVault.count() || action > 3) return false;
  if (gSettings.requireConfirmSend) {
    gPendingPortalAction = true;
    gPendingPortalIndex = idx;
    gPendingPortalActionType = action;
    gPendingPortalUntil = millis() + kPortalApprovalWindowMs;
    gScreen = Screen::Message;
    String msg = "Portal wants to type ";
    msg += portalActionLabel(action);
    msg += ". Hold OK to approve. Hold BACK to cancel.";
    showToast(msg, kPortalApprovalWindowMs);
    renderCurrentScreen();
    return true;
  }
  return executePortalSendAction(idx, action);
}

void openPortal() {
  if (!gPortal || !gVault.isUnlocked()) {
    showToast("Unlock vault first", 1600);
    return;
  }
  if (gBootApPassword.length() != 16) gBootApPassword = generateBootPortalPassword();
  gPortalPassword = gBootApPassword;
  gPortalCode = randomDigits(kPortalCodeLength);
  gPortal->begin(gPortalPassword, gPortalCode,
                 [](const DeviceSettings& s) { saveSettings(s); },
                 [](const String& oldPin, const String& newPin) { return gVault.changePin(oldPin, newPin); },
                 []() { return syncTimeNow(); },
                 [](int idx, uint8_t action) { return portalSendAction(idx, action); },
                 [](uint32_t epoch) { return gTotp.setUnixTime(epoch); });
  gScreen = Screen::Portal;
}

void renderCurrentScreen() {
  UiStatus status = makeStatus();
  switch (gScreen) {
    case Screen::Boot:
      gUi.boot(gSettings.deviceName);
      break;
    case Screen::Onboarding:
      gUi.drawOnboarding(gPinBuffer, gOnboardConfirmStage, gOnboardMessage);
      break;
    case Screen::Lock:
      gUi.drawLockScreen(gPinBuffer, gPinAttemptsLeft, millis() < gPinPenaltyUntil);
      break;
    case Screen::Home:
      gUi.drawHome(gSettings, status, heroFavorite(), kHomeItems, gHomeIndex);
      break;
    case Screen::Favorites: {
      int indices[kMaxEntries] = {0};
      uint16_t count = 0;
      for (size_t i = 0; i < gVault.count() && count < kMaxEntries; ++i) {
        if (gVault.entry(i).favorite) indices[count++] = static_cast<int>(i);
      }
      const VaultEntry* entries = gVault.count() ? &gVault.entry(0) : nullptr;
      gUi.drawList("FAVORITES", status, entries, indices, count, count ? (gListIndex < count ? gListIndex : (count - 1)) : 0);
      break;
    }
    case Screen::Accounts: {
      int indices[kMaxEntries] = {0};
      for (size_t i = 0; i < gVault.count() && i < kMaxEntries; ++i) indices[i] = static_cast<int>(i);
      const VaultEntry* entries = gVault.count() ? &gVault.entry(0) : nullptr;
      gUi.drawList("ACCOUNTS", status, entries, indices, gVault.count(), gVault.count() ? (gListIndex < gVault.count() ? gListIndex : (gVault.count() - 1)) : 0);
      break;
    }
    case Screen::Actions:
      if (gCurrentEntryIndex >= 0) gUi.drawActions(status, gVault.entry(gCurrentEntryIndex), gActionIndex);
      break;
    case Screen::Totp:
      if (gCurrentEntryIndex >= 0) gUi.drawTotp(status, gVault.entry(gCurrentEntryIndex), gTotpCode, gTotp.secondsRemaining());
      break;
    case Screen::Settings:
      gUi.drawSettings(status, gSettings, gSettingsIndex, gHid.bleSupported());
      break;
    case Screen::Portal:
      gUi.drawPortal(status, gSettings, gPortalPassword, gPortalCode, gPortal ? gPortal->apIp() : String("192.168.4.1"));
      break;
    case Screen::Message:
      gUi.drawMessage(gPendingPortalAction ? "Confirm" : "Status", gToast.c_str(), true);
      break;
  }
}

bool needsFirstRunOnboarding() {
  return !gVault.hasPin();
}

void startOnboarding() {
  gVault.lock();
  gPinBuffer = "";
  gOnboardPin = "";
  gOnboardConfirmStage = false;
  gOnboardMessage = "Create a private PIN";
  gScreen = Screen::Onboarding;
}

void onboardingDigitUp() {
  if (gPinBuffer.length() == 0) {
    gPinBuffer += '0';
    return;
  }
  char c = gPinBuffer[gPinBuffer.length() - 1];
  c = (c == '9') ? '0' : c + 1;
  gPinBuffer.setCharAt(gPinBuffer.length() - 1, c);
}

void onboardingNextDigit() {
  if (gPinBuffer.length() < kPinLength) gPinBuffer += '0';
}

void onboardingContinue() {
  if (gPinBuffer.length() != kPinLength) {
    gOnboardMessage = "Enter all digits first";
    return;
  }

  if (!gOnboardConfirmStage) {
    if (isWeakPinValue(gPinBuffer)) {
      gPinBuffer = "";
      gOnboardMessage = "Weak PIN. Avoid repeats/sequences";
      return;
    }
    gOnboardPin = gPinBuffer;
    gPinBuffer = "";
    gOnboardConfirmStage = true;
    gOnboardMessage = "Confirm the same PIN";
    return;
  }

  if (gPinBuffer != gOnboardPin) {
    gPinBuffer = "";
    gOnboardPin = "";
    gOnboardConfirmStage = false;
    gOnboardMessage = "PINs did not match. Start again";
    return;
  }

  if (!gVault.createOrReset(gOnboardPin)) {
    gPinBuffer = "";
    gOnboardPin = "";
    gOnboardConfirmStage = false;
    gOnboardMessage = "Setup failed. Try again";
    return;
  }

  gPinBuffer = "";
  gOnboardPin = "";
  gOnboardConfirmStage = false;
  gOnboardMessage = "";
  gPinAttemptsLeft = kMaxPinAttempts;
  gScreen = Screen::Home;
  showToast("Secure PIN created");
}

void moveHome(int delta) {
  int v = static_cast<int>(gHomeIndex) + delta;
  if (v < 0) v = 4;
  if (v > 4) v = 0;
  gHomeIndex = v;
}

uint16_t currentListCount() {
  if (gScreen == Screen::Accounts) return gVault.count();
  if (gScreen == Screen::Favorites) return gVault.favoriteCount();
  return 0;
}

int resolveListSelection() {
  if (gScreen == Screen::Accounts) return gListIndex < gVault.count() ? gListIndex : -1;
  if (gScreen == Screen::Favorites) return gVault.favoriteIndexAt(gListIndex);
  return -1;
}

void runActionForCurrentEntry(uint8_t action) {
  if (gCurrentEntryIndex < 0 || static_cast<size_t>(gCurrentEntryIndex) >= gVault.count()) return;
  VaultEntry e = gVault.entry(gCurrentEntryIndex);
  bool ok = false;
  if (action == 0) {
    e.sendMode = static_cast<uint8_t>(SendMode::Username);
    ok = gHid.sendEntry(e);
    showToast(ok ? "Username sent" : "Send failed");
  } else if (action == 1) {
    e.sendMode = static_cast<uint8_t>(SendMode::Password);
    ok = gHid.sendEntry(e);
    showToast(ok ? "Password sent" : "Send failed");
  } else if (action == 2) {
    e.sendMode = static_cast<uint8_t>(SendMode::UsernameTabPassword);
    ok = gHid.sendEntry(e);
    showToast(ok ? "Credentials sent" : "Send failed");
  } else if (action == 3) {
    if (e.totpSecret[0] && gTotp.getCode(e.totpSecret, gTotpCode)) {
      gScreen = Screen::Totp;
      return;
    }
    showToast("No valid TOTP", 1800);
  } else if (action == 4) {
    e.favorite = !e.favorite;
    gVault.addOrUpdate(gCurrentEntryIndex, e);
    showToast(e.favorite ? "Marked favorite" : "Favorite removed");
  }
}

void openSelectedListEntry() {
  int idx = resolveListSelection();
  if (idx < 0) return;
  gPreviousListScreen = gScreen;
  gCurrentEntryIndex = idx;
  gActionIndex = 0;
  gScreen = Screen::Actions;
}

void handleOkShort() {
  gLastInteractionMs = millis();
  if (gScreen == Screen::Onboarding) {
    onboardingDigitUp();
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Lock) {
    if (millis() < gPinPenaltyUntil) return;
    if (gPinBuffer.length() == 0) {
      gPinBuffer += '0';
    } else {
      char c = gPinBuffer[gPinBuffer.length() - 1];
      c = (c == '9') ? '0' : c + 1;
      gPinBuffer.setCharAt(gPinBuffer.length() - 1, c);
    }
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Home) moveHome(+1);
  else if (gScreen == Screen::Accounts || gScreen == Screen::Favorites) {
    uint16_t c = currentListCount();
    if (c) gListIndex = (gListIndex + 1) % c;
  } else if (gScreen == Screen::Actions) {
    gActionIndex = (gActionIndex + 1) % 5;
  } else if (gScreen == Screen::Settings) {
    gSettingsIndex = (gSettingsIndex + 1) % 5;
  }
  renderCurrentScreen();
}

void handleBackShort() {
  gLastInteractionMs = millis();
  if (gScreen == Screen::Onboarding) {
    onboardingNextDigit();
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Lock) {
    if (millis() < gPinPenaltyUntil) return;
    if (gPinBuffer.length() < kPinLength) {
      gPinBuffer += '0';
    }
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Home) moveHome(-1);
  else if (gScreen == Screen::Accounts || gScreen == Screen::Favorites) {
    uint16_t c = currentListCount();
    if (c) gListIndex = (gListIndex == 0 ? c - 1 : gListIndex - 1);
  } else if (gScreen == Screen::Actions) {
    gActionIndex = (gActionIndex == 0 ? 4 : gActionIndex - 1);
  } else if (gScreen == Screen::Settings) {
    gSettingsIndex = (gSettingsIndex == 0 ? 4 : gSettingsIndex - 1);
  }
  renderCurrentScreen();
}

void handleOkLong() {
  gLastInteractionMs = millis();
  if (gScreen == Screen::Onboarding) {
    onboardingContinue();
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Lock) {
    if (millis() < gPinPenaltyUntil) return;
    if (gPinBuffer.length() != kPinLength) return;
    if (gVault.unlock(gPinBuffer)) {
      gPinBuffer = "";
      gPinAttemptsLeft = kMaxPinAttempts;
      gScreen = Screen::Home;
      showToast("Unlocked");
      renderCurrentScreen();
      return;
    }
    gPinBuffer = "";
    if (gPinAttemptsLeft > 0) --gPinAttemptsLeft;
    showToast("Wrong PIN", 1200);
    if (gPinAttemptsLeft == 0) {
      gPinAttemptsLeft = kMaxPinAttempts;
      gPinPenaltyUntil = millis() + kPinLockPenaltyMs;
    }
    renderCurrentScreen();
    return;
  }

  if (gScreen == Screen::Message && gPendingPortalAction) {
    if (millis() > gPendingPortalUntil) {
      clearPendingPortalAction();
      gScreen = Screen::Home;
      showToast("Portal action expired", 1800);
      renderCurrentScreen();
      return;
    }
    int idx = gPendingPortalIndex;
    uint8_t action = gPendingPortalActionType;
    clearPendingPortalAction();
    executePortalSendAction(idx, action);
    gScreen = Screen::Home;
    renderCurrentScreen();
    return;
  }

  if (gScreen == Screen::Home) {
    if (gHomeIndex == 0) {
      gScreen = Screen::Favorites;
      gListIndex = 0;
    } else if (gHomeIndex == 1) {
      gScreen = Screen::Accounts;
      gListIndex = 0;
    } else if (gHomeIndex == 2) {
      int idx = heroFavorite() ? gVault.favoriteIndexAt(0) : (gVault.count() ? 0 : -1);
      if (idx >= 0) {
        gCurrentEntryIndex = idx;
        if (gVault.entry(idx).totpSecret[0] && gTotp.getCode(gVault.entry(idx).totpSecret, gTotpCode)) {
          gScreen = Screen::Totp;
        } else {
          showToast("Selected account has no TOTP", 1800);
        }
      }
    } else if (gHomeIndex == 3) {
      gScreen = Screen::Settings;
      gSettingsIndex = 0;
    } else if (gHomeIndex == 4) {
      openPortal();
    }
    renderCurrentScreen();
    return;
  }

  if (gScreen == Screen::Accounts || gScreen == Screen::Favorites) {
    openSelectedListEntry();
    renderCurrentScreen();
    return;
  }

  if (gScreen == Screen::Actions) {
    runActionForCurrentEntry(gActionIndex);
    renderCurrentScreen();
    return;
  }

  if (gScreen == Screen::Totp) {
    if (gTotpCode[0]) {
      bool ok = gHid.sendText(gTotpCode, false);
      showToast(ok ? "TOTP sent" : "TOTP send failed");
      renderCurrentScreen();
    }
    return;
  }

  if (gScreen == Screen::Settings) {
    if (gSettingsIndex == 0) {
      openPortal();
    } else if (gSettingsIndex == 1) {
      bool ok = syncTimeNow();
      showToast(ok ? "Time synced" : "Time sync failed", 1800);
    } else if (gSettingsIndex == 2) {
      gSettings.theme = (gSettings.theme + 1) % 3;
      saveSettings(gSettings);
      showToast("Theme updated");
    } else if (gSettingsIndex == 3) {
      gSettings.hidMode = (gSettings.hidMode + 1) % 3;
      saveSettings(gSettings);
      showToast("HID mode updated");
    } else if (gSettingsIndex == 4) {
      lockDevice();
    }
    renderCurrentScreen();
    return;
  }

  if (gScreen == Screen::Portal) {
    if (!gPortalPassword.isEmpty()) {
      gHid.sendText(gPortalPassword, false);
      showToast("Portal password typed", 1800);
      renderCurrentScreen();
    }
  }
}

void handleBackLong() {
  gLastInteractionMs = millis();
  if (gScreen == Screen::Onboarding) {
    gPinBuffer = "";
    if (gOnboardConfirmStage) {
      gOnboardConfirmStage = false;
      gOnboardPin = "";
      gOnboardMessage = "Create a private PIN";
    } else {
      gOnboardMessage = "Cleared";
    }
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Lock) {
    gPinBuffer = "";
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Message && gPendingPortalAction) {
    clearPendingPortalAction();
    gScreen = Screen::Home;
    showToast("Portal action cancelled", 1800);
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Portal && gPortal) {
    gPortal->stop();
    gScreen = Screen::Home;
    renderCurrentScreen();
    return;
  }
  if (gScreen == Screen::Actions) {
    gScreen = gPreviousListScreen;
  } else if (gScreen == Screen::Totp) {
    gScreen = Screen::Actions;
  } else if (gScreen == Screen::Accounts || gScreen == Screen::Favorites || gScreen == Screen::Settings) {
    gScreen = Screen::Home;
  } else if (gScreen == Screen::Home) {
    lockDevice();
  }
  renderCurrentScreen();
}

void updateButton(ButtonState& b, void (*shortCb)(), void (*longCb)()) {
  bool raw = digitalRead(b.pin);
  uint32_t now = millis();
  if (raw != b.lastStable) {
    b.lastChange = now;
    b.lastStable = raw;
  }
  if ((now - b.lastChange) > kDebounceMs && raw != b.stable) {
    b.stable = raw;
    if (b.stable == LOW) {
      b.pressed = true;
      b.longFired = false;
      b.pressStart = now;
    } else if (b.pressed) {
      if (!b.longFired && shortCb) shortCb();
      b.pressed = false;
      b.longFired = false;
    }
  }
  if (b.pressed && !b.longFired && (now - b.pressStart) > kLongPressMs) {
    b.longFired = true;
    if (longCb) longCb();
  }
}

}  // namespace

void setup() {
  pinMode(kBtnOk, INPUT_PULLUP);
  pinMode(kBtnBack, INPUT_PULLUP);
  Serial.begin(115200);
  delay(120);

  loadSettings();
  gBootApPassword = generateBootPortalPassword();
  applyBrightness(gSettings.brightness);
  gUi.setTheme(gSettings.theme);
  gUi.begin();
  gUi.boot(gSettings.deviceName);

  gVault.begin();
  bool firstRun = needsFirstRunOnboarding();

  gHid.begin(gSettings.bleName);
  gHid.setMode(static_cast<HidMode>(gSettings.hidMode));
  delay(kUsbReadyDelayMs);

  static PortalServer portal(gVault, gSettings);
  gPortal = &portal;

  if (firstRun) {
    startOnboarding();
  } else {
    gScreen = Screen::Lock;
  }
  gLastInteractionMs = millis();
  renderCurrentScreen();
}

void loop() {
  if (gPortal) gPortal->loop();

  if (gPendingPortalAction && millis() > gPendingPortalUntil) {
    clearPendingPortalAction();
    if (gScreen == Screen::Message) {
      gScreen = Screen::Home;
      showToast("Portal action expired", 1800);
      renderCurrentScreen();
    }
  }

  if (gVault.isUnlocked() && gSettings.autoLockSec > 0 &&
      millis() - gLastInteractionMs > static_cast<uint32_t>(gSettings.autoLockSec) * 1000UL) {
    lockDevice();
    renderCurrentScreen();
  }

  if (gScreen == Screen::Totp && gCurrentEntryIndex >= 0) {
    if (gTotp.getCode(gVault.entry(gCurrentEntryIndex).totpSecret, gTotpCode)) {
      renderCurrentScreen();
    }
  }

  updateButton(gBtnOk, handleOkShort, handleOkLong);
  updateButton(gBtnBack, handleBackShort, handleBackLong);

  static uint32_t lastFrame = 0;
  if (millis() - lastFrame > 1000 && gScreen == Screen::Portal) {
    renderCurrentScreen();
    lastFrame = millis();
  }

  delay(10);
}
