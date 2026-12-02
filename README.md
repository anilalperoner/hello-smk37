# hello-smk37

**[Türkçe](README.tr.md)**

A starting point for **M-VAVE SMK-37 Pro** firmware: the smallest [fm1-base](https://github.com/charlesvestal/fm1-base)
app that reads **every control** of the keyboard and shows it live on the screen. Copy it to start your own firmware,
or keep it open beside a port as the reference for the SMK-37's controls.

<img src="docs/img/screen.png" width="240" alt="the screen: buttons, knobs, faders, wheels, pads and keys">

- 37 keys with velocity play a simple voice and go out over USB MIDI
- K1 is MASTER in dB (fine on a slow turn, coarse on a fast one), K2–K8 in two KNOB BANKs
- 4 faders in two FADER BANKs with soft takeover
- 16 pads with velocity, a colour each, SCALE + pad latches
- pitch bend and mod wheel, all 18 buttons and their lights, settings saved in the SMK's store window

Full list: [CONTROLS.md](CONTROLS.md). The guide behind it:
[smk37-porting-guide](https://github.com/anilalperoner/smk37-porting-guide).

**Status: 0.1, tested on a computer** (the host simulator's scenario, the board layer's flash tests and the update
loader on a real SMK-37 Pro's flash image). **Not yet run on a keyboard.** If you try it, say how it went in an issue.

## Use it as a template

1. **Use this template** on GitHub (or clone it) and rename: `APP_NAME` in `app/app.h`, `name`, `usb_*`, `tagline`,
   `repo`, `author`, `description`, `install`, `site` in `app/fm1.toml`, the package stem in `build.sh` and
   `tests/run.sh`, the marker name in `scripts/bootstrap.sh`.
2. Replace what the controls do in `app/app.c`: each control has its own small function (`keys`, `knobs`,
   `faders`, `pads`, `wheels`, `buttons`), the sound is `app_render`, the screen is `draw`.
3. Keep the sound in plain C files without platform calls (add them to `o2` in `fm1.toml`), so you can render
   them to WAV on a computer.
4. Change a control: change `CONTROLS.md` and the scenario `tests/scenarios/smk37.txt` with it.
5. New settings: **append** fields to `settings_t`, change the magic only when the old record can no longer be read.
   Stored objects stay in `0x9D000–0xBAFFF` (`APP_STORE_MAP`).

## Build (Linux x86-64)

```sh
scripts/bootstrap.sh     # once: fm1-base + felucca-bsp at tested commits with patches/ (the SMK-37 layer),
                         # JieLi's toolchain, three files of the AC79 SDK
./build.sh               # app/build/hello-smk37-0.1.fwsc  (identity SMK-37 Pro_901)
./build.sh --host        # the simulator: app/build/host/hello-smk37_host tests/scenarios/smk37.txt OUTDIR
tests/run.sh             # build, the controls in the simulator, the layer's flash and loader tests
```

`DUMP=your-backup.bin STOCK="SMK-37 Pro_016.fwsc" FM1=an-fm1-package.fwsc tests/run.sh` also runs the loader on
your own flash image and the update tests. Those files are yours and never go into the repository.

## Install

**First: a full flash backup** ([smk37-first-backup](https://github.com/anilalperoner/smk37-first-backup)), and the
keyboard on the stock **V016**. Then, with fm1-base's installer (in `base/tools/` after the bootstrap; needs
`pip install mido python-rtmidi`):

```sh
python3 base/tools/fm1_install.py app/build/hello-smk37-0.1.fwsc
python3 base/tools/fm1_install.py --info          # SMK-37 Pro_901 [running]
```

It uses the classic, whole-package install on the SMK. **What it writes:** the app area (`0x04000–0x9CFFF`), the
update loader (`0xBB000–0xBFFFF`) and the settings (`0x9D000–0xA2FFF`). **It never writes** `0x0–0x3FFF`,
`0xC0000–0xC1FFF` (Bluetooth pairing and calibration), `0xF4000–0xFDFFF` or `0xFF000–`.

**Back to stock:** install M-VAVE's `SMK-37 Pro_016.fwsc` the same way.

## Layout

| Path | What |
|---|---|
| `app/app.c` | the app: input, sound, screen, saving |
| `app/app.h` | its name, block size, the store's objects and their addresses |
| `app/fm1.toml` | build settings, USB names, `firmware.json`'s fields |
| `tests/scenarios/smk37.txt` | the controls in the host simulator (and the screenshot) |
| `tests/run.sh` | all the tests |
| `patches/` | the SMK-37 board layer on fm1-base and felucca-bsp (`BOARD=smk37`), the same as YANKI's |
| `scripts/bootstrap.sh` | fetches and patches fm1-base, the toolchain and the SDK files |
| `.github/workflows/build.yml` | builds and tests on every push |

## Credits and licence

By Anıl Öner ([aniloner.com](https://aniloner.com)). Built on [fm1-base](https://github.com/charlesvestal/fm1-base)
by Charles Vestal (its template) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita; the
SMK-37 board layer follows genkigenki's [fm1-to-smk37](https://github.com/genkigenki/fm1-to-smk37) kit.
Licence: **MPL-2.0** ([LICENSE](LICENSE)). Unofficial; not affiliated with M-VAVE; no M-VAVE material in this
repository. Flashing is at your own risk.
