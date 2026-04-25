# Security Notes

## Included protections
- AES-256-GCM encrypted vault at rest.
- PBKDF2-HMAC-SHA256 key derivation from the device PIN.
- PBKDF2 iterations set to 120,000.
- PIN verifier comparison uses constant-time comparison.
- No default PIN: first boot forces local onboarding and PIN creation.
- Weak PIN rejection for repeated, sequential, mirrored, and common patterns.
- Auto-lock after inactivity.
- Retry penalty after repeated wrong device PIN attempts.
- Portal can only be opened after the vault is unlocked.
- Portal Wi-Fi password is generated and shown on the device, not echoed on the login page.
- Portal login code is shown only on the device display.
- Portal login throttling after repeated wrong portal codes.
- Authenticated portal session cookie uses `HttpOnly` and `SameSite=Strict`.
- CSRF token on portal forms, generated password, and local time sync requests.
- Destructive actions such as delete use POST + CSRF.
- Browser no-store headers and a restrictive Content-Security-Policy meta tag.
- Additional privacy/security headers: Referrer-Policy, Cross-Origin-Resource-Policy, and Permissions-Policy.
- Encrypted backup export/import flow.
- Backup export requires passphrase confirmation.
- Backup passphrase minimum length is 12 characters.
- Portal typing actions require on-device approval by default.
- Pending portal typing approvals expire automatically.
- Stored password and TOTP values are not prefilled in edit forms.

## Practical limits
This is an ESP32-based offline password manager. It is strong for a local physical device, but it is not a certified hardware security module.

Before public sale, test:
- hardware button behavior,
- USB/BLE HID on target operating systems,
- power loss during writes,
- CSV edge cases,
- backup/restore,
- long-running portal sessions,
- enclosure and physical tamper assumptions.

## User guidance
- Choose a non-obvious PIN.
- Keep the device physically safe.
- Close the portal after editing.
- Delete plaintext CSV exports from the computer/phone after import.
- Keep encrypted backups in at least two safe locations.
