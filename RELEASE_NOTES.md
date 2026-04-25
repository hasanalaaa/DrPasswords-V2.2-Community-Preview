# Release Notes

## V2.2 Final Community Release Candidate

### First-run setup
- Removed the unsafe default PIN flow.
- Added device onboarding screen that forces the user to create and confirm a new PIN on first boot.
- Rejects weak PIN patterns such as repeated, sequential, mirrored, or common combinations.
- Improved PIN input so the current digit can still be changed after the PIN reaches full length.

### Interface and usability
- Added a dedicated onboarding UI.
- Added local service icons on the device account list, favorite hero, and account actions.
- Added local/offline brand-style icons in the Wi-Fi portal.
- Added a Help page in the portal explaining buttons, first setup, adding accounts, safe typing, backup, and CSV import.
- Improved portal login and dashboard guidance for new users.
- Added captive-portal helper routes for common mobile operating systems.

### Security defaults
- Device approval for portal typing actions is now enabled by default.
- Portal cannot be opened unless the vault is unlocked.
- Portal typing approvals expire after a short window.
- Portal login remains protected by one-time code, throttling, CSRF, session cookie flags, and no-store headers.
- Backup export requires passphrase confirmation.
- Change PIN requires confirmation and stronger weak-PIN rejection.

### Import/export
- CSV format selection is honored.
- UTF-8 BOM is handled.
- Chrome, Apple, 1Password, Bitwarden, Generic, and headerless Generic CSV are supported.
- CSV delimiter detection now supports comma, semicolon, and tab-separated exports.
- Browser-side and firmware-side CSV size limits protect ESP32 memory.

### V2.1 recap
- Full UI redesign for device screens and portal.
- CSRF protection for POST actions.
- Delete via POST instead of GET.
- Portal login throttling.
- PBKDF2 increased to 120,000 iterations.
- Constant-time PIN verifier comparison.
- Safer edit forms that do not prefill stored passwords/TOTP secrets.
