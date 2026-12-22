<h1 align="center">almanac</h1>

<p align="center">A small touchscreen dashboard for a Raspberry Pi: the time, the machine and the network, on a 3.5-inch panel.</p>

---

almanac runs on a Raspberry Pi 3 with a 480 by 320 SPI touch panel. It draws pages straight to the framebuffer with [LVGL](https://lvgl.io), with a navbar along the bottom, pages that turn on their own every 30 seconds, and a button that turns the screen off. It is one static binary of a few megabytes that uses about 1 MB of memory, needs no display server, and opens no network port.

## Pages

| Page    | Shows |
|---------|-------|
| Today   | Time, date, ISO week, packages upgraded this week (tap for the list), uptime |
| System  | CPU temperature with a 10-minute trend, load, memory, power |
| Network | Internet status, signal, devices connected, router errors, throughput |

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

Copy `deploy/` to the Pi and run `sudo sh deploy/install.sh` once. It creates an `almanac` system user, installs the latest release under `/opt/almanac`, and enables two units:

- `almanac.service` runs the dashboard as `almanac` with no network, a read-only system, access to only the framebuffer and input devices, and a 48 MB memory cap. It unbinds the text console from the panel while it runs.
- `almanac-update.timer` runs `update.sh` daily at about 05:15 NZ time. It downloads the latest release, checks its SHA-256, runs `--selftest` as `almanac`, switches the `current` link, and rolls back if the service does not stay up. A release that fails is not tried again.

Releases are built by the `release` workflow when a `v*` tag is pushed, with a build attestation (`gh attestation verify almanac-aarch64 --repo Felix-Hz/almanac`).

## Router feed

Network figures come from the router over SSH, through one fixed read-only command, `deploy/router/almanac-feed`. The installer makes the Pi's key; to switch the feed on:

1. Copy `deploy/router/almanac-feed` to the router as `/usr/libexec/almanac-feed`, mode 755.
2. Add the Pi's `/etc/almanac/router_key.pub` to the router's `/etc/dropbear/authorized_keys`, prefixed with `no-port-forwarding,no-agent-forwarding,no-X11-forwarding,no-pty,command="/usr/libexec/almanac-feed" `.
3. On the Pi: `ssh-keyscan -t ed25519 192.168.10.1 | sudo tee /etc/almanac/router_known_hosts`, check the fingerprint, then `sudo systemctl enable --now almanac-feed`.

Name devices in `/etc/almanac/devices.conf`, one `MAC name` per line. Without a name there, a device shows its DHCP host name, or "Private device" for a randomised MAC.

## Running by hand

```sh
almanac [--fb /dev/fb1] [--touch /dev/input/event0] [--rotate 90|270]
```

`ALMANAC_TOUCH` adjusts the touch panel, comma separated: `swap` swaps the axes, `invx` and `invy` flip an axis from the default, `cal=XMIN:XMAX:YMIN:YMAX` sets the raw range, and `debug` logs each tap.

## Licence

MIT, see [LICENSE](LICENSE). The bundled fonts are Newsreader, Instrument Sans and JetBrains Mono under the SIL Open Font License 1.1; their licences are in [licences/](licences/).
