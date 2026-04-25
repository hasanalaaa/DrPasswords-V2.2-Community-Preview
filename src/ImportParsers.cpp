#include "ImportParsers.h"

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
