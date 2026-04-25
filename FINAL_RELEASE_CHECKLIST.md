# Final Release Checklist - T-Display-S3 1.9 Dedicated Build

Use this checklist before sharing or selling the firmware.

## Build and Upload

- [ ] PlatformIO build succeeds with `lilygo-t-display-s3-1_9`.
- [ ] Firmware uploads to the real LILYGO T-Display-S3 1.9 board.
- [ ] Serial monitor opens at 115200 baud.

## Hardware

- [ ] Screen orientation is correct.
- [ ] Backlight works over USB.
- [ ] Backlight works on battery.
- [ ] OK / upper button works.
- [ ] BACK / lower button works.
- [ ] Long press detection feels comfortable.

## UX

- [ ] First-run PIN setup is clear.
- [ ] Weak PINs are rejected.
- [ ] PIN confirmation works.
- [ ] Main navigation is easy.
- [ ] Account list is readable.
- [ ] TOTP screen is readable.
- [ ] Portal Ready screen clearly shows SSID, password, code, and address.

## Portal

- [ ] Portal starts from the device.
- [ ] Phone/computer can connect to the AP.
- [ ] Browser opens `192.168.4.1`.
- [ ] Portal login code works.
- [ ] Help page is readable.
- [ ] Add/edit/delete account flow works.
- [ ] Settings page works.

## Security

- [ ] There is no default PIN.
- [ ] Device approval is enabled by default.
- [ ] Portal-triggered typing requires device confirmation.
- [ ] CSRF-protected POST actions work.
- [ ] Backup export requires a strong passphrase.
- [ ] PIN lockout/penalty works.

## Data

- [ ] CSV import works with Chrome / Google exports.
- [ ] CSV import works with Apple Passwords exports.
- [ ] CSV import works with Bitwarden exports.
- [ ] CSV import works with 1Password exports.
- [ ] TOTP works after time sync.
- [ ] Backup export/import works.
- [ ] Data persists after reboot.
