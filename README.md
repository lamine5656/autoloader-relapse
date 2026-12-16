<p align="center">
 <img src="./assets/icon.svg" width="128" />
</p>
<h1 align="center">Relapse Autoloader</h1>
<p align="center"><b>by L92</b></p>
&nbsp;
<p align="center">Runs the PS5 WebKit exploit and HyperHEN directly from the homescreen.<br>Supports firmwares <b>3.00&ndash;13.60</b>.</p>

## What it does

- **No interface.** The exploit page is black. It starts the chain and the payload immediately, with no menu, no log panel and no notifications.
- **HyperHEN after the exploit.** `HyperHEN.elf` is sent to `elfldr` as soon as the exploit starts elfldr on port 9021.
- **Fully offline.** After the one-time install, everything is served from the console. No third-party DNS.
- **One homescreen shortcut.** Launch **Relapse Autoloader** and it runs.
-   **Closes itself.** The page calls `window.close()` right after the payload is handed to elfldr, so the browser card closes and the home screen comes back. The page has one history entry, which the PS5 browser needs for that close. If it refuses, the page sends a small `close_card.elf` to elfldr that asks the home screen to come back (and the installer asks the home screen again itself when it is still running, during setup). The background art shows behind the tile.

## Install

### Already jailbroken

1. Download `relapse-autoloader-installer_vX.Y.Z.elf` from the [Releases](https://github.com/lamine5656/autoloader-relapse/releases) page.
2. Send it to the PS5 with `elfldr`, or launch it from Payload Manager.
3. The installer opens the browser, caches the page, creates the **Relapse Autoloader** app, and exits.
4. **Reboot once**, then launch **Relapse Autoloader** from the homescreen.

### Not jailbroken yet

1. Download `relapse-autoloader-host.py` (or the `.exe`) from [Releases](https://github.com/lamine5656/autoloader-relapse/releases) and run it on a PC on the same network.
2. On the PS5, set the network DNS server to the PC IP address.
3. Open **User's Guide** from Settings to run the installer.
4. **Reboot once**, then launch **Relapse Autoloader** from the homescreen.

## Payload

The build sends `HyperHEN.elf` after the exploit. It is downloaded and checked
against a pinned sha256 in `tools/download_deps.sh`.

To use another ELF, pass it at build time:

```sh
make page PAYLOAD_BIN=path/to/payload.elf
```

## For developers

`payloads/autoloader.js` is the orchestrator: it probes port 9021, probes uid 0,
pre-fetches the exploit, `autoload.js` and the payload ELF **in parallel**, runs
Wobkot Relapse, then runs `autoload.js` to stream the ELF to elfldr.

Build both release artifacts with `./build_release.sh` (Docker required).
Run `make test` for the local checks and `make dev` for a local preview.
See [ARCHITECTURE.md](ARCHITECTURE.md).

## Credits

This project is built on the work of the PS5 homebrew scene. The GPL-3.0
license requires these credits to stay.

* **[ufm42](https://github.com/ufm42)** — [Wobkot](https://github.com/ufm42/wobkot), the active userland, ROP, and Relapse base
* **[soniciso1](https://github.com/soniciso1)**, **[ntfargo](https://github.com/ntfargo)** & contributors — [Relapse](https://github.com/soniciso1/relapse)
* **[john-tornblom](https://github.com/john-tornblom)** — [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk/) and [elfldr](https://github.com/ps5-payload-dev/elfldr)
* **[itsPLK](https://github.com/itsPLK)** — [ps5-webkit-autoloader](https://github.com/itsPLK/ps5-webkit-autoloader) and [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader), the base of this project
* Everyone else contributing to the PS5 homebrew scene.

## Disclaimer

This tool is provided as-is for research and development purposes only. Use at your own risk. The developer is not responsible for any damage, data loss, or consequences resulting from the use of this software.

## License

This project is licensed under the GPL-3.0 License.
