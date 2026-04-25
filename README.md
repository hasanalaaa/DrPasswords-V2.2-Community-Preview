# Dr. Passwords V2.2 - LILYGO T-Display-S3 1.9 Dedicated Build

This package is a dedicated build of **Dr. Passwords V2.2** for one hardware target only:

**LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789**

It is not a generic multi-board release. The PlatformIO configuration, TFT_eSPI display setup, button pins, display power pin, Arduino IDE files, and documentation are all locked to the T-Display-S3 1.9 inch ESP32-S3 board.

## Target Hardware

- Board: LILYGO T-Display-S3 1.9 inch
- MCU: ESP32-S3
- Display: ST7789 / ST7789V
- Resolution: 170x320
- Display bus: 8-bit parallel
- Flash target: 16MB
- PSRAM target: OPI PSRAM
- USB: USB-C
- Wireless: Wi-Fi + BLE

This firmware is **not** intended for the older T-PicoC3 RP2040 + ESP32-C3 board or for 1.14 inch T-Display boards.

## What This Firmware Does

Dr. Passwords is a local hardware password manager concept with:

- Encrypted local vault
- First-run PIN setup with no default `1234` PIN
- Weak PIN rejection
- Physical button navigation
- USB/BLE HID credential typing
- TOTP code support
- CSV import
- Encrypted backup export
- Local Wi-Fi portal for account management
- Professional dark UI on the device display
- Professional local portal UI for browser-based management
- Offline brand-style account icons
- Device approval enabled by default for sensitive portal-triggered typing actions

## Professional UI Included

The dedicated T-Display-S3 build keeps the upgraded professional interface set:

- Boot screen
- First Setup / Onboarding screen
- PIN lock screen
- Home screen
- Accounts list
- Favorites list
- Account action screen
- TOTP screen
- Settings screen
- Portal Ready screen
- Browser portal login page
- Browser portal dashboard
- Add/edit account pages
- CSV import page
- Backup/export page
- Settings page
- Help page

The device UI is tuned for the T-Display-S3 170x320 display in landscape mode.

## Button Controls

- Short press **OK / upper button**: move down, advance, or change the current PIN digit depending on the screen.
- Short press **BACK / lower button**: move up, move to the next PIN digit, or go back depending on the screen.
- Long press **OK**: open, confirm, unlock, or run the selected action.
- Long press **BACK**: go back, clear PIN entry, lock the device, or close the current screen depending on context.

## First Boot

There is no default PIN.

On first boot, the device opens First Setup and requires the user to create and confirm a new 4-digit PIN. Weak PINs such as `1234`, `4321`, `0000`, `1111`, repeated patterns, and sequential patterns are rejected.

## Build with PlatformIO

Open this folder in VS Code with PlatformIO installed, then build:

```bash
pio run -e lilygo-t-display-s3-1_9
```

Upload:

```bash
pio run -e lilygo-t-display-s3-1_9 -t upload
```

Serial monitor:

```bash
pio device monitor -b 115200
```

## Arduino IDE

Arduino IDE files are included in the `arduino_ide/` folder. PlatformIO is recommended, but the Arduino IDE package is included for users who prefer a single-file sketch.

Use the included:

- `arduino_ide/README_ARDUINO_IDE.md`
- `arduino_ide/PASTE_THIS_IN_ARDUINO_IDE.ino`
- `arduino_ide/DrPasswords_V2_SingleFile.ino`

The generated Arduino sketches include the T-Display-S3 TFT_eSPI Setup206 pin definitions directly in the file.

## Local Wi-Fi Portal

From the device Settings screen, start the Secure Portal. The device displays:

- Wi-Fi SSID
- Wi-Fi password
- Portal code
- Browser address

Connect your phone or computer to the shown network and open `192.168.4.1`. The portal includes a Help page explaining setup, buttons, CSV import, backups, and secure typing behavior.

## CSV Import

The importer supports common password export formats:

- Chrome / Google Password Manager
- Apple Passwords
- Bitwarden
- 1Password
- Generic CSV

Supported delimiters include comma, semicolon, and tab-separated CSV files.

## Security Defaults

- No default PIN
- Mandatory first-run PIN setup
- Weak PIN rejection
- PBKDF2-HMAC-SHA256 key derivation
- Constant-time verifier comparison
- CSRF protection for portal POST actions
- Account deletion through POST, not GET
- Portal login throttling
- Portal cookies set with `HttpOnly` and `SameSite=Strict`
- Device approval enabled by default for portal-triggered credential typing
- Encrypted backup export requires a minimum 12-character passphrase

## Final Hardware Validation Checklist

Before publishing, selling, or relying on this build, test on real LILYGO T-Display-S3 1.9 hardware:

- PlatformIO build
- Firmware upload
- First-run PIN setup
- PIN change flow
- Button navigation
- Display orientation and backlight
- USB HID typing
- BLE HID pairing and typing
- Wi-Fi portal startup and login
- Portal help page
- Device approval for portal-triggered typing
- Add/edit/delete account flow
- CSV import using real exports
- TOTP after time sync
- Backup export/import
- Reboot persistence

## Important Note

This is a dedicated community build for the T-Display-S3 1.9 inch ESP32-S3/ST7789 board. It should still be compiled and tested on real hardware before being considered production-ready.

## Showroom presentation assets

This package includes a lightweight offline presentation page at `showroom/index.html` plus SVG mockups for the device UI and local portal. These files are useful for GitHub previews, community review, and commercial/product presentation. They are documentation assets only and do not affect firmware behavior.


## Showroom / Commercial Polish

This package includes a lightweight presentation kit for reviewers and community posts:

- `showroom/index.html` - browser preview page.
- `showroom/device-ui-preview.svg` - static device UI showcase.
- `showroom/portal-dashboard-preview.svg` - static portal showcase.
- `branding/` - original Dr. Passwords mark and wordmark SVG assets.
- `docs/commercial/` - presentation and release wording guidance.

These files are optional presentation assets and are not required by the firmware.
