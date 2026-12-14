# HBmenu-PRO MAX v1.0.0-Stable

Press **+** from the app browser or Start to open Zilla FTP. The button no longer exits hbmenu. Press **A** inside the FTP panel to start the server; pressing + alone does not start it. The shortcut leaves dialogs, NetLoader and active USB/FTP sessions alone. Use the Switch HOME button to leave the menu normally. A fatal startup error screen uses B to exit.

This branding update puts the dynamic Apps count directly above the fifth column using the tile's exact centerline. The Prism mark replaces the four-square Start icon and is used in the launcher header and the NRO app icon. App metadata names this build HBmenu-PRO MAX. The SD root filename remains hbmenu.nro.

Start shows USBDirect, Zilla FTP, Show / Hide folders, and Theme. The six category tabs remain in the bottom bar, and the L/R badges are bigger. Press B or tap outside Start to dismiss it. The app grid no longer opens a parent folder with B or opens the stock theme folder with Minus. B still closes panels and warnings.

Amber is the default when no palette has been saved. Existing palettes, categories and visibility preferences are retained. The app grid no longer automatically walks nested folders. It keeps standard hbmenu discovery for /switch/App.nro and app folders such as /switch/App/App.nro (or a sole NRO immediately inside an app folder). Existing manual categories are retained.

## Included TRANSFER2 fix

Zilla FTP reuses hbmenu’s network services instead of attempting a second socket driver initialization. This fixes a startup failure even while Wi-Fi is connected. The panel now distinguishes IPv4 lookup and listener errors. The USBDirect and FTP backends are unchanged.

## USBDirect and FTP

Both services start off. Open the desired panel from Start and press A to enable it. Only one can run at a time; the browser is suspended while a transfer panel is open.

- USBDirect: plug into the bottom USB-C port, then open the MTP device on the computer. Press A to eject; wait for Safe to unplug USB. The menu rejects ejection during a busy transfer. Y requests cancellation.
- Zilla FTP: use the private LAN IPv4 address shown, port 1337, passive mode and the on-screen login. Username is hbmenu; the password is generated for that session. Connect only from a trusted local network. FTP is not encrypted, and a signed-in client can write to the SD card. Disconnect the client and stop FTP when done. The server does not automatically restart on network failure.

Back up your existing hbmenu.nro and replace only that file at the SD root. First hardware check: open Start → Zilla FTP, press A, and check that the host and port appear. Then try one small disposable file in passive mode. Disconnect the client and stop FTP when done.

## Verification

Two native builds, Plus shortcut and transfer guard checks, reference rendering, and FTP host checks passed, including port-in-use recovery, listener restart, required login, and byte-identical passive upload/download. Native FTP has no calls to initialize or tear down the shared network driver. Switch 2 FTP startup and transfer still need hardware verification.

Source: ouncebrew/ounce-hbmenu b28851eac351bc5f41424a384de0c1daca33c3b7 via ALIGN1, with NS2xZilla 1.0.5-SMB5 USBDirect and FTP code. Build with libounce 20261127-1, OunceVK 20261123.1-1, and glslang 15.2.0 using make -j4 -f switch2/Makefile. Output: build/nro/nro/hbmenu.nro. For a relocated SDK whose pkg-config expects /opt, add DEFINES="-I$DEVKITPRO/portlibs/switch/include/freetype2".
