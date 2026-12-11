# Changelog

All notable changes to this project will be documented in this file.

## 1.0.9 (L92)

* The homescreen card now closes even when WebKit refuses `window.close()`.
  When the page keeps more than one history entry, the first attempt (direct
  page open) is not enough, so the page also sends a small ELF to elfldr after
  the payload. That ELF asks the home screen to come back, which removes the
  browser card, the same call the installer uses.

## 1.0.8 (L92)

* The homescreen card now closes by itself after the exploit. The browser was
  opening the pointer page first and redirecting into the versioned app, which
  left two history entries and made WebKit refuse `window.close()` for the
  page's whole lifetime. The homescreen now opens the versioned app page
  directly, so the page keeps a single history entry and `window.close()`
  works, like the installer card.

## 1.0.7 (L92)

* The page now closes the browser card itself. After the payload is sent, it
  calls `window.close()`, which the PS5 browser accepts while the page has one
  history entry (seen on 13.60): the card closes and the home screen shows.
  WebKit refuses the call once the page has more history, so the installer's
  own request to the home screen stays as the fallback. The `/exit` call goes
  out 200 ms before the close, so the server still stops on request.

## 1.0.6 (L92)

* The browser card now closes. The card belongs to the home screen process, so
  app kill calls cannot reach it. The installer now loads
  `libSceShellUIUtil.sprx` and calls
  `sceShellUIUtilLaunchByUri("pshomeui:navigateToHome?bootCondition=psButton")`,
  the home screen's own home action, as the file manager payload does to leave
  its page. The process stays alive 1.5 s so the home screen can handle the
  request. The older kill, mini-app and back calls stay as fallbacks, with
  their answers in the log.

## 1.0.5 (L92)

* The progress bar stays a thin bar. A state change replaced the `progress`
  class with `success`, `error` or `indeterminate`, so the bar lost its size
  and filled the whole card as a large pill, hiding the log. The class is kept
  now, and `#progress` keeps its own size in CSS.
* The installer closes the screen in front of the user after the exploit. The
  browser shows the page as a card (a mini app), not as a big app, so the app
  kill call of 1.0.4 found nothing. It now tries, in order, the LncUtil kill on
  the running big app, the system kill on that app, `sceShellCoreUtilExitMiniApp`
  for the card, then the shell's back action. Each answer is written to the log.

## 1.0.4 (L92)

* Homescreen background now shows. The home screen reads `sce_sys/pic0.dds`
  (and `pic1.dds` for the launch screen), a BC7 DDS with a DX10 header; the
  `pic0.png` of 1.0.3 was ignored. `tools/gen_pic0_dds.py` builds the DDS from
  `assets/background.jpg`, and the installer writes both files and installs the
  title again.
* The app closes by itself after the exploit. The page runs inside the console
  browser, which a web page cannot close; the installer ELF runs in elfldr, so
  it asks the system to end the app in front 1.2 s after `/exit`.

## 1.0.3 (L92)

* The app now ends for real after the exploit: the process stops with
  `_exit(0)` instead of waiting on the server threads, the `/exit` call is
  unchanged, and the no-request timeout drops from 20 s to 12 s.
* Homescreen background: `sce_sys/pic0.png` (1920x1080) is written into the
  installed app and the title is installed again, because the home screen reads
  the picture only at install time.

## 1.0.2 (L92)

* New app icon: the L92 Relapse circular tile, used full-bleed on the homescreen.
* New background: the L92 Relapse artwork sits behind the installer page and
  the pointer page, dimmed so the text stays readable.

## 1.0.1 (L92)

* Homescreen app is now named **☠️☠️ L92 Relapse ☠️☠️**.
* The app quits right after the exploit: the page asks the server for `/exit`,
  and the server also stops itself after 20 s without a request. The ELF no
  longer stays in memory.
* Installer page rebuilt small: one 30rem card, one thin progress bar, no
  blurred background circles.
* Larger icon ring for the homescreen tile.

## 1.0.0 (L92)

* Rebranded as **Relapse Autoloader by L92**, new icon.
* HyperHEN.elf is now the payload: downloaded, sha256-pinned and sent right
  after the exploit.
* No interface on the exploit page: no log panel, progress bar, footer or
  system notifications.
* Faster start: the exploit, autoload script and payload ELF are fetched in
  parallel, and the redundant log round trips are removed.
* New installer page: modern card, animated progress bar, new pointer page.

## [v0.9.0] - 2026-12-07

