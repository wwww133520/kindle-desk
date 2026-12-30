<p align="center"><img src="assets/logo.png" width="72" alt="Kindle Desk"></p>
<h1 align="center">Kindle Desk</h1>
<p align="center">Turn a spare Kindle into a desk clock, calendar and notepad.</p>

[简体中文](README.md) · [Installation](#installation) · [Build](#build) · [Security](SECURITY.md)

![Kindle Desk](assets/cover.png)

[Download the PW4 ARM package](https://github.com/wwww133520/kindle-desk/releases/tag/v1.0.0)

**For a jailbroken Kindle Paperwhite 4.** The dashboard runs on the reader. The clock, calendar and saved notes work offline. Forecasts need internet access, and phone management uses your local network.

> v1.0.0 · Tested on a jailbroken Kindle Paperwhite 4 · Chinese UI · Beijing time · 59 mainland Chinese cities. The cover is a generated illustration. The app previews use sample data and a generic location label.

## Tap the time to switch faces

| Digital | Flip | Analog |
|:---:|:---:|:---:|
| [![Digital](assets/digital.png)](assets/digital.png) | [![Flip](assets/flip.png)](assets/flip.png) | [![Analog](assets/analog.png)](assets/analog.png) |

Reorder or hide sections in the home layout settings. Select any preview for the full-size image.

## Write on your phone, check off on Kindle

<img align="right" src="assets/phone.png" width="155" alt="Phone note sorting">

1. Open 待办 → 手机管理 and scan the QR code.
2. Enter the separate pairing code. Create a note, drag it within its priority group or pin it.
3. Tap 完成 on the Kindle to finish, or 稍后 to snooze for ten minutes.
4. Close management when done. Sessions last up to ten minutes.

You can also change the city, work hours and important dates. The QR code contains only the address. Use a trusted network because HTTP is unencrypted.

<br clear="all">

## Through the workday

| Forecast | Calendar | Work progress |
|:---:|:---:|:---:|
| [![Forecast](assets/weather.png)](assets/weather.png) | [![Calendar](assets/calendar.png)](assets/calendar.png) | [![Work progress](assets/progress.png)](assets/progress.png) |

| Focus timer | After hours |
|:---:|:---:|
| [![Focus timer](assets/focus.png)](assets/focus.png) | [![After hours](assets/evening.png)](assets/evening.png) |

Work progress excludes lunch and follows the 2026–2027 mainland Chinese holiday schedule. Enable the optional after-hours clock and tap 返回桌面 to return to the dashboard.

## Installation

1. A script launcher is required. Exit the old version and back up your files.
2. Merge the ARM package’s `documents` folder into the root of the Kindle user drive. Build source archives first.
3. Eject safely and start **Kindle Desk V36**. Hold the top right corner for three seconds to exit.
4. First launch copies missing data from older installations. V36 builds share `desk36`. Save new records before restoring a backup.

## Build

Use the [pinned toolchain](tools/versions.json) with full ICU. Set PYTHON and ZIG if needed. Tests use Windows, PowerShell 7, Edge and WebKit. [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md)

```sh
python -m pip install -r requirements.txt
npm ci
npx playwright install webkit
npm run build
npm test
```

Weather by [Open-Meteo](https://open-meteo.com/), free endpoint for non-commercial use only. Coordinates by [GeoNames](https://www.geonames.org/). [Notices](THIRD_PARTY_NOTICES.md) · [Provenance](PROVENANCE.md) · [Known limitations](UNRESOLVED.md)

Original code is licensed under [MIT](LICENSE.txt). This project is not affiliated with Amazon.
