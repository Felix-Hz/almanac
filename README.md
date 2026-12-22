<h1 align="center">almanac</h1>

<p align="center">A small touchscreen dashboard for a Raspberry Pi: the time, the machine and the network, on a 3.5-inch panel.</p>

---

almanac runs on a Raspberry Pi 3 with a 480 by 320 SPI touch panel. It draws pages straight to the framebuffer with [LVGL](https://lvgl.io), with a navbar along the bottom, pages that turn on their own every 30 seconds, and a button that turns the screen off. It is one static binary of a few megabytes that uses about 1 MB of memory, needs no display server, and opens no network port.

## Pages

| Page    | Shows |
|---------|-------|
| Today   | Time, date, ISO week, packages upgraded this week, uptime |
| System  | CPU temperature, load, memory, power (in progress) |
| Network | Signal, devices connected, router errors, throughput (in progress) |

## Development

Everything builds in a pinned container, so the only requirement is Docker and a POSIX shell (Git Bash on Windows).

```sh
./dev make test        # unit tests under AddressSanitizer and UBSan
./dev make snapshots   # each page rendered to build/snapshots/*.png
./dev make pi          # static aarch64 binary at build/pi/almanac
./dev make fonts       # regenerate src/fonts from the pinned font sources
```

`./dev` builds the image from the `Dockerfile` on first use and runs the command inside it. The image pins Debian by digest, and LVGL, Zig and the fonts by checksum.

See [CONTRIBUTING.md](CONTRIBUTING.md) for how the code is laid out and how to add a page.

## Running on the Pi

```sh
almanac [--fb /dev/fb1] [--touch /dev/input/event0] [--rotate 90|270]
```

`ALMANAC_TOUCH` adjusts the touch panel, comma separated: `swap` swaps the axes, `invx` and `invy` flip an axis from the default, `cal=XMIN:XMAX:YMIN:YMAX` sets the raw range, and `debug` logs each tap.

## Licence

MIT, see [LICENSE](LICENSE). The bundled fonts are Newsreader, Instrument Sans and JetBrains Mono under the SIL Open Font License 1.1; their licences are in [licences/](licences/).
