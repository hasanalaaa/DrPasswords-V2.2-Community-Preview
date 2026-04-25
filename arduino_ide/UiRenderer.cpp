#include "UiRenderer.h"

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