### Dependencies
* Updated Wobkot to [`728f988`](https://github.com/ufm42/wobkot/tree/728f988)
  - Relapse now works fully offline.
* Updated [ps5-unified-autoloader](https://github.com/itsPLK/ps5-unified-autoloader) to v0.1.8
  - includes bundled [Payload Manager](https://github.com/itsPLK/ps5-payload-manager) v0.6.6
* Updated [ps5-elfldr](https://github.com/itsPLK/ps5-elfldr) to v0.28

### Changed
* Dropped the Poops payload; Wobkot Relapse is the only kernel exploit.

## [v0.8.4] - 2026-11-23

### Dependencies
* Updated Wobkot to [`452046e`](https://github.com/ufm42/wobkot/tree/452046e)
  - Added Relapse support for FW 3.00, 3.10, 3.20, 4.00, 4.02, 4.03, 4.50, and 4.51.

This expands supported firmware to **3.00–13.60**.

## [v0.8.3] - 2026-11-21

### Dependencies
* Updated Wobkot to [`8abe4a9`](https://github.com/ufm42/wobkot/tree/8abe4a9)
  - Updated offsets for FW 5.00, 5.02, 5.10, 5.50, 6.00, 6.02, and 6.50.

## [v0.8.2] - 2026-11-20

* Fixed FW 5.xx being rejected by the Wobkot adapter before exploitation.

### Dependencies
* Updated [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader)
  to commit [`073718c`](https://github.com/itsPLK/ps5-webkit-remote-loader/tree/073718c) (v0.3.1).

## [v0.8.1] - 2026-11-20

### Dependencies
* Updated Wobkot to [`38ad28e`](https://github.com/ufm42/wobkot/tree/38ad28e)
  - Added Relapse support for FW 5.00, 5.02, 5.10, and 5.50.
  - Updated offsets for FW 6.00, 6.02, 13.40, and 13.60.

This expands supported firmware to **5.00–13.60**.

## [v0.8.0] - 2026-11-20

* **Migrated to Wobkot**: Now uses [ufm42's Wobkot](https://github.com/ufm42/wobkot)
  base and Relapse implementation as the preferred exploit,
  with Poops used automatically as the fallback where appropriate.
  This expands supported firmware to **6.00–13.60**.

### Dependencies
* Updated [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader)
  to commit `2c87626`.

## [v0.7.1] - 2026-11-08

* **Fixed Poops stability**: A stability fix for Relapse in v0.7.0 was unintentionally affecting Poops, causing slower runs and more kernel panics.
* **Cleaned up Poops logging**: Poops now shows cleaner, less noisy output.

### Dependencies
* Updated [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader) to v0.2.2

## [v0.7.0] - 2026-11-06

Most of this release is changes in [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader), the shared base this project builds on. Main changes:

* **Switched Relapse to [notmaj0r](https://github.com/notmaj0r)'s [Lua implementation](https://github.com/notmaj0r/remote_lua_loader)**: Adapted to run through the remote loader's new Lua runtime (LuaK1t)
* **Fixed freezes/hangs during loading**: Resolved several causes of the loader hanging or freezing mid-load in the shared exploit runner.
* **Modular AppCache loading**: Replaced the monolithic single-file HTML bundle (with payloads inlined as base64) with a modular architecture staged into AppCache, cutting build artifact sizes substantially (`host.py` ~11.9MB → ~3.7MB, installer `.elf` ~3.9MB → ~2.1MB).
* **Automatic exploit selection**: Automatically selects the best exploit based on firmware version and network status:
  - **FW > 12.00 and FW <= 13.60**: Relapse (Poops does not support > 12.00)
  - **FW == 9.05**: Poops (Relapse does not support 9.05)
  - **Active network connection**: Relapse
  - **Offline (FW <= 12.00)**: Poops (works without active network connection)

### Dependencies
* Updated [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader) to v0.2.0
* Updated [ps5-unified-autoloader](https://github.com/itsPLK/ps5-unified-autoloader) to v0.1.7

## [v0.6.2] - 2026-10-28

- Updated [ps5-unified-autoloader](https://github.com/itsPLK/ps5-unified-autoloader) to v0.1.6
  - includes bundled [Payload Manager](https://github.com/itsPLK/ps5-payload-manager) v0.6.3
- Updated [ps5-elfldr](https://github.com/itsPLK/ps5-elfldr) to v0.27
- Updated [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader) to v0.1.2
  - Added Relapse support for FW 11.40 (credit: [@tidewell](https://github.com/tidewell), [@notmaj0r](https://github.com/notmaj0r))
## [v0.6.1] - 2026-10-08

* **9.05, 11.40 & 11.60**: Added missing offsets to fix Poops support.
  *(Note: Relapse remains unsupported on 9.05 and 11.40)*

## [v0.6.0] - 2026-10-07

### Unified Architecture & Upstream Remote Loader Base
* **Single Shared Base**: WebKit Autoloader is now built on top of [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader), unifying the userland exploit runner, ROP primitives, and payload pipeline across both Poops and Relapse.
* **Developer Iteration & Contributions**: Developers looking to experiment with, test, or improve Poops or Relapse can now do so easily in [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader) by loading payloads over the network (port 9027). Any improvements made in that repo can be contributed upstream to directly benefit both projects.

### Dropped umtx2 (FW <= 5.50)
* **Dropped Legacy umtx2 Support**: Support for firmwares 1.00–5.50 via umtx2 has been dropped in this release. That path was not receiving updates and was blocking development and architectural changes.
* **Future Lower Firmware Support**: Support for lower firmwares may be added back in the future if it is added to [ps5-webkit-remote-loader](https://github.com/itsPLK/ps5-webkit-remote-loader). Contributions to bring lower firmware support to the new unified base are welcome!

### Exploit & Stability Improvements
* **Relapse Stability**: Stability and reliability improvements for the Relapse chain.

---
For changelogs of previous releases, see [GitHub Releases](https://github.com/itsPLK/ps5-webkit-autoloader/releases).

