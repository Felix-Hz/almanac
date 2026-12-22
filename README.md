<p align="center"><img src="assets/icon.svg" width="64" height="64" alt=""></p>

<h1 align="center">almanac</h1>

<p align="center">A small touchscreen dashboard for a Raspberry Pi: the time, the machine and the network, on a 3.5-inch panel.</p>

---

almanac runs on a Raspberry Pi 3 with a 480 by 320 SPI touch panel. It draws pages straight to the framebuffer with [LVGL](https://lvgl.io), with a navbar along the bottom, pages that turn on their own every 30 seconds, and a button that turns the screen off. It is one static binary of a few megabytes that uses about 1 MB of memory, needs no display server, and opens no network port.

## Pages

| Page    | Shows |
|---------|-------|
| Today   | Time, date, Auckland weather (tap for 7 days), ISO week, packages upgraded this week (tap for the list), uptime |
| System  | CPU temperature with a 10-minute trend, load, memory, power |
| Network | Internet status, Wi-Fi devices and the weakest signal, the router's speed test with its 7-day average, house traffic with its 7-day peak (tap either for the last 7 days), router errors |
| Settings | Auto-rotate interval, screen-off hours, which pages are on the bar, orientation, the running version and Check now for updates |

The grid tab on the bar opens All, a launcher with every page. Up to four pages can be pinned to the bar; auto-rotate cycles the pinned ones.

## Development

Everything builds in a pinned container, so the only requirement is Docker and a POSIX shell (Git Bash on Windows).

```sh
./dev make test        # unit tests under AddressSanitizer and UBSan
./dev make snapshots   # each page rendered to build/snapshots/*.png
./dev make pi          # static aarch64 binary at build/pi/almanac
./dev make fonts       # regenerate src/fonts from the pinned font sources
./dev --web make web   # browser preview at build/web/index.html
```

The browser preview is the same C code compiled to WebAssembly, with example data. Open `build/web/index.html` directly; click or touch the screen as you would the panel.

`./dev` builds the image from the `Dockerfile` on first use and runs the command inside it. The image pins Debian by digest, and LVGL, Zig and the fonts by checksum.

See [CONTRIBUTING.md](CONTRIBUTING.md) for how the code is laid out and how to add a page.

## Install on the Pi

Copy `deploy/` to the Pi and run `sudo sh deploy/install.sh` once, and again when `deploy/` changes. It creates an `almanac` system user, installs the latest release under `/opt/almanac`, and enables these units:

- `almanac.service` runs the dashboard as `almanac` with no network, a read-only system, access to only the framebuffer and input devices, and a 48 MB memory cap. It unbinds the text console from the panel while it runs.
- `almanac-update.timer` runs `update.sh` daily at about 05:15 NZ time. It downloads the latest release, checks its SHA-256, runs `--selftest` as `almanac`, switches the `current` link, and rolls back if the service does not stay up. A release that fails is not tried again.
- `almanac-update.path` runs the same updater when Check now in Settings writes `/var/lib/almanac/update-request`. The app gains no rights from it: it can only ask for the fixed update, and the updater writes its result to `/run/almanac/update` for Settings to show.

Releases are built by the `release` workflow when a `v*` tag is pushed, with a build attestation (`gh attestation verify almanac-aarch64 --repo Felix-Hz/almanac`).

## Fetched data

Data from the internet comes through one reusable fetcher, so the app itself keeps no network access. `deploy/fetch.d/{name}.conf` names an HTTPS `URL` and a `MAX_BYTES` cap; `almanac-fetch@{name}.timer` runs `fetch.sh {name}` every 30 minutes as the `almanac-net` user and replaces `/run/almanac/{name}` whole. To add a source, add a `.conf`, re-run the installer, and read the file in `source_live.c` with an age limit. Weather is the first source: Auckland from [Open-Meteo](https://open-meteo.com) (CC BY 4.0), shown as unavailable when older than 3 hours.

## Storage

Nothing grows on the SD card. Fetched data and the router feed live in `/run/almanac`, which is RAM, each file overwritten in place and capped in size. Settings are one file of about 60 bytes in `/var/lib/almanac`, written only when you change something. The network's last 7 days are hourly totals in the same folder, at most about 15 KB, rewritten once an hour and on shutdown, with older hours dropped. Logs go to the journal, which is capped at 50 MB. The updater keeps two releases.

## Router feed

Network figures come from the router over SSH, through one fixed read-only command, `deploy/router/almanac-feed`. The installer makes the Pi's key; to switch the feed on:

1. Copy `deploy/router/almanac-feed` to the router as `/usr/libexec/almanac-feed`, mode 755.
2. Add the Pi's `/etc/almanac/router_key.pub` to the router's `/etc/dropbear/authorized_keys`, prefixed with `no-port-forwarding,no-agent-forwarding,no-X11-forwarding,no-pty,command="/usr/libexec/almanac-feed" `.
3. On the Pi: `ssh-keyscan -t ed25519 192.168.10.1 | sudo tee /etc/almanac/router_known_hosts`, check the fingerprint, then `sudo systemctl enable --now almanac-feed`.
4. For the speed test, copy `deploy/router/almanac-speed` to the router as `/usr/libexec/almanac-speed`, mode 755, add `17 3,9,15,21 * * * /usr/libexec/almanac-speed` to `/etc/crontabs/root`, and list both scripts in `/etc/sysupgrade.conf`.

The speed test runs on the router because it sits on the line: the Pi's own Wi-Fi is slower than the connection. It downloads from Cloudflare's speed-test servers over plain HTTP in four streams for 5 seconds, which the router's CPU keeps up with, and measures the WAN counter. Each test uses about the line speed times 6 seconds, roughly 400 MB at 500 Mb/s. The result stays in the router's RAM until the feed passes it on; while a test runs, the Pi leaves that traffic out of the house's figures.

Name devices in `/etc/almanac/devices.conf`, one `MAC name` per line. Without a name there, a device shows its DHCP host name, or "Private device" for a randomised MAC.

## Running by hand

```sh
almanac [--fb /dev/fb1] [--touch /dev/input/event0] [--rotate 90|270]
```

`--rotate` sets the starting orientation, and Flipped in Settings turns it half a turn from there. Touch calibration is always in the `--rotate 90` frame, so it holds in every orientation.

`ALMANAC_TOUCH` adjusts the touch panel, comma separated: `swap` swaps the axes, `invx` and `invy` flip an axis from the default, `cal=XMIN:XMAX:YMIN:YMAX` sets the raw range, and `debug` logs each tap.

## Licence

MIT, see [LICENSE](LICENSE). The bundled fonts are Newsreader, Instrument Sans and JetBrains Mono under the SIL Open Font License 1.1; their licences are in [licences/](licences/).
