# Dr. Passwords - Commercial Master Polish

This stage adds a showroom-style presentation layer while keeping the device simple and secure.

## Added
- Portal Showcase page at `/showcase`.
- More premium portal header with status chips.
- Stronger dashboard positioning and release identity section.
- Branding SVG assets in `branding/`.
- Visual identity notes and commercial release guidance.

## Not changed
- No weakening of device approval defaults.
- No cloud dependency.
- No external logo lookup.
- No new workflow that makes normal usage harder.

## Final hardware validation still required
Run a real PlatformIO build and test on the actual LILYGO T-Display-S3 1.9 inch hardware before public release or sale.

## Showroom assets included
- `showroom/index.html` - offline presentation page for the project.
- `showroom/screens/device-main-menu.svg` - main device UI mockup.
- `showroom/screens/device-boot.svg` - boot identity mockup.
- `showroom/screens/device-portal-ready.svg` - portal ready mockup.
- `showroom/screens/portal-dashboard.svg` - local portal dashboard mockup.

These files are presentation assets only. They do not affect firmware behavior.
