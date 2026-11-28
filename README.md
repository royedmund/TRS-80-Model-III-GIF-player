# TRS-80 Model III GIF Player

> [!IMPORTANT]
> **Original application by George Phillips — all credit for the original GIF/CMD viewer, native Z80 GIF decoder and innovative TRS-80 graphics techniques belongs to George.**
>
> First released on 28 May 2016. Thank you, George, for developing this remarkable application, sharing the source code and continuing to push the capabilities of the TRS-80.
>
> **Original project and download:** [George Phillips — GIF Viewer for TRS-80](https://www.48k.ca/gif.html)

## GIFSHOW v0.1 — experimental multimedia slideshow

A standalone slideshow for the **48 KB TRS-80 Model III**, LDOS 5.3.1, FreHD native FAT SD card and Yamaha EMT-10. Standard **128 × 48 semigraphics only**; no graphics card or software high-resolution mode.

### Intended behaviour

- Automatically discover up to 32 GIF files in the native FAT root, in directory order.
- Decode and display each image using George's original Z80 GIF decoder.
- Start a gentle original piano soundtrack on the EMT-10 once the first viewport is ready.
- Pan larger images right, down and left as necessary, at approximately four steps per second.
- Advance after both the minimum display time (default 20 seconds) and the full pan have completed.
- Stop music during the next image's decode, then resume at the next phrase.
- Repeat continuously; BREAK stops playback and returns to DOS.

These are implemented prototype source features, not yet verified on a running TRS-80.

## Build locally

Download the original `gif.zip` from [George Phillips's website](https://48k.ca/gif.html) and place it in the repository root. Install Python 3.9+ and [zmac](https://48k.ca/zmac.html).

```sh
python tools/prepare.py gif.zip --seconds 20 --hz 25
cd local-build/src/gif
zmac --zmac GIFSHOW.z
```

Import the resulting CMD into LDOS as GIFSHOW/CMD if assembly succeeds. The build-time display duration can be set to 1–45 seconds; use `--hz 30` if your LDOS clock runs at 30 Hz instead of 25 Hz. Use a plain 48 KB LDOS boot without resident utilities occupying the required RAM.

**No assembled GIFSHOW/CMD is published yet.** Z80 assembly, memory layout and emulator/hardware testing are outstanding.

## Prepare the FreHD SD card

```sh
python -m pip install Pillow
python tools/prepare_images.py photos photo1.jpg photo2.png photo3.gif
```

Copy the generated PIC001.GIF, PIC002.GIF etc. to the **root of the FreHD FAT SD card**, not inside an emulated LDOS disk image. The converter preserves aspect ratio within the source canvas, pads it, converts to greyscale and writes compatible GIFs. Use `--fit` to generate single-screen images.

| Parameter | Prototype limit |
|---|---|
| Display | 128 × 48 |
| Effective panning canvas | 256 × 96 maximum |
| Source GIF width | 8–256, multiple of 8 |
| Source GIF height | 6–192, multiple of 6 |
| Files | 32, native FAT root, 8.3 filenames |
| GIF type | Opaque, non-interlaced, single full-canvas frame |

George's character graphics driver halves source height; a 128 × 96 source fills the 128 × 48 screen. Animated GIFs are not played as animations. An incompatible or malformed file or FreHD error aborts the prototype.

## Yamaha EMT-10 soundtrack

Reuse the existing [TRS-80 RS-232-to-MIDI interface](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out). Flash [GIFMUSIC.ino](firmware/GIFMUSIC/GIFMUSIC.ino) to the classic ATmega328P Arduino Nano. Disconnect MIDI during upload/reset.

- MAX3232 logic output to Nano D10 at 9600 baud, 8N1.
- Nano D1 MIDI TX at 31250 baud; D11 unused.
- F4/F5 are private serial start/stop commands, not MIDI bytes.
- Original eight-bar 72 BPM piano composition, EMT-10 native program 0, channel 1.
- Flash-resident MIDI event sequence; the Nano sequences music independently of screen redraws.
- 50-second watchdog silences notes if the host fails.

This is dedicated firmware, not compatible with the existing MIDISD transport. Restore the regular MIDI player firmware when using MIDISD.

## Source layout

| File | Purpose |
|---|---|
| [tools/prepare.py](tools/prepare.py) | Local patch generator for George's original archive |
| [tools/slideshow.inc](tools/slideshow.inc) | Z80 FreHD directory scanning, image sequencing, panning, timer and UART control |
| [tools/prepare_images.py](tools/prepare_images.py) | PC-side image preparation |
| [tools/test_pan.py](tools/test_pan.py) | Host model of panning coverage |
| [firmware/GIFMUSIC/GIFMUSIC.ino](firmware/GIFMUSIC/GIFMUSIC.ino) | Independent EMT-10 MIDI sequencer |
| [tools/import_upstream.py](tools/import_upstream.py) | Optional unchanged upstream import |

## Verification and next steps

- [x] Original archive SHA-256 verified.
- [x] Local source patch anchors applied successfully.
- [x] Host-model viewport coverage passed for 1,024 canvas sizes.
- [ ] Assemble GIFSHOW/CMD with zmac.
- [ ] Compile Nano firmware with the AVR toolchain.
- [ ] Test repeated decoding, timing, panning, error handling and BREAK in trs80gp.
- [ ] Test on actual Model III / FreHD / EMT-10 hardware.

Run the host test with `python tools/test_pan.py`. It models viewport coverage, not Z80 execution. No zmac, trs80gp or AVR toolchain was available for this prototype; assembly, UART/FreHD operation and audio remain unverified.

## Attribution and licensing

George Phillips is the original author of GIF/CMD. His original source and executable are available from his website. No explicit redistribution licence was established for the original archive, so this repository distributes only new project-authored code and a local patch generator. The MIT licence applies only to the new material; the original source and generated build tree are excluded from Git.

FreHD by [Frédéric Vecoven](https://www.vecoven.com/trs80/trs80.html); native file and directory command behaviour also informed by George's [TRSvid](https://48k.ca/trsvid.html).

Project maintained by Roy Antaw.
