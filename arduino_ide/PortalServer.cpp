#include "PortalServer.h"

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
