# Quick Start - LILYGO T-Display-S3 1.9 Dedicated Build

This package targets only the **LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789** board.

## PlatformIO

1. Install VS Code.
2. Install the PlatformIO extension.
3. Open this project folder.
4. Connect the T-Display-S3 board by USB-C.
5. Build:

```bash
pio run -e lilygo-t-display-s3-1_9
```

6. Upload:

```bash
pio run -e lilygo-t-display-s3-1_9 -t upload
```

7. On first boot, create a new PIN on the device.
8. Open Settings -> Secure Portal to add accounts or import CSV.

## If upload mode is needed

Hold BOOT, press RESET, release RESET, then release BOOT and upload again.

## If the display stays dark on battery

GPIO15 must be HIGH to enable display power. This firmware enables the display power pin automatically.
