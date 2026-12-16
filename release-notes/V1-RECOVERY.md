# HBmenu-PRO MAX v1.0.0-Stable recovery and native build

The unchanged [published release](https://github.com/blueshockz47/HBMenu-PRO-MAX/releases/tag/v1.0.0-Stable), source commit `103ae87b444fa3d23bd421b9d9eff21e497d58c8`, is the rollback reference. Do not substitute a locally rebuilt NRO for the release asset if restoring the exact stable bytes.

| Released file | SHA-256 |
| --- | --- |
| `HBmenu-PRO-MAX-v1.0.0-Stable-Install.zip` | `caff6ef52f90b02f4696955980cada93c68cfd138ccc8115b0903a4b4a2fc8d6` |
| `HBmenu-PRO-MAX-v1.0.0-Stable-Source.zip` | `707015fc278ae9a689f84aa320039733c7b4f6ce1321713310174001b0eeb678` |
| `hbmenu.nro` (standalone or extracted from Install) | `da6baa1af0723a7d30a5a9daeefa6298e48a641289f86191b980967a351e82b1` |

### Hardware rollback

1. Close the menu and power off before removing the microSD.
2. Back up the current SD-root `hbmenu.nro` to a separate location. Back up settings as well if a future version changes their format.
3. Verify the stable file's checksum before copying. On Windows PowerShell, run `Get-FileHash .\hbmenu.nro -Algorithm SHA256`; on Linux, `sha256sum hbmenu.nro`.
4. Copy only verified `hbmenu.nro` to the SD root. Safely eject, reinsert the microSD and open the menu normally. Do not delete `/switch`, settings, games or saves.

The current audit verified the two release ZIP SHA-256 values, source ZIP CRCs and the NRO extracted directly from Install against the standalone NRO. Hardware was not used.

### Build prerequisites and result

Native Switch 2 build uses `make -f switch2/Makefile` from the source directory. Use devkitA64 GCC 15.2.0, libounce 20261127-1, OunceVK 20261123.1-1, libkaihen 20261201.1-1 and glslang 15.2.0. The official stable source also references those tool versions. Python 3 is required to pack ROMFS assets. For a relocated SDK (whose .pc files assume `/opt/devkitpro`), set:

```sh
export DEVKITPRO=/absolute/path/to/verified/devkitpro
export DEVKITA64="$DEVKITPRO/devkitA64"
export PATH="/absolute/path/to/verified/glslang/bin:$DEVKITPRO/tools/bin:$DEVKITA64/bin:$PATH"
export C_INCLUDE_PATH="$DEVKITPRO/portlibs/switch/include/freetype2:$DEVKITPRO/portlibs/switch/include/harfbuzz:$DEVKITPRO/portlibs/switch/include/libpng16"
make -j3 -f switch2/Makefile
sha256sum build/nro/nro/hbmenu.nro
```

A separate extraction of the published Source ZIP compiled and linked. It emitted a 12,032,748-byte NRO, SHA-256 `14377f5c5c7346cca0e26b62905225f814b0219675352fcebbe5e6d1a9ca17f7` for that run. Core executable bytes differ from the distributed file only in the two copies of the GNU build ID (38 changed bytes); the icon and NACP are byte-identical; all 15 embedded assets have matching payload SHA-256, with different embedded ZIP timestamps. The published NRO has not been replaced and is the byte-exact rollback copy.

The draft CI uses manual dispatch only, read-only repository permissions, no secrets and no hosted publication. The exact SDK package blobs are checksum locked. A local native build is not evidence that the draft workflow ran on GitHub.
