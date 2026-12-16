<div align="center">

<img src="switch2/icon.jpg" alt="HBmenu-PRO MAX Prism logo" width="130">

# HBmenu-PRO MAX

**A modern homebrew menu for Nintendo Switch 2, built for KaiHEN.**

Liquid Glass-inspired interface · App organization · USBDirect · Zilla FTP

[![Latest release](https://img.shields.io/github/v/release/blueshockz47/HBMenu-PRO-MAX?label=Release)](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/blueshockz47/HBMenu-PRO-MAX/total?label=Downloads)](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases)
[![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](release-notes/LICENSES.md)

[**Download v1.0.0-Stable**](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.0-Stable) · [Installation guide](release-notes/START-HERE.md) · [Report an issue](https://github.com/blueshockz47/HBMenu-PRO-MAX/issues)

</div>

## About

HBmenu-PRO MAX is a customized Nintendo Switch 2 homebrew launcher based on **nx-hbmenu**, with a redesigned interface and integrated local file-transfer tools. It keeps homebrew browsing simple while offering useful controls directly from the Start menu.

## Features

- **Modern interface** — Liquid Glass-inspired app grid, custom Prism branding, themes, and clearer navigation hints.
- **Organize your apps** — Category dock, manual categorization, and folder visibility controls.
- **Homebrew discovery** — Find supported `.nro` apps in `/switch/` and standard app subfolders.
- **USBDirect** — Transfer files through a supported USB-C connection with on-screen controls.
- **Zilla FTP** — Access your microSD card from another device on a trusted local network.
- **Retained preferences** — Existing themes, categories, and visibility settings remain available.

## Screenshots

<div align="center">

<img src="2026121415371700-F7C842DDF96D6F312ACF26CAB70CC718L.jpg" alt="HBmenu-PRO MAX screenshot 1" width="85%">

<img src="2026121415375400-F7C842DDF96D6F312ACF26CAB70CC718L.jpg" alt="HBmenu-PRO MAX screenshot 2" width="85%">

<img src="2026121415381900-F7C842DDF96D6F312ACF26CAB70CC718L.jpg" alt="HBmenu-PRO MAX screenshot 3" width="85%">

</div>

## Installation

1. Download the **Install ZIP** from [v1.0.0-Stable](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.0-Stable).
2. Back up the existing `hbmenu.nro` at the **root of your microSD card**.
3. Extract the installation package and place its `hbmenu.nro` at the **microSD root**, replacing the previous file.
4. Insert the card and launch the homebrew menu through your existing supported KaiHEN setup.

**Important:** The expected filename is `hbmenu.nro`. Keep your existing `/switch/` apps and folders. This release does not install KaiHEN or provide proprietary system files.

Prefer the standalone NRO? You can also download [`hbmenu.nro`](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/download/v1.0.0-Stable/hbmenu.nro) directly.

## Basic controls

| Control | Action |
| --- | --- |
| **D-Pad / Stick** | Browse homebrew applications |
| **A** | Select or launch; start a selected transfer service in its panel |
| **B** | Close menus, panels, and warnings |
| **L / R** | Navigate category tabs |
| **+** | Open the Zilla FTP panel from the app browser |
| **Start menu** | Open USBDirect, Zilla FTP, folder visibility, and theme options |
| **HOME** | Leave the menu normally |

Button behavior depends on the active screen. See the [complete guide](release-notes/START-HERE.md) for additional controls and transfer instructions.

## File transfers

**Zilla FTP:** Open **Start → Zilla FTP** (or press **+** from the app browser), then press **A** to start the server. Use the displayed local IP address, port `1337`, passive FTP, username `hbmenu`, and the session-generated password. Pressing **+** by itself does **not** start the server.

**USBDirect:** Open **Start → USBDirect**, connect the supported USB-C port to your computer, and press **A** to start the service. Eject safely before unplugging.

The two services are not intended to run simultaneously. **FTP is unencrypted and allows authenticated SD-card writes:** use it only on a trusted local network, never expose port `1337` to the Internet, and stop the server when finished. Switch 2 FTP transfers should be validated on your hardware.

## Downloads and source

The [latest release page](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/latest) includes the installation ZIP, source archive, standalone NRO, and SHA-256 checksums. This repository also contains source code and native build files. Developers can consult [the build guide](release-notes/START-HERE.md).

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

## Prism Glass development

The `development/prism-glass-v2` branch is the v2.0 hardware candidate source. See [what changed](release-notes/PRISM-V2.md), the [Switch 2 acceptance checklist](release-notes/PRISM-HARDWARE.md) and [exact stable recovery](release-notes/V1-RECOVERY.md). The published v1.0.0-Stable release remains unchanged; do not install this branch as a loader update.
