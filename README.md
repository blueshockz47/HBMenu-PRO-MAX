<div align="center">

<img src="switch2/icon.jpg" alt="HBmenu-PRO MAX Prism logo" width="130">

# HBmenu-PRO MAX

**A modern homebrew menu for Nintendo Switch 2, built for KaiHEN.**

Liquid Glass-inspired interface · Custom layouts · USBDirect · Zilla FTP

[![Latest release](https://img.shields.io/github/v/release/blueshockz47/HBMenu-PRO-MAX?label=Release)](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/blueshockz47/HBMenu-PRO-MAX/total?label=Downloads)](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](release-notes/LICENSES.md)

[**Download v1.0.2**](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.2) · [Installation](#installation) · [Report an issue](https://github.com/blueshockz47/HBMenu-PRO-MAX/issues)

</div>

## About

HBmenu-PRO MAX is a customized Nintendo Switch 2 homebrew launcher based on **nx-hbmenu**, with a redesigned interface and integrated local file-transfer tools. It keeps homebrew browsing simple while offering useful controls directly from the Start menu.

## What's new in v1.0.2

A focused controller-navigation and usability update for the Prism Glass interface.

- **Pin / Unpin** — The X button now uses Pin / Unpin instead of Star / Unstar.
- **App Options shortcut fix** — Removed ZL/ZR library paging to prevent conflicts with ZL + X.
- **Category navigation** — L/R category switching remains available.
- **Control Center** — ZL + ZR remains available.

### Prism Glass features retained from v1.0.1

- **Appearance** — Arctic White and Glass Grid as the default presentation, with refreshed red, blue and yellow Prism branding.
- **Library views** — Glass Grid, Cover Flow, Showcase and Compact List; cycle layouts with R3.
- **Cleaner navigation** — Aligned app counter and controller hints, streamlined settings and app options, and dedicated pin controls.
- **Start menu** — Refined tool layout with USBDirect, Zilla FTP and NetLoader.

## Core features

- Liquid Glass-inspired interface, original NRO app icons and selectable themes.
- Discover homebrew apps in standard `/switch/` locations.
- Integrated USBDirect and Zilla FTP for local file transfers.
- Controller-friendly application browsing and appearance customization.

## Screenshots

Prism Glass interface screenshots from v1.0.1.

<div align="center">

<img src="2026121702574700-F7C842DDF96D6F312ACF26CAB70CC718L.jpg" alt="HBmenu-PRO MAX screenshot 1" width="85%">

<img src="2026121702580400-F7C842DDF96D6F312ACF26CAB70CC718L.jpg" alt="HBmenu-PRO MAX screenshot 2" width="85%">

<img src="2026121702582500-F7C842DDF96D6F312ACF26CAB70CC718L.jpg" alt="HBmenu-PRO MAX screenshot 3" width="85%">

</div>

## Installation

1. Download the **Install ZIP** from [v1.0.2](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.2).
2. Back up the existing `hbmenu.nro` at the **root of your microSD card**.
3. Extract the installation package and place its `hbmenu.nro` at the **microSD root**, replacing the previous file.
4. Insert the card and launch the homebrew menu through your existing supported KaiHEN setup.

**Important:** The expected filename is `hbmenu.nro`. Keep your existing `/switch/` apps and folders. This release does not install KaiHEN or provide proprietary system files.

Prefer the standalone NRO? You can also download [`hbmenu.nro`](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/download/v1.0.2/hbmenu.nro) directly.

## Basic controls

| Control | Action |
| --- | --- |
| **D-Pad / Stick** | Browse homebrew applications |
| **A** | Select or launch |
| **B** | Close menus and panels |
| **R3** | Cycle library layouts |
| **X** | Pin / Unpin selected application |
| **ZL + X** | App Options |
| **L / R** | Switch categories |
| **ZL + ZR** | Open Control Center |
| **Start menu** | Access transfer tools, NetLoader and settings |
| **HOME** | Leave the menu normally |

Follow the on-screen button hints for the active screen.

## File transfers

**Zilla FTP:** Open **Start → Zilla FTP**, then press **A** to start the server. Use the displayed local IP address, port `1337`, passive FTP, username `hbmenu`, and the session-generated password.

**USBDirect:** Open **Start → USBDirect**, connect the supported USB-C port to your computer, and press **A** to start the service. Eject safely before unplugging.

The two services are not intended to run simultaneously. **FTP is unencrypted and allows authenticated SD-card writes:** use it only on a trusted local network, never expose port `1337` to the Internet, and stop the server when finished. Switch 2 FTP transfers should be validated on your hardware.

## Downloads and source

| Download | Description |
| --- | --- |
| [Installation ZIP](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/download/v1.0.2/HBMenu-PRO-MAX-v1.0.2-Install.zip) | Ready-to-install package |
| [hbmenu.nro](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/download/v1.0.2/hbmenu.nro) | Standalone launcher |
| [Source ZIP](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/download/v1.0.2/HBMenu-PRO-MAX-v1.0.2-Source.zip) | Uploaded v1.0.2 source package |
| [SHA-256 checksums](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/download/v1.0.2/SHA256SUMS.txt) | Download integrity verification |

For previous versions, see [v1.0.1](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.1) and [v1.0.0-Stable](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.0-Stable). The [original setup and build guide](release-notes/START-HERE.md) describes that earlier release. Use the uploaded version-specific source ZIP for v1.0.2; the repository source tree and tag may not yet reflect the new package.

## Credits

- **Project customization and interface:** [blueshockz47](https://github.com/blueshockz47) — HBmenu-PRO MAX and SwitchNest projects.
- **Original homebrew menu:** the **nx-hbmenu authors and contributors**, whose work this project builds upon.
- **Switch 2 homebrew toolchain:** the **Ounce / libounce / OunceVK contributors**.
- **File transfers:** the **NS2xZilla**, USBDirect, and FTP engine contributors. Their respective attribution and license notices are retained in the source tree.

Thanks to the wider homebrew community and testers.

## License

HBmenu-PRO MAX's combined distribution is documented as **GPL-3.0-or-later**, with original component licenses and notices retained. The upstream nx-hbmenu portions retain their **ISC license**. See [license details and third-party notices](release-notes/LICENSES.md), [upstream ISC license](LICENSE.md), and the vendored third-party license files.

This is an independent community project, not affiliated with or endorsed by Nintendo. No Nintendo firmware, keys, or copyrighted games are included.

---

<div align="center">

### Support the project

If you enjoy HBmenu-PRO MAX and the other SwitchNest homebrew projects, you can support continued development.

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20development-FF5E5B?logo=kofi&logoColor=white)](https://ko-fi.com/blueshock47)

**Made by [blueshockz47](https://github.com/blueshockz47)**

</div>
