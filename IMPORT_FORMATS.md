# Import Formats

The Wi-Fi portal includes an **Import CSV** page.

## Supported sources
- Auto detect
- Chrome / Google Password Manager
- Apple Passwords CSV export
- 1Password CSV export
- Bitwarden CSV export
- Generic URL / username / password CSV files
- Generic headerless CSV in the order: `url, username, password` when **Generic CSV** is selected

## Improvements in V2.2
- The selected import format is honored.
- UTF-8 BOM at the beginning of CSV files is removed automatically.
- `otpauth://` URI secrets are decoded more reliably.
- Comma, semicolon, and tab-separated CSV files are detected.
- Browser-side and firmware-side import size caps protect ESP32 memory.
- Imports stop at the device vault limit to avoid memory pressure.

## Recommended workflow
1. Export CSV from the password manager on your computer or phone.
2. Connect to the device Wi-Fi portal.
3. Open **Import CSV**.
4. Pick the source format or leave it on Auto.
5. Upload or paste the CSV.
6. Import.
7. Review your accounts.
8. Delete the plaintext CSV from the host device.
9. Create an encrypted backup from Dr. Passwords after confirming the import.
