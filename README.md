# CYBERPING

**English** | [日本語](README.ja.md)

Version 1.0.0

A network status viewer and speed test for an MSX connected through ESERAMair, drawn as a rainy cyberpunk city. One screen shows transfer speed, connection quality, IP addresses and the router model.

![Result screen](docs/screenshot.png)

(The screenshots were taken in an emulator on a PC. The numbers, IP addresses and router name are test data.)

## Requirements

- MSX2, MSX2+ or MSX turbo R with **128KB VRAM** (SCREEN 7 is required)
- ESERAMair with Wi-Fi already set up (the TCP/IP UNAPI is used)

| Configuration | Status |
|---|---|
| Sony HB-F1XV (MSX2+) + ESERAMair (FW v1.5) | Verified on a real machine |
| Other MSX2 / MSX2+ / turbo R | Should work, but not verified |
| Other cartridges with a TCP/IP UNAPI | Not verified |

## Usage

Put `CPING.BIN`, `CPING.DAT` and `CPING.BAS` on the ESERAMair disk and run this in BASIC on that drive:

```
RUN"CPING.BAS"
```

You can also start it from a launcher such as [ERA Launcher](https://github.com/MisoRamenMan/ERA-Launcher), which is how it was verified on a real machine.

A 720KB disk image with the same files, `cyberping.dsk`, is also provided. Its `AUTOEXEC.BAS` runs automatically only when that disk is drive A:. Starting from this image has not been verified on a real machine yet.

If you write your own loader, use `CLEAR 200,&H8FFF:BLOAD"CPING.BIN",R`.

One measurement runs at startup. It has finished when `DONE` appears.

## Keys

| Key | Action |
|---|---|
| SPACE | Measure again |
| H | History (last 8 measurements) |
| D | Connection diagnosis |
| W | Watch mode |
| I | Hide / show the external IP address |
| ESC | Close a window / exit |

## Screen

The labels are in Japanese.

- **接続品質 (connection quality):** 0 to 5 bars, calculated from the response time, jitter and loss of 10 pings to the router. **This is not the Wi-Fi signal strength**, because there is no way to read it from ESERAMair.
- **下り / 上り (down / up):** transfer speed in KB/s. The buildings are a graph of the speed during the measurement.
- **規格 (standard):** "802.11n 2.4GHz" is the ESERAMair specification, not a measured value.
- **機器 (device):** the router model. It is not shown if UPnP is disabled on the router.
- **端末 / 中継 / 外部 (MSX / router / external):** IP addresses.
- **測定 (measured at):** the location of the test server, response time and loss.

### History (H)

![History](docs/screenshot-history.png)

The last 8 measurements, stored in `CPING.LOG` on the same disk. IP addresses are not recorded.

### Diagnosis (D)

![Diagnosis](docs/screenshot-diagnosis.png)

Checks the MSX, the router, the Internet, DNS and the test server in that order, and shows where the connection fails and what to try. The picture is an example with DNS failing.

### Watch mode (W)

![Watch mode](docs/screenshot-watch.png)

Pings 1.1.1.1 once a second and graphs the last 20 minutes. Three missing replies in a row count as a dropout.

## Good to know

- The speed is what the MSX gets through ESERAMair, not the speed of your Internet line.
- The response time has a resolution of about 17 ms (one frame).
- Measurements use Cloudflare's public server `speed.cloudflare.com` over plain HTTP, up to about 1.1MB each time. This is a personal project and is not affiliated with Cloudflare.
- Press I to hide the external IP address before sharing a photo of the screen.

## Build

On Windows:

```powershell
.\build.ps1 -Test
```

This creates `CPING.BIN`, `CPING.DAT` and `cyberping.dsk` in `build\`. With `-Test` it also checks 10 scenarios in a Z80 emulator and writes the screens to `build\shot-*.png`. With `-Real` it also communicates through the PC's own connection. `.\tools\make-dist.ps1` creates the distribution zip.

## License

MIT License ([LICENSE](LICENSE)). The kanji come from the [Shinonome font](http://openlab.jp/efont/) (public domain). The bundled assembler, sjasmplus, is under the BSD 3-Clause license ([THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)).
